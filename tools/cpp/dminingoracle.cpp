#include "_ooci.h"
#include "public.h"
using namespace idc;
void EXIT(int sig);
void _help();
clogfile logfile;
cpactive pactive;
ccmdstr fieldstr;
ccmdstr fielden;
connection conn;
// 程序运行所需参数的结构体
struct st_arg
{
    char connstr[101];     // 数据库的连接参数
    char charset[51];      // 数据库的字符集
    char selectsql[1024];  // 从数据源数据库抽取数据的SQL语句
    char fieldstr[501];    // 抽取数据的SQL语句输出结果集的字段名，字段名之间用逗号分隔
    char fieldlen[501];    // 抽取数据的SQL语句输出结果集字段的长度，用逗号分隔
    char bfilename[31];    // 输出xml文件的前缀
    char efilename[31];    // 输出xml文件的后缀
    char outpath[256];     // 输出xml文件存放的目录
    int maxcount;          // 输出xml文件最大记录数，0表示无限制
    char starttime[52];    // 程序运行的时间区间
    char incfield[31];     // 递增字段名
    char incfilename[256]; // 已抽取数据的递增字段最大值存放的文件
    char connstr1[101];    // 已抽取数据的递增字段最大值存放的数据库的连接参数
    int timeout;           // 进程心跳的超时时间
    char pname[51];        // 进程名
} starg;

// 解析xml格式的函数
bool _xmltoarg(const char *str);
// 检查是否在程序运行的时间区间,starttime必须是一天之内的时间，不可以跨天
bool check(const string &starttime);
// 全量抽取
bool Full_extraction();
// 增量抽取
bool increment_extraction();
int main(int argc, char *argv[])
{
    signal(2, EXIT);
    signal(15, EXIT);
    if (argc != 3)
        _help();
    if (logfile.open(argv[1]) == false)
    {
        printf("打开日志文件%s失败\n", argv[2]);
        return -1;
    }

    // 解析xml
    if (_xmltoarg(argv[2]) == false)
    {
        logfile.write("_xmltoarg failed\n");
        return -1;
    }

    if (check(starg.starttime) == false)
    {
        return 0;
    }

    pactive.addpinfo(starg.timeout, starg.pname);

    fieldstr.splittocmd(starg.fieldstr, ",");
    fielden.splittocmd(starg.fieldlen, ",");

    if (fielden.size() != fieldstr.size())
    {
        logfile.write("fielden和fieldstr的参数不同\n");
        return false;
    }

    // 登录数据库
    if (conn.connecttodb(starg.connstr, starg.charset) != 0)
    {
        logfile.write("conn.connecttodb(%s %s) failed\n错误编码=%d\n错误信息=%s\n", starg.connstr, starg.charset, conn.rc(), conn.message());
        return -1;
    }

    // 执行增量抽取
    if (strlen(starg.incfield) != 0)
    {
        increment_extraction();
    }
    else // 执行全量抽取
    {
        Full_extraction();
    }
    return 0;
}

bool increment_extraction()
{
    int max_pos = -1;
    connection conn_;
    // 登录本地数据库
    if (strlen(starg.connstr1) != 0)
    {
        if (conn_.connecttodb(starg.connstr1, starg.charset) != 0)
        {
            logfile.write("conn_.connecttodb(%s %s) failed\n 错误代码:%d 错误信息:%s", starg.connstr1, starg.charset, conn_.rc(), conn_.message());
        }
        else
        {
            sqlstatement sql_(&conn_);
            sql_.prepare("select maxincvalue from  T_MAXINCVALUE where pname=:1");
            sql_.bindin(1, starg.incfield);
            sql_.bindout(1, max_pos);
            if (sql_.execute() != 0)
            {
                if (sql_.rc() == 942)
                {
                    sql_.execute("create table T_MAXINCVALUE(pname varchar2(50),maxincvalue number(15),primary key(pname))");
                    conn_.commit();
                }
                else
                {
                    logfile.write("sql_.execute() failed\n SQL语句:%s\n 错误代码:%d 错误信息:%s\n", sql_.sql(), sql_.rc(), sql_.message());
                }
            }
            else
            {
                if (sql_.next() != 0)
                {
                    max_pos = -1;
                }
            }

            ctimer timer;
            sqlstatement sql(&conn);
            sql.prepare(starg.selectsql);
            string result[fieldstr.size()];
            // 绑定字段
            int pos = -1;
            sql.bindin(1, max_pos);
            int tmp = max_pos;
            for (int i = 0; i < fieldstr.size(); i++)
            {
                if (starg.incfield == fieldstr[i])
                {
                    pos = i;
                }
                string num = fielden[i];
                sql.bindout(i + 1, result[i], atoi(num.c_str()));
            }

            if (pos == -1)
            {
                logfile.write("递增字段名不在结果集字段中\n");
            }
            else
            {
                int y = 0;
                // 执行查询语句
                if (sql.execute() != 0)
                {
                    logfile.write("sql.execute() failed\n SQL语句:%s\n 错误代码:%d,错误信息:%s\n", sql.sql(), sql.rc(), sql.message());
                    return false;
                }
                cofile fout;
                int count = 0;
                int cnt = 1;
                while (sql.next() == 0)
                {
                    pactive.uptatime();
                    y++;
                    // 若文件没有打开，则打开一个新的文件
                    if (fout.is_open() == false)
                    {
                        string s;
                        sformat(s, "%s_%s_%s_%d.xml", starg.bfilename, ltime1("yyyymmddhh24miss").c_str(), starg.efilename, cnt);
                        if (fout.open(s) == false)
                        {
                            logfile.write("fout.open(%s) failed\n", s.c_str());
                            fout.close();
                        }
                        fout.writeline("<data>\n");
                        cnt++;
                    }
                    for (int i = 0; i < fielden.size(); i++)
                    {
                        pactive.uptatime();
                        if (i == pos)
                        {
                            tmp = max(tmp, stoi(result[i]));
                        }
                        fout.writeline("<%s>%s</%s>", fieldstr[i].c_str(), result[i].c_str(), fieldstr[i].c_str());
                    }
                    // 写入每行的结束标志
                    fout.writeline("<endl/>\n");
                    count++;
                    // 若文件已达最大限制数量，则关闭文件，下次打开一个新文件
                    if (count >= starg.maxcount)
                    {
                        fout.writeline("</data>\n");
                        fout.closeandrename();
                        count = 0;
                    }
                }

                if (fout.is_open())
                {
                    fout.writeline("</data>\n");
                    fout.closeandrename();
                }
                sql_.prepare("update T_MAXINCVALUE set maxincvalue=:1 where pname=:2");
                sql_.bindin(1, tmp);
                sql_.bindin(2, starg.incfield);
                if (sql_.execute() != 0)
                {
                    logfile.write("sql_.execute() failed\n SQL语句:%s\n 错误代码:%d 错误信息:%s\n", sql_.sql(), sql_.rc(), sql_.message());
                }
                conn_.commit();
                logfile.write("增量抽取完成,耗时%.2f秒,生成%d个xml文件\n", timer.elapsed(), cnt - 1);
            }
        }
    }

    if (strlen(starg.incfilename) != 0)
    {
        cifile fin_;
        cofile fout_;
        newdir(starg.incfilename);
        if (fin_.open(starg.incfilename) == false)
        {
            logfile.write("fin_.open(%s) failed\n", starg.incfilename);
        }
        else
        {
            string buffer;
            if (fin_.readline(buffer) == false)
            {
                max_pos = -1;
            }
            else
            {
                if (buffer.size() != 0)
                    max_pos = stoi(buffer);
                else
                    max_pos = -1;
            }
            fin_.close();
            if (fout_.open(starg.incfilename) == false)
            {
                logfile.write("fout.open(%s) failed\n", starg.incfilename);
            }
            else
            {
                ctimer timer;
                sqlstatement sql(&conn);
                sql.prepare(starg.selectsql);
                string result[fieldstr.size()];
                // 绑定字段
                int pos = -1;
                sql.bindin(1, max_pos);
                int tmp = max_pos;
                for (int i = 0; i < fieldstr.size(); i++)
                {
                    pactive.uptatime();
                    if (starg.incfield == fieldstr[i])
                    {
                        pos = i;
                    }
                    string num = fielden[i];
                    sql.bindout(i + 1, result[i], atoi(num.c_str()));
                }

                if (pos == -1)
                {
                    logfile.write("递增字段名不在结果集字段中\n");
                }
                else
                {
                    int y = 0;
                    // 执行查询语句
                    if (sql.execute() != 0)
                    {
                        logfile.write("sql.execute() failed\n SQL语句:%s\n 错误代码:%d,错误信息:%s\n", sql.sql(), sql.rc(), sql.message());
                        return false;
                    }
                    cofile fout;
                    int count = 0;
                    int cnt = 1;
                    while (sql.next() == 0)
                    {
                        pactive.uptatime();
                        y++;
                        // 若文件没有打开，则打开一个新的文件
                        if (fout.is_open() == false)
                        {
                            string s;
                            sformat(s, "%s_%s_%s_%d.xml", starg.bfilename, ltime1("yyyymmddhh24miss").c_str(), starg.efilename, cnt);
                            if (fout.open(s) == false)
                            {
                                logfile.write("fout.open(%s) failed\n", s.c_str());
                                fout.close();
                            }
                            fout.writeline("<data>\n");
                            cnt++;
                        }
                        for (int i = 0; i < fielden.size(); i++)
                        {
                            pactive.uptatime();
                            if (i == pos)
                            {
                                tmp = max(tmp, stoi(result[i]));
                            }
                            fout.writeline("<%s>%s</%s>", fieldstr[i].c_str(), result[i].c_str(), fieldstr[i].c_str());
                        }
                        // 写入每行的结束标志
                        fout.writeline("<endl/>\n");
                        count++;
                        // 若文件已达最大限制数量，则关闭文件，下次打开一个新文件
                        if (count >= starg.maxcount)
                        {
                            fout.writeline("</data>\n");
                            fout.closeandrename();
                            count = 0;
                        }
                    }

                    if (fout.is_open())
                    {
                        fout.writeline("</data>\n");
                        fout.closeandrename();
                    }
                    fout_.writeline("%d\n", tmp);
                    fout_.closeandrename();
                    logfile.write("增量抽取完成,耗时%.2f秒,生成%d个xml文件\n", timer.elapsed(), cnt - 1);
                }
            }
        }
        return true;
    }
    return true;
}

bool Full_extraction()
{
    ctimer timer;
    sqlstatement sql(&conn);
    sql.prepare(starg.selectsql);
    string result[fieldstr.size()];
    // 绑定字段
    for (int i = 1; i <= fieldstr.size(); i++)
    {
        pactive.uptatime();
        string num = fielden[i - 1];
        sql.bindout(i, result[i - 1], atoi(num.c_str()));
    }
    int y = 0;
    // 执行查询语句
    if (sql.execute() != 0)
    {
        logfile.write("sql.execute() failed\n SQL语句:%s\n 错误代码:%d,错误信息:%s\n", sql.sql(), sql.rc(), sql.message());
        return false;
    }
    cofile fout;
    int count = 0;
    int cnt = 1;
    while (sql.next() == 0)
    {
        pactive.uptatime();
        // 若文件没有打开，则打开一个新的文件
        if (fout.is_open() == false)
        {
            string s;
            sformat(s, "%s_%s_%s_%d.xml", starg.bfilename, ltime1("yyyymmddhh24miss").c_str(), starg.efilename, cnt);
            if (fout.open(s) == false)
            {
                logfile.write("fout.open(%s) failed\n", s.c_str());
                fout.close();
            }
            fout.writeline("<data>\n");
            cnt++;
        }
        for (int i = 0; i < fielden.size(); i++)
        {
            pactive.uptatime();
            fout.writeline("<%s>%s</%s>", fieldstr[i].c_str(), result[i].c_str(), fieldstr[i].c_str());
        }
        // 写入每行的结束标志
        fout.writeline("<endl/>\n");
        count++;
        // 若文件已达最大限制数量，则关闭文件，下次打开一个新文件
        if (count >= starg.maxcount)
        {
            fout.writeline("</data>\n");
            fout.closeandrename();
            count = 0;
        }
    }

    if (fout.is_open())
    {
        fout.writeline("</data>\n");
        fout.closeandrename();
    }
    logfile.write("全量抽取完成,耗时%.2f秒,生成%d个xml文件\n", timer.elapsed(), cnt - 1);
    return true;
}
bool _xmltoarg(const char *str)
{

    memset(&starg, 0, sizeof starg);
    getxmlbuffer(str, "connstr", starg.connstr, 100);
    if (strlen(starg.connstr) == 0)
    {
        logfile.write("connstr is null\n");
        return false;
    }

    getxmlbuffer(str, "charset", starg.charset, 50);
    if (strlen(starg.charset) == 0)
    {
        logfile.write("charset is null\n");
        return false;
    }

    getxmlbuffer(str, "selectsql", starg.selectsql, 1023);
    if (strlen(starg.selectsql) == 0)
    {
        logfile.write("selectsql is null\n");
        return false;
    }

    getxmlbuffer(str, "fieldstr", starg.fieldstr, 500);
    if (strlen(starg.fieldstr) == 0)
    {
        logfile.write("fieldstr is null\n");
        return false;
    }

    getxmlbuffer(str, "fieldlen", starg.fieldlen, 500);
    if (strlen(starg.fieldlen) == 0)
    {
        logfile.write("fieldlen is null\n");
        return false;
    }

    getxmlbuffer(str, "bfilename", starg.bfilename, 30);
    if (strlen(starg.bfilename) == 0)
    {
        logfile.write("bfilename is null\n");
        return false;
    }

    getxmlbuffer(str, "efilename", starg.efilename, 30);
    if (strlen(starg.efilename) == 0)
    {
        logfile.write("efilename is null\n");
        return false;
    }

    getxmlbuffer(str, "outpath", starg.outpath, 255);
    if (strlen(starg.outpath) == 0)
    {
        logfile.write("outpath is null\n");
        return false;
    }
    getxmlbuffer(str, "maxcount", starg.maxcount);

    getxmlbuffer(str, "starttime", starg.starttime, 51);

    getxmlbuffer(str, "incfield", starg.incfield, 30);

    getxmlbuffer(str, "incfilename", starg.incfilename, 256);

    getxmlbuffer(str, "connstr1", starg.connstr1, 100);

    getxmlbuffer(str, "timeout", starg.timeout);
    if (starg.timeout < 30)
        starg.timeout = 30;

    getxmlbuffer(str, "pname", starg.pname, 50);

    fieldstr.splittocmd(starg.fieldstr, ",");
    fielden.splittocmd(starg.fieldlen, ",");

    if (strlen(starg.incfield) > 0)
    {
        if ((strlen(starg.incfilename) == 0) && (strlen(starg.connstr1) == 0))
        {
            logfile.write("如果是增量抽取,incifilename和connstr1必须2选1,不能都为空\n");
            return false;
        }
    }
    if (fielden.size() != fieldstr.size())
    {
        logfile.write("fielden和fieldstr的参数不同\n");
        return false;
    }
    return true;
}

void EXIT(int sig)
{
    logfile.write("程序退出,退出信号:%d", sig);
    exit(0);
}

void _help()
{
    printf("Using:/project/tools/bin/dminingoracle logfilename xmlbuffer\n\n");

    printf("Sample:/project/tools/bin/procctl 3600 /project/tools/bin/dminingoracle /log/idc/dminingoracle_ZHOBTCODE.log "
           "\"<connstr>idc/idcpwd@snorcl11g_128</connstr><charset>Simplified Chinese_China.AL32UTF8</charset>"
           "<selectsql>select obtid,cityname,provname,lat,lon,height from T_ZHOBTCODE where obtid like '5%%%%'</selectsql>"
           "<fieldstr>obtid,cityname,provname,lat,lon,height</fieldstr><fieldlen>5,30,30,10,10,10</fieldlen>"
           "<bfilename>ZHOBTCODE</bfilename><efilename>togxpt</efilename><outpath>/idcdata/dmindata</outpath>"
           "<timeout>30</timeout><pname>dminingoracle_ZHOBTCODE</pname>\"\n\n");
    printf("       /project/tools/bin/procctl   30 /project/tools/bin/dminingoracle /log/idc/dminingoracle_ZHOBTMIND.log "
           "\"<connstr>idc/idcpwd@snorcl11g_128</connstr><charset>Simplified Chinese_China.AL32UTF8</charset>"
           "<selectsql>select obtid,to_char(ddatetime,'yyyymmddhh24miss'),t,p,u,wd,wf,r,vis,keyid from T_ZHOBTMIND where keyid>:1 and obtid like '5%%%%'</selectsql>"
           "<fieldstr>obtid,ddatetime,t,p,u,wd,wf,r,vis,keyid</fieldstr><fieldlen>5,19,8,8,8,8,8,8,8,15</fieldlen>"
           "<bfilename>ZHOBTMIND</bfilename><efilename>togxpt</efilename><outpath>/idcdata/dmindata</outpath>"
           "<starttime></starttime><incfield>keyid</incfield>"
           "<incfilename>/idcdata/dmining/dminingoracle_ZHOBTMIND_togxpt.keyid</incfilename>"
           "<timeout>30</timeout><pname>dminingoracle_ZHOBTMIND_togxpt</pname>"
           "<maxcount>1000</maxcount><connstr1>scott/tiger@snorcl11g_128</connstr1>\"\n\n");

    printf("本程序是共享平台的公共功能模块,用于从Oracle数据库源表抽取数据生成xml文件。\n");
    printf("logfilename 本程序运行的日志文件。\n");
    printf("xmlbuffer   本程序运行的参数用xml表示具体如下:\n\n");

    printf("connstr     数据源数据库的连接参数格式:username/passwd@tnsname。\n");
    printf("charset     数据库的字符集这个参数要与数据源数据库保持一致否则会出现中文乱码的情况。\n");
    printf("selectsql   从数据源数据库抽取数据的SQL语句如果是增量抽取一定要用递增字段作为查询条件如where keyid>:1。\n");
    printf("fieldstr    抽取数据的SQL语句输出结果集的字段名列表中间用逗号分隔将作为xml文件的字段名。\n");
    printf("fieldlen    抽取数据的SQL语句输出结果集字段的长度列表中间用逗号分隔。fieldstr与fieldlen的字段必须一一对应。\n");
    printf("outpath     输出xml文件存放的目录。\n");
    printf("bfilename   输出xml文件的前缀。\n");
    printf("efilename   输出xml文件的后缀。\n");
    printf("maxcount    输出xml文件的最大记录数缺省是0表示无限制如果本参数取值为0注意适当加大timeout的取值防止程序超时。\n");
    printf("starttime   程序运行的时间区间例如02,13表示:如果程序启动时踏中02时和13时则运行其它时间不运行。"
           "如果starttime为空表示不启用只要本程序启动就会执行数据抽取任务为了减少数据源数据库压力"
           "抽取数据的时候如果对时效性没有要求一般在数据源数据库空闲的时候时进行。\n");
    printf("incfield    递增字段名它必须是fieldstr中的字段名并且只能是整型一般为自增字段。"
           "如果incfield为空表示不采用增量抽取的方案。");
    printf("incfilename 已抽取数据的递增字段最大值存放的文件如果该文件丢失将重新抽取全部的数据。\n");
    printf("connstr1    已抽取数据的递增字段最大值存放的数据库的连接参数。connstr1和incfilename二选一connstr1优先。");
    printf("timeout     本程序的超时时间单位：秒。\n");
    printf("pname       进程名尽可能采用易懂的、与其它进程不同的名称方便故障排查。\n\n\n");
}

bool check(const string &starttime)
{
    return true;
    ccmdstr cmd;
    cmd.splittocmd(starttime, ",");
    string now = ltime1("hh24");
    for (int i = 0; i < cmd.size(); i++)
    {
        if (cmd[i] == now)
        {
            return true;
        }
    }
    return false;
}
