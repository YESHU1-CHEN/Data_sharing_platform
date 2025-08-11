#include "public.h"
#include "_ooci.h"
using namespace idc;
void EXIT(int sig);

clogfile logfile; // 日志文件

connection conn; // oracle数据库连接

cpactive pactive; // 程序心跳

struct st_stcode
{
    char provname[31]; // 省名
    char obtid[11];    // 站号
    char cityname[31]; // 站名
    char lat[11];      // 纬度
    char lon[11];      // 经度
    char height[11];   // 海拔高度
    int lat_;
    int lon_;
    int height_;
} stcode;

list<struct st_stcode> stcodelist;  // 存放所有的站点参数
bool loadstcode(const string &str); // 下载站点参数函数
int main(int argc, char *argv[])
{
    // 帮助文档。;
    if (argc != 5)
    {
        cout << argc << endl;
        printf("\n");
        printf("Using:./obtcodetodb inifile connstr charset logfile\n");

        printf("Example:/project/tools/bin/procctl 120 /project/idc/bin/obtcodetodb /project/idc/ini/stcode.ini "
               "\"idc/idcpwd@snorcl11g_128\" \"Simplified Chinese_China.AL32UTF8\" /log/idc/obtcodetodb.log\n\n");

        printf("本程序用于把全国气象站点参数数据保存到数据库的T_ZHOBTCODE表中,如果站点不存在则插入,站点已存在则更新。\n");
        printf("inifile 全国气象站点参数文件名（全路径）。\n");
        printf("connstr 数据库连接参数:username/password@tnsname\n");
        printf("charset 数据库的字符集。\n");
        printf("logfile 本程序运行的日志文件名。\n");
        printf("程序每120秒运行一次,由procctl调度。\n\n\n");

        return -1;
    }

    // closeioandsignal();
    signal(2, EXIT);
    signal(15, EXIT);

    // 打开文件日志
    if (logfile.open(argv[4]) == false)
    {
        printf("打开%s失败\n", argv[4]);
        return -1;
    }

    // 登录数据库
    if (conn.connecttodb(argv[2], argv[3]) != 0)
    {
        logfile.write("conn.connecttodb(%s, %s) failed\n 错误编号%d 错误代码%s\n", argv[2], argv[3], conn.rc(), conn.message());
        return -1;
    }

    // 加入心跳
    pactive.addpinfo(120, "obtcodetodb");

    // 打开气象站点参数文件
    cifile fcin;
    if (fcin.open(argv[1]) == false)
    {
        logfile.write("fcin.open(%s) failed\n ", argv[1]);
        return -1;
    }

    // 从气象站点参数文件中下载气象站点参数
    if (loadstcode(argv[1]) == false)
    {
        cout << stcode.obtid << endl;
        ;
        return -1;
    }
    logfile.write("loaddown %s ok\n", argv[1]);

    // 准备插入的sql语句
    sqlstatement sql1(&conn);
    sql1.prepare("insert into T_ZHOBTCODE(obtid,cityname,provname,lat,lon,height,keyid) values(:1,:2,:3,:4,:5,:6,SEQ_ZHOBTCODE.nextval)");
    sql1.bindin(1, stcode.obtid, 5);
    sql1.bindin(2, stcode.cityname, 30);
    sql1.bindin(3, stcode.provname, 30);
    sql1.bindin(4, stcode.lat_);
    sql1.bindin(5, stcode.lon_);
    sql1.bindin(6, stcode.height_);

    // 准备更新的sql语句
    sqlstatement sql2(&conn);
    sql2.prepare("update T_ZHOBTCODE set cityname=:1,provname=:2,lat=:3,lon=:4,height=:5,uptime=sysdate where obtid=:6");
    sql2.bindin(1, stcode.cityname, 30);
    sql2.bindin(2, stcode.provname, 30);
    sql2.bindin(3, stcode.lat_);
    sql2.bindin(4, stcode.lon_);
    sql2.bindin(5, stcode.height_);
    sql2.bindin(6, stcode.obtid, 5);

    int insert = 0;
    int update = 0;
    ctimer timer;
    // 遍历容器，处理事务
    int cnt = 0;
    for (auto &i : stcodelist)
    {
        stcode = i;
        // cout << stcode.obtid << endl;
        pactive.uptatime();
        if (sql1.execute() != 0) // 执行插入
        {
            if (sql1.rc() == 1) // 违反唯一性约束
            {
                if (sql2.execute() != 0) // 执行更新
                {
                    logfile.write("sql2.execute() failed\n%s\n%s\n", sql2.sql(), sql2.message());
                    EXIT(-1);
                }
                else
                    update++;
            }
            else
            {
                logfile.write("sql1.execute() failed\n%s\n%s\n", sql1.sql(), sql1.message());
                logfile.write("insert into T_ZHOBTCODE(obtid,cityname,provname,lat,lon,height,keyid) values(%s,%s,%s,%d,%d,%d,SEQ_ZHOBTCODE.nextval)\n",
                              stcode.obtid, stcode.cityname, stcode.provname, stcode.lat_, stcode.lon_, stcode.height_);
                logfile.write("cnt:%d\n", cnt);
                EXIT(-1);
            }
        }
        else
            insert++;
    }
    logfile.write("总记录数=:%d,插入=%d,更新=%d,耗时=%.2f秒\n", stcodelist.size(), insert, update, timer.elapsed());
    // 提交事务
    conn.commit();
    return 0;
}
// 下载站点参数函数
bool loadstcode(const string &str)
{
    // 打开气象站点参数文件
    cifile fcin;
    if (fcin.open(str) == false)
    {
        logfile.write("fcin.open(%s) failed\n ", str.c_str());
        return false;
    }

    // 省   站号  站名 纬度   经度  海拔高度
    string buffer; // 获取文件的每一行
    ccmdstr cmd;   // 获取文件的每一行的拆分字段
    while (fcin.readline(buffer) == true)
    {
        pactive.uptatime();
        memset(&stcode, 0, sizeof stcode);
        cmd.splittocmd(buffer, ",");
        cmd.getvalue(0, stcode.provname, 30);
        cmd.getvalue(1, stcode.obtid, 10);
        cmd.getvalue(2, stcode.cityname, 30);
        cmd.getvalue(3, stcode.lat, 10);
        cmd.getvalue(4, stcode.lon, 10);
        cmd.getvalue(5, stcode.height, 10);
        stcode.lat_ = int(atof(stcode.lat) * 100);
        stcode.lon_ = int(atof(stcode.lon) * 100);
        stcode.height_ = int(atof(stcode.height) * 10);
        if (stcode.obtid == NULL)
            break;
        stcodelist.emplace_back(stcode);
        // cout << stcode.obtid << endl;
        // logfile.write("%s %s %s %s %s %s\n", stcode.provname, stcode.obtid, stcode.cityname, stcode.lat, stcode.lon, stcode.height);
    }
    return true;
}

void EXIT(int sig)
{
    logfile.write("程序退出,退出信号:%d\n", sig);
    exit(0);
}