#include "_tools.h"
using namespace idc;
clogfile logfile;
void EXIT(int sig);
void help();
bool xmltoarg(const string &str);
connection conn;
connection reconn;
cpactive pactive;
struct st_arg
{
    char localconnstr[301];  // 本地数据库的登录参数
    char charset[301];       // 数据库字符集
    char lnktname[301];      // dblink远程连接表名
    char localtname[301];    // 本地表名
    char remotecols[301];    // 远程字段
    char localcols[301];     // 本地字段
    char where[301];         // 筛选语句
    char remoteconnstr[301]; // 远程数据库登录参数
    char remotetname[301];   // 远程数据库表名
    char remotekeycol[301];  // 远程数据库递增字段
    char localkeycol[301];   // 本地数据库递增字段
    int maxcount;            // 每批次操作的量数
    int timetvl;             // 执行同步任务的时间间隔
    int timeout;             // 超时时间
    char pname[51];          // 进程名
} starg;
bool sync_();
int main(int argc, char *argv[])
{
    if (argc != 3)
    {
        help();
    }
    if (logfile.open(argv[1]) == false)
    {
        return -1;
    }
    signal(2, EXIT);
    signal(15, EXIT);
    if (xmltoarg(argv[2]) == false)
    {
        return -1;
    }
    pactive.addpinfo(starg.timeout, starg.pname);
    if (conn.connecttodb(starg.localconnstr, starg.charset) != 0)
    {
        logfile.write("conn.connecttodb() failed\n 错误代码:%d 错误信息:%s\n", conn.rc(), conn.message());
        return -1;
    }
    if (reconn.connecttodb(starg.remoteconnstr, starg.charset) != 0)
    {
        logfile.write("conn.connecttodb() failed\n 错误代码:%d 错误信息:%s\n", reconn.rc(), reconn.message());
        return -1;
    }
    while (true)
    {
        pactive.uptatime();
        if (sync_() == false)
        {
            sleep(starg.timetvl);
        }
        break;
    }
}
bool sync_()
{
    bool flag = false;
    ctimer timer;
    // 拼接本地查询语句
    string lsel = sformat("select max(%s) from %s", starg.localkeycol, starg.localtname);
    // 拼接远程查询语句，返回的结构集是rowid地址
    string rsel = sformat("select rowid from %s where %s>:1 %s order by %s", starg.remotetname, starg.remotekeycol, starg.where, starg.remotekeycol);
    // 拼接本地插入语句
    string ins = sformat("insert into %s(%s) select %s from %s where rowid in(", starg.localtname, starg.localcols, starg.remotecols, starg.lnktname);
    for (int i = 1; i <= starg.maxcount; i++)
    {
        ins += sformat(":%d,", i);
    }
    deleterstr(ins, ',');
    ins += ')';
    sqlstatement lsel_(&conn);
    sqlstatement rsel_(&reconn);
    sqlstatement ins_(&conn);

    lsel_.prepare(lsel);
    long key = 0;
    lsel_.bindout(1, key);
    if (lsel_.execute() != 0)
    {
        logfile.write("lsel_.execute() failed\n SQL语句:%s\n 错误代码:%d 错误信息:%s\n", lsel_.sql(), lsel_.rc(), lsel_.message());
        conn.rollback();
        return false;
    }
    lsel_.next();

    rsel_.prepare(rsel);
    rsel_.bindin(1, key);
    char ans[21];
    rsel_.bindout(1, ans);
    ins_.prepare(ins);
    char res[starg.maxcount + 1][21];
    for (int i = 1; i <= starg.maxcount; i++)
    {
        ins_.bindin(i, res[i]);
    }
    if (rsel_.execute() != 0)
    {
        logfile.write("rsel_.execute() failed\n SQL语句:%s\n 错误代码:%d 错误信息:%s\n", rsel_.sql(), rsel_.rc(), rsel_.message());
        reconn.rollback();
        return false;
    }
    int cnt = 0;
    memset(res, 0, sizeof res);
    while (rsel_.next() == 0)
    {
        pactive.uptatime();
        cnt++;
        strcpy(res[cnt], ans);
        // 复制rowid后打印日志
        // logfile.write("获取到的rowid[%d]: %s\n", cnt, res[cnt].c_str());
        if (cnt >= starg.maxcount)
        {
            if (ins_.execute() != 0)
            {
                logfile.write("ins_.execute() failed\n SQL语句:%s\n 错误代码:%d 错误信息:%s\n", ins_.sql(), ins_.rc(), ins_.message());
                conn.rollback();
                return false;
            }
            conn.commit();
            cnt = 0;
            memset(res, 0, sizeof res);
        }
        memset(ans, 0, sizeof ans);
    }
    // cout << res[2] << 1 << endl;
    if (cnt > 0)
    {
        if (ins_.execute() != 0)
        {
            logfile.write("ins_.execute() failed\n SQL语句:%s\n 错误代码:%d 错误信息:%s\n", ins_.sql(), ins_.rc(), ins_.message());
            conn.rollback();
            return false;
        }
        logfile.write("%s\n", ins_.sql());
        conn.commit();
    }
    if (rsel_.rpc() > 0)
    {
        logfile.write("sync %s to %s(%d rows) in %.2fsec.\n", starg.lnktname, starg.localtname, rsel_.rpc(), timer.elapsed());
        flag = true;
    }
    return true;
}
bool xmltoarg(const string &str)
{
    getxmlbuffer(str, "localconnstr", starg.localconnstr, 300);
    if (strlen(starg.localconnstr) == 0)
    {
        logfile.write("localconnstr is null\n");
        return false;
    }

    getxmlbuffer(str, "charset", starg.charset, 300);
    if (strlen(starg.charset) == 0)
    {
        logfile.write("charset is null\n");
        return false;
    }

    getxmlbuffer(str, "lnktname", starg.lnktname, 300);
    if (strlen(starg.lnktname) == 0)
    {
        logfile.write("lnktname is null\n");
        return false;
    }

    getxmlbuffer(str, "localtname", starg.localtname, 300);
    if (strlen(starg.localtname) == 0)
    {
        logfile.write("localtname is null\n");
        return false;
    }

    getxmlbuffer(str, "remotecols", starg.remotecols, 300);
    if (strlen(starg.remotecols) == 0)
    {
        logfile.write("remotecols is null\n");
        return false;
    }

    getxmlbuffer(str, "localcols", starg.localcols, 300);
    if (strlen(starg.localcols) == 0)
    {
        logfile.write("localcols is null\n");
        return false;
    }

    getxmlbuffer(str, "where", starg.where, 300);

    getxmlbuffer(str, "remoteconnstr", starg.remoteconnstr, 300);
    if (strlen(starg.remoteconnstr) == 0)
    {
        logfile.write("remoteconnstr is null\n");
        return false;
    }

    getxmlbuffer(str, "remotetname", starg.remotetname, 300);
    if (strlen(starg.remotetname) == 0)
    {
        logfile.write("remotetname is null\n");
        return false;
    }

    getxmlbuffer(str, "remotekeycol", starg.remotekeycol, 300);
    if (strlen(starg.remotekeycol) == 0)
    {
        logfile.write("remotekeycol is null\n");
        return false;
    }

    getxmlbuffer(str, "localkeycol", starg.localkeycol, 300);
    if (strlen(starg.localkeycol) == 0)
    {
        logfile.write("localkeycol is null\n");
        return false;
    }

    getxmlbuffer(str, "maxcount", starg.maxcount);
    if (starg.maxcount <= 0)
    {
        starg.maxcount = 100;
    }

    getxmlbuffer(str, "timetvl", starg.timetvl);
    if (starg.timetvl <= 0)
    {
        starg.timetvl = 5;
    }

    getxmlbuffer(str, "timeout", starg.timeout);
    if (starg.timeout <= 0)
    {
        starg.timeout = 100;
    }

    getxmlbuffer(str, "pname", starg.pname, 50);
    return true;
}
void EXIT(int sig)
{
    logfile.write("程序退出,退出信号:%d\n", sig);
    exit(0);
}
// 显示程序的帮助
void help()
{
    printf("Using:/project/tools/bin/syncinc logfilename xmlbuffer\n\n");

    printf("把T_ZHOBTMIND1@db128表中全部的记录增量同步到T_ZHOBTMIND2中。\n");
    printf("Sample:/project/tools/bin/procctl 10 /project/tools/bin/syncinc /log/idc/syncinc_ZHOBTMIND2.log "
           "\"<localconnstr>idc/idcpwd@snorcl11g_128</localconnstr><remoteconnstr>idc/idcpwd@snorcl11g_128</remoteconnstr>"
           "<charset>Simplified Chinese_China.AL32UTF8</charset>"
           "<remotetname>T_ZHOBTMIND1</remotetname><lnktname>T_ZHOBTMIND1@db128</lnktname>"
           "<localtname>T_ZHOBTMIND2</localtname>"
           "<remotecols>obtid,ddatetime,t,p,u,wd,wf,r,vis,upttime,keyid</remotecols>"
           "<localcols>stid,ddatetime,t,p,u,wd,wf,r,vis,upttime,recid</localcols>"
           "<remotekeycol>keyid</remotekeycol><localkeycol>recid</localkeycol>"
           "<maxcount>300</maxcount><timetvl>2</timetvl><timeout>50</timeout><pname>syncinc_ZHOBTMIND2</pname>\"\n\n");

    printf("把T_ZHOBTMIND1@db128表中满足\"and obtid like '57%%'\"的记录增量同步到T_ZHOBTMIND3中。\n");
    printf("       /project/tools/bin/procctl 10 /project/tools/bin/syncinc /log/idc/syncinc_ZHOBTMIND3.log "
           "\"<localconnstr>idc/idcpwd@snorcl11g_128</localconnstr><remoteconnstr>idc/idcpwd@snorcl11g_128</remoteconnstr>"
           "<charset>Simplified Chinese_China.AL32UTF8</charset>"
           "<remotetname>T_ZHOBTMIND1</remotetname><lnktname>T_ZHOBTMIND1@db128</lnktname>"
           "<localtname>T_ZHOBTMIND3</localtname>"
           "<remotecols>obtid,ddatetime,t,p,u,wd,wf,r,vis,upttime,keyid</remotecols>"
           "<localcols>stid,ddatetime,t,p,u,wd,wf,r,vis,upttime,recid</localcols>"
           "<where>and obtid like '54%%%%'</where>"
           "<remotekeycol>keyid</remotekeycol><localkeycol>recid</localkeycol>"
           "<maxcount>300</maxcount><timetvl>2</timetvl><timeout>30</timeout><pname>syncinc_ZHOBTMIND3</pname>\"\n\n");

    printf("本程序是共享平台的公共功能模块,采用增量的方法同步Oracle数据库之间的表。\n\n");

    printf("logfilename   本程序运行的日志文件。\n");
    printf("xmlbuffer     本程序运行的参数,用xml表示,具体如下：\n\n");

    printf("localconnstr  本地数据库的连接参数,格式：username/passwd@tnsname。\n");
    printf("charset       数据库的字符集,这个参数要与远程数据库保持一致,否则会出现中文乱码的情况。\n");

    printf("lnktname      远程表名,在remotetname参数后加@dblink。\n");
    printf("localtname    本地表名。\n");

    printf("remotecols    远程表的字段列表,用于填充在select和from之间,所以,remotecols可以是真实的字段,"
           "也可以是函数的返回值或者运算结果。如果本参数为空,就用localtname表的字段列表填充。\n");
    printf("localcols     本地表的字段列表,与remotecols不同,它必须是真实存在的字段。如果本参数为空,"
           "就用localtname表的字段列表填充。\n");

    printf("where         同步数据的条件,填充在select starg.remotekeycol from remotetname where starg.remotekeycol>:1之后,"
           "注意,不要加where关键字,但是,需要加and关键字,本参数可以为空。\n");

    printf("remoteconnstr 远程数据库的连接参数,格式与localconnstr相同。\n");
    printf("remotetname   远程表名,表名后面不要加dblink。\n");
    printf("remotekeycol  远程表的自增字段名。\n");
    printf("localkeycol   本地表的自增字段名。\n");

    printf("maxcount      每批操作的记录数,建议在100-500之间。\n");

    printf("timetvl       执行同步任务的时间间隔,单位：秒,取值1-30。\n");
    printf("timeout       本程序的超时时间,单位：秒,视数据量的大小而定,建议设置30以上。\n");
    printf("pname         本程序运行时的进程名,尽可能采用易懂的、与其它进程不同的名称,方便故障排查。\n\n\n");
}