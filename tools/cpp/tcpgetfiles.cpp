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
    int clienttype;       // 客户端类型 1-上传文件 2-下载文件 本程序固定填2
    char ip[31];          // 服务端的ip地址
    int port;             // 服务端的端口
    char clientpath[256]; // 本地文件存放的根目录
    int ptype;            // 文件上传成功后服务端文件的处理方式 1-删除文件 2-移动文件到备份目录
    char srvpathbak[256]; // 文件上传后服务端文件备份的根目录 当ptype=2时有效
    bool andchild;        // 是否下载clientpath目录下各级子目录的文件 true-是 false-否
    char matchname[256];  // 待下载文件名的匹配规则
    char srvpath[256];    // 服务端文件存放的根目录
    int timetvl;          // 扫描服务端目录文件的时间间隔 单位1/s
    int timeout;          // 进程心跳超时时间
    char panme[51];       // 进程名
} starg;

void EXIT(int sig);
bool activetest(); // 心跳
void _help();
bool _xmltoarg(const char *strxmlbuffer);                                 // 解析xml得到进程所需参数
bool login(const char *argv);                                             // 发送初始化报文
bool recvfile(const string &filename, const string &mtime, int filesize); // 接收文件内容
void recvfilesmain();                                                     // 接收文件主函数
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

    m_cpactive.uptatime();

    // 接收服务端文件
    recvfilesmain();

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

    printf("本程序是数据中心的公共功能模块，采用tcp协议把文件从服务端下载。\n");
    printf("logfilename   本程序运行的日志文件。\n");
    printf("xmlbuffer     本程序运行的参数，如下：\n");
    printf("ip            服务端的IP地址。\n");
    printf("port          服务端的端口。\n");
    printf("ptype         文件下载成功后的处理方式：1-删除文件；2-移动到备份目录。\n");
    printf("clientpath    本地文件存放的根目录。\n");
    printf("srvpathbak    文件成功上传后，服务端文件备份的根目录，当ptype==2时有效。\n");
    printf("andchild      是否上传crvpath目录下各级子目录的文件，true-是；false-否，缺省为false。\n");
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

    getxmlbuffer(strxmlbuffer, "srvpathbak", starg.srvpathbak, 256);
    if (starg.ptype == 2 && (strlen(starg.srvpathbak) == 0))
    {
        logfile.write("srvpathbak is null\n");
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
    sformat(strsendbuffer, "<clienttype>2</clienttype>%s", argv);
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

// 接收文件
void recvfilesmain()
{
    while (true)
    {
        m_cpactive.uptatime();
        // 接收服务端报文;
        if (client.read(strrecvbuffer, starg.timetvl + 10) == false)
        {
            logfile.write("server.read() failed111111111\n");
            return;
        }
        logfile.write("strrecvbuffer=%s\n", strrecvbuffer.c_str());

        // 处理心跳报文
        if (strrecvbuffer == "<activetest>ok</activetest>")
        {
            strsendbuffer = "ok";
            logfile.write("strsendbuffer=%s\n", strsendbuffer.c_str());
            if (client.write(strsendbuffer) == false)
            {
                logfile.write("client.write() failed\n");
                return;
            }
        }

        // 处理文件上传报文
        if (strrecvbuffer.find("<filename>") != string::npos)
        {
            // 解析xml格式
            string serverfilename; // 对端的文件名
            string mtime;          // 文件的时间
            int filesize = 0;      // 文件的大小

            getxmlbuffer(strrecvbuffer, "filename", serverfilename);
            getxmlbuffer(strrecvbuffer, "mtime", mtime);
            getxmlbuffer(strrecvbuffer, "size", filesize);

            // 得到客户端文件名
            string clientfilename = serverfilename;
            replacestr(clientfilename, starg.srvpath, starg.clientpath, false);

            // 接收文件并发送报文
            logfile.write("recv %s(%d)...", serverfilename.c_str(), filesize);
            if (recvfile(clientfilename, mtime, filesize) == true)
            {
                logfile << "ok\n";
                sformat(strsendbuffer, "<filename>%s</filename><result>ok</result>", serverfilename.c_str());
            }
            else
            {
                logfile << "failed\n";
                sformat(strsendbuffer, "<filename>%s</filename><result>failed<result>", serverfilename.c_str());
            }

            // 发送回应报文到服务端
            logfile.write("strsendbuffer=%s\n", strsendbuffer.c_str());
            if (client.write(strsendbuffer) == false)
            {
                logfile.write("server.write() failed\n");
                return;
            }
        }
    }
}

// 接收文件内容
bool recvfile(const string &filename, const string &mtime, int filesize)
{
    m_cpactive.uptatime();
    int onread = 0;     // 每次打算写入文件的字节数
    char buffer[1000];  // 存放读取数据的buffer
    int totalbytes = 0; // 从已经写入文件的字节总数
    cofile ofile;

    if (ofile.open(filename, ios::out | ios::binary) == false)
        return false;

    while (true)
    {
        memset(buffer, 0, sizeof(buffer));

        if (filesize - totalbytes > 1000)
            onread = 1000;

        else
            onread = filesize - totalbytes;

        if (client.read(buffer, onread) == false)
            return false;

        ofile.write(buffer, onread);

        totalbytes += onread;

        if (totalbytes == filesize)
            break;
    }
    ofile.closeandrename();
    // 重置文件的时间。
    setmtime(filename, mtime);
    return true;
}