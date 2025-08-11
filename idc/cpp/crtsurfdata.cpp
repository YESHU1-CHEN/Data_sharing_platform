/*本程序用于生成气象站点的分钟数据*/

#include "public.h"
using namespace idc;
clogfile logfile;
void EXIT(int sig);

// pronname-省 obtid-站号 obtname-站名
// lat- 纬度 lon-经度 height-海拔
struct st_stcode
{
    char provname[31];
    char obtid[11];
    char obtname[31];
    double lat;
    double lon;
    double height;
};

// 气象站观测数据的结构体
// obtid-站点代码 ddatetime-时间
// t-气温（0.1摄氏度）p-气压（0.1百帕） u-相对湿度（0-100）wd-风向（0-360） wf-风速（0.1m/s） r-降雨量（0.1mm） vis-能见度（0.1米）
struct st_surfdata
{
    char obtid[11];     // 站点代码
    char ddatetime[15]; // 数据时间 精确到分钟
    int t;              // 气温 单位 0.1摄氏度
    int p;              // 气压 当我0.1百帕
    int u;              // 相对湿度 0-100
    int wd;             // 风向 0-360
    int wf;             // 风速 单位 0.1m/s
    int r;              // 降雨量 0.1mm
    int vis;            // 能见度 0.1米
};

// 存放所有的站点参数
list<st_stcode> stlist;

// 存放观测数据的容器
list<st_surfdata> datalist;

// 把站点参数加载入stlist中
bool loadstcode(const string &inifile);

// 根据stlist中的站点参数 生成观测数据 且存放在datalist中
void crisurfdata();

// 把容器datalist的气象观测数据写入文件 outpath-数据文件存放的目录 datafmt-数据文件的格式 取值 csv、xml、json
bool crtsurffile(const string &outpath, const string &datafmt);

cpactive m_cpactive; // 进程的心跳

char strddatetime[15];
int main(int argc, char *argv[])
{
    if (argc != 5)
    {
        // 如果参数非法，给出帮助文档。
        cout << "Using:./crtsurfdata inifile outpath logfile datafmt\n";
        cout << "Examples:/project/tools/bin/procctl 60 /project/idc/bin/crtsurfdata /project/idc/ini/stcode.ini /tmp/idc/surfdata /log/idc/crtsurfdata.log csv,xml,json\n\n";

        cout << "本程序用于生成气象站点观测的分钟数据，程序每分钟运行一次，由调度模块启动。\n";
        cout << "inifile  气象站点参数文件名。\n";
        cout << "outpath  气象站点数据文件存放的目录。\n";
        cout << "logfile  本程序运行的日志文件名。\n";
        cout << "datafmt  输出数据文件的格式，支持csv、xml和json，中间用逗号分隔。\n\n";

        return -1;
    }

    m_cpactive.addpinfo(10, "crtsurfdata"); // 加入心跳，限定10s

    // 关闭1，2并且忽视所有信号
    // 但是不要使用信号9强行终止
    closeioandsignal(true);
    signal(SIGINT, EXIT), signal(SIGTERM, EXIT); // 设置信号2和信号15
    if (logfile.open(argv[3]) == false)
    {
        cout << "logfile.open(" << argv[3] << ")failed" << endl;
        return -1;
    }
    logfile.write("crtsurfdata.cpp开始运行\n");

    memset(strddatetime, 0, sizeof(strddatetime));
    ltime(strddatetime, "yyyymmddhh24miss"); // 获取当前系统时间
    strncpy(strddatetime + 12, "00", 2);     // 把数据时间的秒固定为00

    // 1.从站点参数文件中加载站点参数 存放在stlist容器中
    if (loadstcode(argv[1]) == false)
        EXIT(-1);

    // 2.根据stlist容器中的站点参数 生成站点观测数据（随机数） 生成后的数据存放在容器中
    crisurfdata();

    // 3.把容器datalist的气象观测数据根据对应格式（argv[4]）写入文件argv[2]
    // 3）把容器datalist中的气象观测数据写入文件，outpath-数据文件存放的目录；datafmt-数据文件的格式，取值：csv、xml和json。
    if (strstr(argv[4], "csv") != 0)
        crtsurffile(argv[2], "csv");
    if (strstr(argv[4], "xml") != 0)
        crtsurffile(argv[2], "xml");
    if (strstr(argv[4], "json") != 0)
        crtsurffile(argv[2], "json");

    logfile.write("crtsurfdata.cpp结束运行\n");
    return 0;
}
void EXIT(int sig)
{
    logfile.write("程序退出 sig:%d", sig);
    cout << "程序退出" << endl;
    exit(0);
}

bool loadstcode(const string &inifile)
{
    cifile stcode_file; // 读取inifile站点参数文件的每一行
    ccmdstr m_ccmdstr;  // 拆分站点参数
    st_stcode stcode;   // 存放站点参数
    if (stcode_file.open(inifile) == false)
    {
        //%s只接收c风格
        logfile.write("stcode_file.open(%s)failed\n", inifile.c_str());
        exit(0);
    }
    string stcode_buffer;

    stcode_file.readline(stcode_buffer);

    while (stcode_file.readline(stcode_buffer))
    {
        // logfile.write("strbuffer=%s\n", stcode_buffer.c_str());
        m_ccmdstr.splittocmd(stcode_buffer, ",");
        m_ccmdstr.getvalue(0, stcode.provname, 30); // 省
        m_ccmdstr.getvalue(1, stcode.obtid, 30);    // 站号
        m_ccmdstr.getvalue(2, stcode.obtname, 30);  // 站名
        m_ccmdstr.getvalue(3, stcode.lat);          // 纬度
        m_ccmdstr.getvalue(4, stcode.lon);          // 经度
        m_ccmdstr.getvalue(5, stcode.height);       // 海拔

        stlist.push_back(stcode);
    }

    // for (auto a : stlist)
    // {
    //     logfile.write("provname=%s,obtid=%s,obtname=%s lat=%.2f lon=%.2f height=%.2f\n", a.provname, a.obtid, a.obtname, a.lat, a.lon, a.height);
    // }
    return true;
}

void crisurfdata()
{
    srand(time(0));

    st_surfdata surfdata;

    for (auto &a : stlist)
    {
        strcpy(surfdata.obtid, a.obtid);
        strcpy(surfdata.ddatetime, strddatetime);
        surfdata.t = rand() % 350;
        surfdata.p = rand() % 265 + 10000;
        surfdata.u = rand() % 101;
        surfdata.wd = rand() % 360;
        surfdata.wf = rand() % 150;
        surfdata.r = rand() % 16;
        surfdata.vis = rand() % 5001 + 100000;

        datalist.push_back(surfdata);
    }

    // for (auto &aa : datalist)
    // {
    //     logfile.write("%s,%s,%.1f,%.1f,%d,%d,%.1f,%.1f,%.1f\n", aa.obtid, aa.ddatetime, aa.t / 10.0, aa.p / 10.0, aa.u, aa.wd, aa.wf / 10.0, aa.r / 10.0, aa.vis / 10.0);
    // }
}

bool crtsurffile(const string &outpath, const string &datafmt)
{
    // cout << datafmt << endl;
    //  文件名
    string file = outpath + "/" + "SURF_ZH_" + strddatetime + "_" + to_string(getpid()) + "." + datafmt;

    cofile m_file;

    if (m_file.open(file) == false)
    {
        logfile.write("m_file.open(%s)failed\n", file);
        return false;
    }

    if (datafmt == "csv")
        m_file.writeline("站点代码,数据时间,气温,气压,相对湿度,风向,风速,降雨量,能见度\n");
    if (datafmt == "xml")
        m_file.writeline("<data>\n");
    if (datafmt == "json")
        m_file.writeline("{\"data\":[\n");

    for (auto &i : datalist)
    {
        if (datafmt == "csv")
            m_file.writeline("%s,%s,%.1f,%.1f,%d,%d,%.1f,%.1f,%.1f\n",
                             i.obtid, i.ddatetime, i.t / 10.0, i.p / 10.0, i.u, i.wd, i.wf / 10.0, i.r / 10.0, i.vis / 10.0);
        if (datafmt == "xml")
            m_file.writeline("<obtid>%s</obtid><ddatetime>%s</ddatetime><t>%.1f</t><p>%.1f</p><u>%d</u>"
                             "<wd>%d</wd><wf>%.1f</wf><r>%.1f</r><vis>%.1f</vis><endl/>\n",
                             i.obtid, i.ddatetime, i.t / 10.0, i.p / 10.0, i.u, i.wd, i.wf / 10.0, i.r / 10.0, i.vis / 10.0);
        if (datafmt == "json")
        {
            m_file.writeline("{\"obtid\":\"%s\",\"ddatetime\":\"%s\",\"t\":\"%.1f\",\"p\":\"%.1f\","
                             "\"u\":\"%d\",\"wd\":\"%d\",\"wf\":\"%.1f\",\"r\":\"%.1f\",\"vis\":\"%.1f\"}",
                             i.obtid, i.ddatetime, i.t / 10.0, i.p / 10.0, i.u, i.wd, i.wf / 10.0, i.r / 10.0, i.vis / 10.0);
            // 注意，json文件的最后一条记录不需要逗号，用以下代码特殊处理。
            static int ii = 0; // 已写入数据行数的计数器。
            if (ii < datalist.size() - 1)
            { // 如果不是最后一行。
                m_file.writeline(",\n");
                ii++;
            }
            else
                m_file.writeline("\n");
        }
    }

    if (datafmt == "xml")
        m_file.writeline("</data>\n");
    if (datafmt == "json")
        m_file.writeline("]}\n");

    m_file.closeandrename(); // 关闭临时文件，并改名为正式的文件。

    logfile.write("生成数据文件%s成功,数据时间%s,记录数%d。\n", file.c_str(), strddatetime, datalist.size());

    return true;
}