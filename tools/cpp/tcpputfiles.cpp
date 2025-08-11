#include "public.h"
using namespace idc;

// 程序运行的日志文件
clogfile logfile;
// 程序运行的客户端程序
ctcpclient client;
// 进程的心跳
cpactive m_cpactive;

string strrecvbuffer; // 接收报文的buffer
string strsendbuffer; // 发送报文的buffer

// 程序运行参数的结构体
struct st_arg
{
    int clienttype;          // 客户端类型 1-上传文件 2-下载文件 本程序固定填1
    char ip[31];             // 服务端的ip地址
    int port;                // 服务端的端口
    char clientpath[256];    // 本地文件存放的根目录
    int ptype;               // 文件上传成功后本地文件的处理方式 1-删除文件 2-移动文件到备份目录
    char clientpathbak[256]; // 文件上传后本地文件备份的根目录 当ptype=2时有效
    bool andchild;           // 是否上传clientpath目录下各级子目录的文件 true-是 false-否
    char matchname[256];     // 待上传文件名的匹配规则
    char srvpath[256];       // 服务端文件存放的根目录
    int timetvl;             // 扫描本地目录文件的时间间隔 单位1/s
    int timeout;             // 进程心跳超时时间
    char panme[51];          // 进程名
} starg;

void EXIT(int sig);
bool activetest(); // 心跳
void _help();
bool _xmltoarg(const char *strxmlbuffer);                  // 解析xml得到进程所需参数
bool login(const char *argv);                              // 发送初始化报文
bool _tcpputfiles(bool &flag);                             // 文件上传的主函数，执行一次文件上传的任务
bool ackmessage(const string &strrecvbuffer);              // 处理传输文件的响应报文（删除或者转存本地的文件）
bool sendfile(const string &filename, const int filesize); // 把文件的内容发送给对端

int main(int argc, char *argv[])
{
    if (argc != 3)
    {
        _help();
        return -1;
    }
    closeioandsignal();
    signal(2, EXIT);
    signal(15, EXIT);

    // 打开文件日志
    if (logfile.open(argv[1]) == false)
    {
        cout << sformat("logfile.open(%s) failed\n", argv[1]) << endl;
        return -1;
    }

    if (_xmltoarg(argv[2]) == false)
    {
        logfile.write("_xmltoarg() failed\n");
        return -1;
    }

    m_cpactive.addpinfo(starg.timeout, starg.panme);
    // 链接服务端
    if (client.connect(starg.ip, starg.port) == false)
    {
        logfile.write("client.connect(%s,%d) failed\n", starg.ip, starg.port);
        EXIT(-1);
    }

    // 登录服务端，向服务端发送初始报文
    if (login(argv[2]) == false)
    {
        logfile.write("login() failed\n");
        EXIT(-1);
    }
    bool flag = true;
    while (true)
    {
        // 发送文件
        if (_tcpputfiles(flag) == false)
        {
            logfile.write("_tcpputfiles() failed\n");
            EXIT(-1);
        }
        if (flag == false)
            sleep(starg.timetvl);
        // 发送心跳
        if (activetest() == false)
            break;
        m_cpactive.uptatime();
    }
    EXIT(0);
}

void EXIT(int sig)
{
    cout << "程序退出" << endl;
    exit(0);
}

bool activetest()
{
    strsendbuffer = "<activetest>ok</activetest>";
    logfile.write("发送:%s\n", strsendbuffer.c_str());
    if (client.write(strsendbuffer) == false)
    {
        logfile.write("server.write() failed\n");
        return false;
    }

    if (client.read(strrecvbuffer, 10) == false)
    {
        logfile.write("server.read() failed\n");
        return false;
    }
    logfile.write("接收:%s\n", strrecvbuffer.c_str());
    return true;
}

// 程序的帮助文档。
void _help()
{
    printf("\n");
    printf("Using:/project/tools/bin/tcpputfiles logfilename xmlbuffer\n\n");

    printf("Sample:/project/tools/bin/procctl 20 /project/tools/bin/tcpputfiles /log/idc/tcpputfiles_surfdata.log "
           "\"<ip>192.168.150.128</ip><port>5005</port>"
           "<clientpath>/tmp/client</clientpath><ptype>1</ptype>"
           "<srvpath>/tmp/server</srvpath>"
           "<andchild>true</andchild><matchname>*.xml,*.txt,*.csv</matchname><timetvl>10</timetvl>"
           "<timeout>50</timeout><pname>tcpputfiles_surfdata</pname>\"\n\n");

    printf("本程序是数据中心的公共功能模块，采用tcp协议把文件上传给服务端。\n");
    printf("logfilename   本程序运行的日志文件。\n");
    printf("xmlbuffer     本程序运行的参数，如下：\n");
    printf("ip            服务端的IP地址。\n");
    printf("port          服务端的端口。\n");
    printf("ptype         文件上传成功后的处理方式：1-删除文件；2-移动到备份目录。\n");
    printf("clientpath    本地文件存放的根目录。\n");
    printf("clientpathbak 文件成功上传后，本地文件备份的根目录，当ptype==2时有效。\n");
    printf("andchild      是否上传clientpath目录下各级子目录的文件，true-是；false-否，缺省为false。\n");
    printf("matchname     待上传文件名的匹配规则，如\"*.TXT,*.XML\"\n");
    printf("srvpath       服务端文件存放的根目录。\n");
    printf("timetvl       扫描本地目录文件的时间间隔，单位：秒，取值在1-30之间。\n");
    printf("timeout       本程序的超时时间，单位：秒，视文件大小和网络带宽而定，建议设置50以上。\n");
    printf("pname         进程名，尽可能采用易懂的、与其它进程不同的名称，方便故障排查。\n\n");
}

// 解析xml得到进程所需参数
bool _xmltoarg(const char *strxmlbuffer)
{
    memset(&starg, 0, sizeof(struct st_arg));

    getxmlbuffer(strxmlbuffer, "ip", starg.ip, 30);
    if (strlen(starg.ip) == 0)
    {
        logfile.write("ip is null\n");
        return false;
    }

    getxmlbuffer(strxmlbuffer, "port", starg.port);
    if (starg.port == 0)
    {
        logfile.write("port is null\n");
        return false;
    }

    getxmlbuffer(strxmlbuffer, "ptype", starg.ptype);
    if (starg.ptype != 1 && starg.ptype != 2)
    {
        logfile.write("ptype not in(1,2)\n");
        return false;
    }

    getxmlbuffer(strxmlbuffer, "clientpath", starg.clientpath, 256);
    if (strlen(starg.clientpath) == 0)
    {
        logfile.write("clientpath is null\n");
        return false;
    }

    getxmlbuffer(strxmlbuffer, "clientpathbak", starg.clientpathbak, 256);
    if (starg.ptype == 2 && strlen(starg.clientpathbak) == 0)
    {
        logfile.write("clientpathbak is null\n");
        return false;
    }

    getxmlbuffer(strxmlbuffer, "andchild", starg.andchild);

    getxmlbuffer(strxmlbuffer, "matchname", starg.matchname, 256);
    if (strlen(starg.matchname) == 0)
    {
        logfile.write("matchname is null\n");
        return false;
    }

    getxmlbuffer(strxmlbuffer, "srvpath", starg.srvpath, 256);
    if (strlen(starg.srvpath) == 0)
    {
        logfile.write("srvpath is null\n");
        return false;
    }

    getxmlbuffer(strxmlbuffer, "timetvl", starg.timetvl);
    if (starg.timetvl > 30)
    {
        starg.timetvl = 30;
    }

    getxmlbuffer(strxmlbuffer, "timeout", starg.timeout);
    if (starg.timeout == 0)
    {
        logfile.write("timeout is null\n");
        return false;
    }
    if (starg.timeout < 50)
        starg.timeout = 50;

    return true;
}
// 发送初始化报文
bool login(const char *argv)
{
    sformat(strsendbuffer, "<clienttype>1</clienttype>%s", argv);
    logfile.write("发送:%s\n", strsendbuffer.c_str());
    if (client.write(strsendbuffer) == false)
    {
        logfile.write("client.write() failed\n");
        return false;
    }

    if (client.read(strrecvbuffer, 10) == false)
    {
        logfile.write("client.read() failed\n");
        return false;
    }
    logfile.write("接收:%s\n", strrecvbuffer.c_str());
    logfile.write("登录(%s %d)成功\n", starg.ip, starg.port);
    return true;
}

// 文件上传的主函数，执行一次文件上传的任务
bool _tcpputfiles(bool &flag)
{
    m_cpactive.uptatime();
    flag = false;
    cdir dir;
    if (dir.opendir(starg.clientpath, starg.matchname, 10000, starg.andchild) == false)
    {
        logfile.write("dir.opendir() failed\n");
        return false;
    }

    int cnt1 = 0; // 发送报文计数器
    int cnt2 = 0; // 接收报文计数器
    while (dir.readdir())
    {
        flag = true;
        // 把文件绝对路径 修改时间 文件大小组成报文 发送给对端
        sformat(strsendbuffer, "<filename>%s</filename><mtime>%s</mtime><size>%d</size>", dir.m_ffilename.c_str(), dir.m_mtime.c_str(), dir.m_filesize);
        if (client.write(strsendbuffer) == false)
        {
            logfile.write("client.write(%s)\n", strsendbuffer.c_str());
            return false;
        }
        cnt1++;
        logfile.write("send %s(%d)...", dir.m_ffilename.c_str(), dir.m_filesize);
        // 将文件传输到对端
        if (sendfile(dir.m_ffilename, dir.m_filesize) == false)
        {
            logfile << "failed\n";
            client.close();
            return false;
        }
        else
        {
            logfile << "ok\n";
        }

        m_cpactive.uptatime();

        // 接收服务端报文
        while (client.read(strrecvbuffer, -1))
        {
            logfile.write("strrecvbuffer=%s\n", strrecvbuffer.c_str());
            cnt2++;
            // 处理服务端报文（将文件删除或者移动到备份目录）
            ackmessage(strrecvbuffer);
        }
    }
    while (cnt2 < cnt1)
    {
        if (client.read(strrecvbuffer, 10) == false)
        {
            logfile.write("client.read() failed");
            break;
        }
        // 处理服务端报文（将文件删除或者移动到备份目录）
        ackmessage(strrecvbuffer);
        logfile.write("strrecvbuffer=%s\n", strrecvbuffer.c_str());
        cnt2++;
    }
    return true;
}

bool ackmessage(const string &strrecvbuffer)
{
    string filename;
    string result;
    getxmlbuffer(strrecvbuffer, "filename", filename);
    getxmlbuffer(strrecvbuffer, "result", result);

    // 下次会重新上传
    if (result != "ok")
    {
        logfile.write("\n111111111111111111111111111111111%s\n", strrecvbuffer.c_str());
        return true;
    }

    // 删除文件
    if (starg.ptype == 1)
    {
        if (remove(filename.c_str()) != 0)
        {
            logfile.write("remove(%s) failed\n", filename.c_str());
            return false;
        }
    }

    // 将文件移动到备份目录
    if (starg.ptype == 2)
    {
        string filenamebak = filename;
        replacestr(filenamebak, starg.clientpath, starg.clientpathbak, false);
        if (renamefile(filename, filenamebak) == false)
        {
            logfile.write("renamefile(%s %s) failed\n", filename.c_str(), filenamebak.c_str());
            return false;
        }
    }
    return true;
}

// 把文件的内容发送给对端
bool sendfile(const string &filename, const int filesize)
{
    // logfile.write("%s     %d\n", filename.c_str(), filesize);
    m_cpactive.uptatime();
    int onread = 0;     // 每次打算从文件中读取的字节数
    char buffer[1000];  // 存放读取数据的buffer
    int totalbytes = 0; // 从文件中已读取的字节总数
    cifile ifile;

    if (ifile.open(filename, ios::in | ios::binary) == false)
        return false;

    while (true)
    {
        memset(buffer, 0, sizeof(buffer));

        if (filesize - totalbytes > 1000)
            onread = 1000;
        else
            onread = filesize - totalbytes;
        ifile.read(buffer, onread);
        if (client.write(buffer, onread) == false)
            return false;

        totalbytes += onread;
        if (totalbytes == filesize)
            break;
    }
    return true;
}