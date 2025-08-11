#include "_tools.h"
using namespace idc;
void help();
clogfile logfile;
cpactive pactive;
bool xmltoarg(const string &str);
connection conn;
void EXIT(int sig);
bool syncref_();
struct st_arg
{
    char localconnstr[301];  // 本地数据库的连接方式
    char charset[301];       // 数据库的字符集
    char linktname[301];     // dblink指向的远程表名
    char localtname[301];    // 本地表名
    char remotecols[501];    // 远程表的字段列表
    char localcols[501];     // 本地表的字段列表
    char rwhere[501];        // 同步数据的条件，填充在远程表的查询语句后，为空表示同步所有的数据
    char lwhere[501];        // 同步数据的条件，填充在本地表的删除语句后，为空表示同步所有的数据
    int synctype;            // 同步方式:1不分批次刷新，2分批次刷新
    int timeout;             // 超时时间
    char panme[51];          // 程序名
    char remoteconnstr[301]; // 远程数据库的连接方式
    char remotetname[301];   // 没有dblink的远程表名
    char remotekeycol[301];  // 远程表的键值字段名，必须唯一
    char localkeycol[301];   // 本地表的键值字段名，必须唯一
    int keylen;              // 键值字段的长度
    int maxcount;            // 执行一次同步操作的记录数
} starg;
int main(int argc, char *argv[])
{
    if (argc != 3)
    {
        help();
    }
    signal(2, EXIT);
    signal(15, EXIT);
    if (logfile.open(argv[1]) == false)
    {
        return -1;
    }
    if (xmltoarg(argv[2]) == false)
    {
        return -1;
    }
    pactive.addpinfo(starg.timeout, starg.panme);
    if (conn.connecttodb(starg.localconnstr, starg.charset) != 0)
    {
        logfile.write("conn.connecttodb() failed\n 错误代码:%d 错误信息:%s\n", conn.rc(), conn.message());
        return -1;
    }
    syncref_();
}
bool syncref_()
{
    ctcols tcols;
    tcols.allcols(conn, starg.localtname);
    if (strlen(starg.localcols) == 0)
    {
        strcpy(starg.localcols, tcols.m_allcols.c_str());
    }
    if (strlen(starg.remotecols) == 0)
    {
        strcpy(starg.remotecols, tcols.m_allcols.c_str());
    }
    if (starg.synctype == 1)
    {
        pactive.uptatime();
        ctimer timer;
        logfile.write("sync %s to %s ...", starg.linktname, starg.localtname);
        string del = sformat("delete from %s %s", starg.localtname, starg.lwhere);
        string ins = sformat("insert into %s(%s) select %s from %s %s", starg.localtname, starg.localcols, starg.remotecols, starg.linktname, starg.rwhere);
        sqlstatement del_(&conn);
        sqlstatement ins_(&conn);
        del_.prepare(del);
        ins_.prepare(ins);
        if (del_.execute() != 0)
        {
            logfile.write("del_.execute() failed\n SQL语句:%s\n 错误代码:%d 错误信息:%s\n", del_.sql(), del_.rc(), del_.message());
            conn.rollback();
            return false;
        }
        pactive.uptatime();
        if (ins_.execute() != 0)
        {
            logfile.write("ins_.execute() failed\n SQL语句:%s\n 错误代码:%d 错误信息:%s\n", ins_.sql(), ins_.rc(), ins_.message());
            conn.rollback();
            return false;
        }
        logfile << " " << ins_.rpc() << " rows in " << timer.elapsed() << "sec.\n";
        conn.commit();
        return true;
    }
    else
    {
        pactive.uptatime();
        ctimer timer;
        connection reconn;
        if (reconn.connecttodb(starg.remoteconnstr, starg.charset) != 0)
        {
            logfile.write("reconn.connecttodb() failed\n 错误代码:%d 错误信息:%s\n", reconn.rc(), reconn.message());
            return false;
        }

        string sel = sformat("select %s from %s %s", starg.remotekeycol, starg.remotetname, starg.rwhere);
        string del = sformat("delete from %s where %s in(", starg.localtname, starg.localkeycol);
        string ins = sformat("insert into %s(%s) select %s from %s where %s in(", starg.localtname, starg.localcols, starg.remotecols, starg.linktname, starg.remotekeycol);
        char res[starg.maxcount + 1][starg.keylen + 1];
        pactive.uptatime();
        for (int i = 1; i <= starg.maxcount; i++)
        {
            del += sformat(":%d,", i);
            ins += sformat(":%d,", i);
        }
        deleterstr(del, ',');
        deleterstr(ins, ',');
        del += ')';
        ins += ')';
        char key[starg.keylen + 1];
        sqlstatement sel_(&reconn);
        sel_.prepare(sel);
        sel_.bindout(1, key, starg.keylen);
        sqlstatement del_(&conn);
        del_.prepare(del);
        sqlstatement ins_(&conn);
        ins_.prepare(ins);
        pactive.uptatime();
        for (int i = 1; i <= starg.maxcount; i++)
        {
            del_.bindin(i, res[i]);
            ins_.bindin(i, res[i]);
        }
        pactive.uptatime();
        if (sel_.execute() != 0)
        {
            logfile.write("sel_.execute() failed\n SQL语句:%s\n 错误代码:%d 错误信息:%s\n", sel_.sql(), sel_.rc(), sel_.message());
            reconn.rollback();
            return false;
        }
        int cnt = 0;
        logfile.write("sync %s to %s ...", starg.linktname, starg.localtname);
        memset(res, 0, sizeof res);
        while (sel_.next() == 0)
        {
            pactive.uptatime();
            cnt++;
            strcpy(res[cnt], key);
            memset(key, 0, sizeof key);
            if (cnt >= starg.maxcount)
            {
                pactive.uptatime();
                if (del_.execute() != 0)
                {
                    logfile.write("del_.execute() failed\n SQL语句:%s\n 错误代码:%d 错误信息:%s\n", del_.sql(), del_.rc(), del_.message());
                    conn.rollback();
                    return false;
                }
                pactive.uptatime();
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
        }
        if (cnt > 0)
        {
            pactive.uptatime();
            if (del_.execute() != 0)
            {
                logfile.write("del_.execute() failed\n SQL语句:%s\n 错误代码:%d 错误信息:%s\n", del_.sql(), del_.rc(), del_.message());
                conn.rollback();
                return false;
            }
            pactive.uptatime();
            if (ins_.execute() != 0)
            {
                logfile.write("ins_.execute() failed\n SQL语句:%s\n 错误代码:%d 错误信息:%s\n", ins_.sql(), ins_.rc(), ins_.message());
                conn.rollback();
                return false;
            }
            conn.commit();
        }
        logfile << " " << sel_.rpc() << " rows in " << timer.elapsed() << "sec.\n";
        return true;
    }
    return true;
}
void EXIT(int sig)
{
    logfile.write("程序退出,退出信号:%d\n", sig);
    exit(0);
}
bool xmltoarg(const string &str)
{

    getxmlbuffer(str, "synctype", starg.synctype);
    if (starg.synctype != 1 && starg.synctype != 2)
    {
        logfile.write("synctype is error\n");
        return false;
    }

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

    getxmlbuffer(str, "linktname", starg.linktname, 300);
    if (strlen(starg.linktname) == 0)
    {
        logfile.write("linktname is null\n");
        return false;
    }

    getxmlbuffer(str, "remotecols", starg.remotecols, 500);
    if (strlen(starg.remotecols) == 0)
    {
        logfile.write("remotecols is null\n");
        return false;
    }

    getxmlbuffer(str, "localtname", starg.localtname, 300);
    if (strlen(starg.localtname) == 0)
    {
        logfile.write("localtname is null\n");
        return false;
    }

    getxmlbuffer(str, "localcols", starg.localcols, 500);
    if (strlen(starg.localcols) == 0)
    {
        logfile.write("localcols is null\n");
        return false;
    }

    getxmlbuffer(str, "rwhere", starg.rwhere, 500);

    getxmlbuffer(str, "lwhere", starg.lwhere, 500);

    getxmlbuffer(str, "timeout", starg.timeout);
    if (starg.timeout <= 30)
    {
        starg.timeout = 120;
    }

    getxmlbuffer(str, "remoteconnstr", starg.remoteconnstr, 300);
    if (starg.synctype == 2 && strlen(starg.remoteconnstr) == 0)
    {
        logfile.write("remoteconnstr is null\n");
        return false;
    }

    getxmlbuffer(str, "remotetname", starg.remotetname, 300);
    if (starg.synctype == 2 && strlen(starg.remotetname) == 0)
    {
        logfile.write("remotetname is null\n");
        return false;
    }

    getxmlbuffer(str, "remotekeycol", starg.remotekeycol, 300);
    if (starg.synctype == 2 && strlen(starg.remotekeycol) == 0)
    {
        logfile.write("remotekeycol is null\n");
        return false;
    }

    getxmlbuffer(str, "localkeycol", starg.localkeycol, 300);
    if (starg.synctype == 2 && strlen(starg.localkeycol) == 0)
    {
        logfile.write("localkeycol is null\n");
        return false;
    }

    getxmlbuffer(str, "keylen", starg.keylen);

    getxmlbuffer(str, "maxcount", starg.maxcount);
    if (starg.maxcount <= 0)
    {
        starg.maxcount = 100;
    }

    getxmlbuffer(str, "pname", starg.panme, 50);
    return true;
}
void help()
{
    printf("Using:/project/tools/bin/syncref logfilename xmlbuffer\n\n");

    printf("不分批同步,把T_ZHOBTCODE1@db128同步到T_ZHOBTCODE2。\n");
    printf("Sample:/project/tools/bin/procctl 10 /project/tools/bin/syncref /log/idc/syncref_ZHOBTCODE2.log "
           "\"<localconnstr>idc/idcpwd@snorcl11g_128</localconnstr><charset>Simplified Chinese_China.AL32UTF8</charset>"
           "<linktname>T_ZHOBTCODE1@db128</linktname><localtname>T_ZHOBTCODE2</localtname>"
           "<remotecols>obtid,cityname,provname,lat,lon,height,upttime,keyid</remotecols>"
           "<localcols>stid,cityname,provname,lat,lon,height,upttime,recid</localcols>"
           "<rwhere>where obtid like '57%%%%'</rwhere><lwhere>where stid like '57%%%%'</lwhere>"
           "<synctype>1</synctype><timeout>50</timeout><pname>syncref_ZHOBTCODE2</pname>\"\n\n");

    printf("分批同步,把T_ZHOBTCODE1@db128同步到T_ZHOBTCODE3。\n");
    printf("因为测试的需要,xmltodb程序每次会删除T_ZHOBTCODE1@db128中的数据,全部的记录重新入库,keyid会变。\n");
    printf("所以,以下脚本不能用keyid,要用obtid,用keyid会出问题,可以试试。\n");
    printf("       /project/tools/bin/procctl 10 /project/tools/bin/syncref /log/idc/syncref_ZHOBTCODE3.log "
           "\"<localconnstr>idc/idcpwd@snorcl11g_128</localconnstr><charset>Simplified Chinese_China.AL32UTF8</charset>"
           "<linktname>T_ZHOBTCODE1@db128</linktname><localtname>T_ZHOBTCODE3</localtname>"
           "<remotecols>obtid,cityname,provname,lat,lon,height,upttime,keyid</remotecols>"
           "<localcols>stid,cityname,provname,lat,lon,height,upttime,recid</localcols>"
           "<rwhere>where obtid like '57%%%%'</rwhere>"
           "<synctype>2</synctype><remoteconnstr>idc/idcpwd@snorcl11g_128</remoteconnstr>"
           "<remotetname>T_ZHOBTCODE1</remotetname><remotekeycol>obtid</remotekeycol>"
           "<localkeycol>stid</localkeycol><keylen>5</keylen>"
           "<maxcount>10</maxcount><timeout>50</timeout><pname>syncref_ZHOBTCODE3</pname>\"\n\n");

    printf("分批同步,把T_ZHOBTMIND1@db128同步到T_ZHOBTMIND2。\n");
    printf("       /project/tools/bin/procctl 10 /project/tools/bin/syncref /log/idc/syncref_ZHOBTMIND2.log "
           "\"<localconnstr>idc/idcpwd@snorcl11g_128</localconnstr><charset>Simplified Chinese_China.AL32UTF8</charset>"
           "<linktname>T_ZHOBTMIND1@db128</linktname><localtname>T_ZHOBTMIND2</localtname>"
           "<remotecols>obtid,ddatetime,t,p,u,wd,wf,r,vis,upttime,keyid</remotecols>"
           "<localcols>stid,ddatetime,t,p,u,wd,wf,r,vis,upttime,recid</localcols>"
           "<rwhere>where ddatetime>sysdate-10/1440</rwhere>"
           "<synctype>2</synctype><remoteconnstr>idc/idcpwd@snorcl11g_128</remoteconnstr>"
           "<remotetname>T_ZHOBTMIND1</remotetname><remotekeycol>keyid</remotekeycol>"
           "<localkeycol>recid</localkeycol><keylen>15</keylen>"
           "<maxcount>10</maxcount><timeout>50</timeout><pname>syncref_ZHOBTMIND2</pname>\"\n\n");

    printf("本程序是共享平台的公共功能模块,采用刷新的方法同步Oracle数据库之间的表。\n\n");

    printf("logfilename   本程序运行的日志文件。\n");
    printf("xmlbuffer     本程序运行的参数,用xml表示,具体如下:\n\n");

    printf("localconnstr  本地数据库的连接参数,格式:username/passwd@tnsname。\n");
    printf("charset       数据库的字符集,这个参数要与本地和远程数据库保持一致,否则会出现中文乱码的情况。\n");

    printf("linktname      dblink指向的远程表名,如T_ZHOBTCODE1@db128。\n");
    printf("localtname    本地表名,如T_ZHOBTCODE2。\n");

    printf("remotecols    远程表的字段列表,用于填充在select和from之间,所以,remotecols可以是真实的字段,"
           "也可以是函数的返回值或者运算结果。如果本参数为空,就用localtname表的字段列表填充。\n");
    printf("localcols     本地表的字段列表,与remotecols不同,它必须是真实存在的字段。如果本参数为空,"
           "就用localtname表的字段列表填充。\n");

    printf("rwhere        同步数据的条件,填充在远程表的查询语句之后,为空则表示同步全部的记录。\n");
    printf("lwhere        同步数据的条件,填充在本地表的删除语句之后,为空则表示同步全部的记录。\n");

    printf("synctype      同步方式:1-不分批刷新:2-分批刷新。\n");

    printf("remoteconnstr 远程数据库的连接参数,格式与localconnstr相同,当synctype==2时有效。\n");
    printf("remotetname   没有dblink的远程表名,当synctype==2时有效。\n");
    printf("remotekeycol  远程表的键值字段名,必须是唯一的,当synctype==2时有效。\n");
    printf("localkeycol   本地表的键值字段名,必须是唯一的,当synctype==2时有效。\n");
    printf("keylen        键值字段的长度,当synctype==2时有效。\n");
    printf("maxcount      执行一次同步操作的记录数,当synctype==2时有效。\n");

    printf("timeout       本程序的超时时间,单位:秒,视数据量的大小而定,建议设置30以上。\n");
    printf("pname         本程序运行时的进程名,尽可能采用易懂的、与其它进程不同的名称,方便故障排查。\n\n");
    printf("注意:\n"
           "1)remotekeycol和localkeycol字段的选取很重要,如果是自增字段,那么在远程表中数据生成后自增字段的值不可改变,否则同步会失败；\n"
           "2)当远程表中存在delete操作时,无法分批刷新,因为远程表的记录被delete后就找不到了,无法从本地表中执行delete操作。\n\n\n");
}