#include "public.h"
#include "_ooci.h"
using namespace idc;
clogfile logfile; // 程序运行的日志
cpactive pactive; // 程序运行的心跳
connection conn;  // 数据库对象
void EXIT(int sig);

struct st_zhobtmind
{
    char obtid[11];     // 站点代码
    char ddatetime[21]; // 数据时间
    char t[11];         // 温度
    char p[11];         // 气压
    char u[11];         // 相对湿度
    char wd[11];        // 风向
    char wf[11];        // 风速
    char r[11];         // 降雨量
    char vis[11];       // 能见度
} zhobtmind;

int main(int argc, char *argv[])
{
    // 帮助文档。
    if (argc != 5)
    {
        printf("\n");
        printf("Using:./obtmindtodb pathname connstr charset logfile\n");

        printf("Example:/project/tools/bin/procctl 10 /project/idc/bin/obtmindtodb /idcdata/surfdata "
               "\"idc/idcpwd@snorcl11g_128\" \"Simplified Chinese_China.AL32UTF8\" /log/idc/obtmindtodb.log\n\n");

        printf("本程序用于把全国气象观测数据文件入库到T_ZHOBTMIND表中,支持xml和csv两种文件格式,数据只插入,不更新。\n");
        printf("pathname 全国气象观测数据文件存放的目录。\n");
        printf("connstr  数据库连接参数:username/password@tnsname\n");
        printf("charset  数据库的字符集。\n");
        printf("logfile  本程序运行的日志文件名。\n");
        printf("程序每10秒运行一次,由procctl调度。\n\n\n");

        return -1;
    }

    // closeioandsignal();
    signal(2, EXIT);
    signal(15, EXIT);

    // 打开日志文件
    if (logfile.open(argv[4]) == false)
    {
        printf("打开日志失败\n");
        exit(-1);
    }

    // 加入心跳
    pactive.addpinfo(120, "obtmindtodb");

    sqlstatement sql;
    // 打开目录，匹配xml文件
    cdir dir;
    if (dir.opendir(argv[1], "*.xml,*.csv") == false)
    {
        logfile.write("dir.open(%s) failed\n", argv[1]);
        EXIT(-1);
    }

    while (dir.readdir())
    {
        if (conn.isopen() == false)
        {
            // 登录数据库
            if (conn.connecttodb(argv[2], argv[3]) != 0)
            {
                logfile.write("conn.connecttodb(%s %s) failed\n 错误编号:%d 错误代码:%s\n", argv[2], argv[3], conn.rc(), conn.message());
                EXIT(-1);
            }
        }
        sql.connect(&conn);
        sql.prepare("insert into T_ZHOBTMIND(obtid,ddatetime,t,p,u,wd,wf,r,vis,keyid) values(:1,to_date(:2,'yyyymmddhh24miss'),:3*10,:4*10,:5,:6,:7*10,:8*10,:9*10,SEQ_ZHOBTMIND.nextval)");
        sql.bindin(1, zhobtmind.obtid, 5);
        sql.bindin(2, zhobtmind.ddatetime, 14);
        sql.bindin(3, zhobtmind.t, 10);
        sql.bindin(4, zhobtmind.p, 10);
        sql.bindin(5, zhobtmind.u, 10);
        sql.bindin(6, zhobtmind.wd, 10);
        sql.bindin(7, zhobtmind.wf, 10);
        sql.bindin(8, zhobtmind.r, 10);
        sql.bindin(9, zhobtmind.vis, 10);
        cifile fcin;
        if (fcin.open(dir.m_ffilename) == false)
        {
            logfile.write("fcin.open(%s) failed\n", dir.m_ffilename.c_str());
            EXIT(-1);
        }
        int total = 0;  // 文件的总记录数
        int insert = 0; // 插入数
        ctimer timer;   // 耗时
        string buffer;
        if (matchstr(dir.m_ffilename, "*.xml"))
        {
            while (fcin.readline(buffer, "<endl/>"))
            {
                total++;
                memset(&zhobtmind, 0, sizeof zhobtmind);
                getxmlbuffer(buffer, "obtid", zhobtmind.obtid, 5);
                getxmlbuffer(buffer, "ddatetime", zhobtmind.ddatetime, 14);
                getxmlbuffer(buffer, "t", zhobtmind.t, 10);
                getxmlbuffer(buffer, "p", zhobtmind.p, 10);
                getxmlbuffer(buffer, "u", zhobtmind.u, 10);
                getxmlbuffer(buffer, "wd", zhobtmind.wd, 10);
                getxmlbuffer(buffer, "wf", zhobtmind.wf, 10);
                getxmlbuffer(buffer, "r", zhobtmind.r, 10);
                getxmlbuffer(buffer, "vis", zhobtmind.vis, 10);

                if (sql.execute() != 0)
                {
                    if (sql.rc() != 1)
                    {
                        logfile.write("buffer:%s\n", buffer.c_str());
                        logfile.write("sql.execute() failed\n%s\n%s\n", sql.sql(), sql.message());
                    }
                }
                else
                    insert++;
            }
        }
        else
        {
            fcin.readline(buffer);
            while (fcin.readline(buffer))
            {
                // 站点代码,数据时间,气温,气压,相对湿度,风向,风速,降雨量,能见度
                if (buffer.size() == 0)
                    continue;
                total++;
                memset(&zhobtmind, 0, sizeof zhobtmind);
                ccmdstr cmd;
                cmd.splittocmd(buffer, ",");
                cmd.getvalue(0, zhobtmind.obtid, 5);
                cmd.getvalue(1, zhobtmind.ddatetime, 14);
                cmd.getvalue(2, zhobtmind.t, 10);
                cmd.getvalue(3, zhobtmind.p, 10);
                cmd.getvalue(4, zhobtmind.u, 10);
                cmd.getvalue(5, zhobtmind.wd, 10);
                cmd.getvalue(6, zhobtmind.wf, 10);
                cmd.getvalue(7, zhobtmind.r, 10);
                cmd.getvalue(8, zhobtmind.vis, 10);
                if (sql.execute() != 0)
                {
                    if (sql.rc() != 1)
                    {
                        logfile.write("buffer:%s\n", buffer.c_str());
                        logfile.write("sql.execute() failed\n%s\n%s\n", sql.sql(), sql.message());
                    }
                }
                else
                    insert++;
            }
        }
        fcin.closeandremove();
        conn.commit();
        logfile.write("已处理文件%s(total=%d,insert=%d),耗时%.2f秒\n", dir.m_ffilename.c_str(), total, insert, timer.elapsed());
    }
    return 0;
}

void EXIT(int sig)
{
    logfile.write("退出信号:%d\n", sig);
    exit(0);
}