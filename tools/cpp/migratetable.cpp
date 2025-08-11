#include "_tools.h"
using namespace idc;
void help();
bool xmltoarg(const string &str);
void EXIT(int sig);
bool delete_();                 // 执行删除的主函数
bool check_(const string &str); // 检查是否在程序运行期间
cpactive pactive;
clogfile logfile;
connection conn;
struct st_arg
{
    char connstr[31];   // 登录数据库参数
    char tname[51];     // 表名
    char keycol[51];    // 待迁移数据表的唯一键字段名
    char totname[51];   // 迁移数据的目的表名
    char where[501];    // select语句的where部分语句
    int maxcount;       // 每次最大执行语句数
    char starttime[31]; // 程序运行区间
    int timeout;        // 程序超时时间
    char pname[51];     // 程序运行时的程序名
} starg;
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
    if (conn.connecttodb(starg.connstr, "Simplified Chinese_China.AL32UTF8") != 0)
    {
        logfile.write("conn .connecttodb failed\n错误代码:%s 错误信息:%s\n", conn.rc(), conn.message());
        return -1;
    }
    delete_();
    return 0;
}
bool delete_()
{
    if (check_(starg.starttime) == false)
    {
        return false;
    }
    string sel = sformat("select %s from %s %s", starg.keycol, starg.tname, starg.where);
    string del = sformat("delete from %s where %s in(", starg.tname, starg.keycol);

    ctcols rtcols;
    rtcols.allcols(conn, starg.tname);
    string ins = sformat("insert into %s select %s from %s where %s in(", starg.totname, rtcols.m_allcols, starg.tname, starg.keycol);
    string s[starg.maxcount + 1];
    int cnt = 1;
    pactive.uptatime();
    for (int i = 1; i <= starg.maxcount; i++)
    {
        ins += sformat(":%d,", cnt);
        del += sformat(":%d,", cnt);
        cnt++;
    }
    pactive.uptatime();
    if (cnt > 1)
    {
        deleterstr(del, ',');
        deleterstr(ins, ',');
    }
    del += ')';
    ins += ')';
    sqlstatement sel_(&conn);
    sqlstatement del_(&conn);
    sqlstatement ins_(&conn);
    sel_.prepare(sel);
    del_.prepare(del);
    ins_.prepare(ins);
    pactive.uptatime();
    for (int i = 1; i <= starg.maxcount; i++)
    {
        del_.bindin(i, s[i]);
        ins_.bindin(i, s[i]);
    }
    pactive.uptatime();
    if (sel_.execute() != 0)
    {
        logfile.write("sel_.execute() failed\n SQL语句:%s\n 错误代码:%d 错误信息:%s\n", sel_.sql(), sel_.rc(), sel_.message());
        return false;
    }
    string res;
    sel_.bindout(1, res);
    cnt = 0;
    memset(s, 0, sizeof s);
    while (sel_.next() == 0)
    {
        pactive.uptatime();
        // logfile.write("%s\n", res.c_str());
        cnt++;
        s[cnt] = res;
        if (cnt >= starg.maxcount)
        {
            // cout << cnt << endl;
            if (ins_.execute() != 0)
            {
                logfile.write("ins_.execute() failed\n SQL语句:%s\n 错误代码:%d 错误信息:%s\n", ins_.sql(), ins_.rc(), ins_.message());
                return false;
            }

            if (del_.execute() != 0)
            {
                logfile.write("del_.execute() failed\n SQL语句:%s\n 错误代码:%d 错误信息:%s\n", del_.sql(), del_.rc(), del_.message());
                return false;
            }

            conn.commit();
            memset(s, 0, sizeof s);
            cnt = 0;
        }
    }
    if (cnt > 0)
    {
        if (ins_.execute() != 0)
        {
            logfile.write("ins_.execute() failed\n SQL语句:%s\n 错误代码:%d 错误信息:%s\n", ins_.sql(), ins_.rc(), ins_.message());
            return false;
        }
        if (del_.execute() != 0)
        {
            logfile.write("del_.execute() failed\n SQL语句:%s\n 错误代码:%d 错误信息:%s\n", del_.sql(), del_.rc(), del_.message());
            return false;
        }
        conn.commit();
    }
    return true;
}

bool check_(const string &starttime)
{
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
void EXIT(int sig)
{
    logfile.write("程序退出,退出信号:%d\n", sig);
    exit(0);
}
bool xmltoarg(const string &str)
{

    getxmlbuffer(str, "connstr", starg.connstr, 30);
    if (strlen(starg.connstr) == 0)
    {
        logfile.write("connstr is null\n");
        return false;
    }

    getxmlbuffer(str, "tname", starg.tname, 50);
    if (strlen(starg.tname) == 0)
    {
        logfile.write("tname is null\n");
        return false;
    }

    getxmlbuffer(str, "totname", starg.totname, 50);
    if (strlen(starg.totname) == 0)
    {
        logfile.write("totname is null\n");
        return false;
    }

    getxmlbuffer(str, "keycol", starg.keycol, 50);
    if (strlen(starg.keycol) == 0)
    {
        logfile.write("keycol is null\n");
        return false;
    }

    getxmlbuffer(str, "where", starg.where, 500);
    if (strlen(starg.where) == 0)
    {
        logfile.write("where is null\n");
        return false;
    }

    getxmlbuffer(str, "maxcount", starg.maxcount);
    if (starg.maxcount <= 0)
    {
        starg.maxcount = 250;
    }

    getxmlbuffer(str, "starttime", starg.starttime, 30);

    getxmlbuffer(str, "timeout", starg.timeout);
    if (starg.timeout <= 30)
    {
        starg.timeout = 60;
    }

    getxmlbuffer(str, "pname", starg.pname, 50);
    return true;
}
void help()
{
    printf("Using:/project/tools/bin/deletetable logfilename xmlbuffer\n\n");

    printf("Sample:/project/tools/bin/procctl 3600 /project/tools/bin/deletetable /log/idc/deletetable_ZHOBTMIND1.log "
           "\"<connstr>idc/idcpwd@snorcl11g_128</connstr><tname>T_ZHOBTMIND1</tname>"
           "<keycol>rowid</keycol><where>where ddatetime<sysdate-0.03</where>"
           "<maxcount>10</maxcount><starttime>22,23,00,01,02,03,04,05,06,13</starttime>"
           "<timeout>120</timeout><pname>deletetable_ZHOBTMIND1</pname>\"\n\n");

    printf("本程序是共享平台的公共功能模块,用于迁移表中的数据。\n");

    printf("logfilename 本程序运行的日志文件。\n");
    printf("xmlbuffer   本程序运行的参数,用xml表示,具体如下:\n\n");

    printf("connstr     数据库的连接参数,格式:username/passwd@tnsname。\n");
    printf("tname       待迁移数据表的表名。\n");
    printf("keycol      待迁移数据表的唯一键字段名,可以用记录编号,如keyid,建议用rowid,效率最高。\n");
    printf("where       待迁移的数据需要满足的条件,即SQL语句中的where部分。\n");
    printf("maxcount    执行一次SQL语句删除的记录数,建议在100-500之间。\n");
    printf("starttime   程序运行的时间区间,例如02,13表示:如果程序运行时,踏中02时和13时则运行,其它时间不运行。"
           "如果starttime为空,本参数将失效,只要本程序启动就会执行数据迁移,"
           "为了减少对数据库的压力,数据迁移一般在业务最闲的时候时进行。\n");
    printf("timeout     本程序的超时时间,单位:秒,建议设置120以上。\n");
    printf("pname       进程名,尽可能采用易懂的、与其它进程不同的名称,方便故障排查。\n\n");
}