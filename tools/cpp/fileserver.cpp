#include "public.h"
using namespace idc;

// 程序运行的服务端程序
ctcpserver server;
// 程序运行的日志
clogfile logfile;
// 进程的心跳
cpactive m_cpactive;

void FathEXIT(int sig);                                                   // 父进程退出程序
void ChilEXIT(int sig);                                                   // 子进程退出程序
void recvfilesmain();                                                     // 上传文件主函数
void sendfilesmain();                                                     // 下载文件的主函数。
bool clientlogin();                                                       // 客户端向服务端发送初始报文
bool recvfile(const string &filename, const string &mtime, int filesize); // 接收文件内容
bool _tcpputfiles(bool &flag);                                            // 文件上传的主函数，执行一次文件上传的任务
bool ackmessage(const string &strrecvbuffer);                             // 服务端上传文件的回应程序
bool sendfile(const string &filename, const int filesize);                // 把文件的内容发送给对端
bool activetest();                                                        // 心跳。

string strrecvbuffer; // 发送报文的buffer
string strsendbuffer; // 接收报文的buffer

// 程序运行参数的结构体
struct st_arg
{
    int clienttype;       // 客户端类型 1-上传文件 2-下载文件
    char clientpath[256]; // 本地文件存放的根目录
    int ptype;            // 文件上传成功后本地文件的处理方式 1-删除文件 2-移动文件到备份目录
    char srvpathbak[256]; // 文件上传后服务端文件备份的根目录 当ptype=2时有效
    bool andchild;        // 是否上传srvpath目录下各级子目录的文件 true-是 false-否
    char matchname[256];  // 待上传文件名的匹配规则
    char srvpath[256];    // 服务端文件存放的根目录
    int timetvl;          // 扫描/上传本地目录文件的时间间隔 单位1/s
    int timeout;          // 进程心跳超时时间
    char panme[51];       // 进程名
} starg;

int main(int argc, char *argv[])
{
    if (argc != 3)
    {
        printf("Using:fileserver port logfile\n");
        return -1;
    }

    // 关闭所有影响信号
    signal(SIGCHLD, SIG_IGN);
    signal(2, FathEXIT);
    signal(15, FathEXIT);

    // 打开日志文件
    if (logfile.open(argv[2]) == false)
    {
        cout << sformat("logfile.open(%s)\n", argv[2]);
        return -1;
    }

    // 初始化服务器
    if (server.initserver(atoi(argv[1])) == false)
    {
        logfile.write("server.initserver(%d) failed\n", atoi(argv[1]));
        return -1;
    }

    bool flag = true;
    while (true)
    {

        // 等待客户端连接
        if (server.accept() == false)
        {
            logfile.write("server.accept() failed\n");
            FathEXIT(-1);
        }

        logfile.write("客户端(%s)已连接\n", server.getip());

        // 开辟子进程处理客户端需求
        if (fork() > 0)
        {
            // 关闭客户端socket
            server.closeclient();
            continue;
        }

        // 重新设置退出信号
        signal(2, ChilEXIT);
        signal(15, ChilEXIT);

        // 关闭监听socket
        server.closelisten();

        // 验证客户端登录
        if (clientlogin() == false)
        {
            logfile.write("clientlogin() failed\n");
            ChilEXIT(0);
        }

        // 添加进程心跳
        m_cpactive.addpinfo(starg.timeout, starg.panme);

        // 子进程与客户端进行通讯 处理业务

        // 接收文件主函数
        if (starg.clienttype == 1)
            recvfilesmain();
        // 上传文件主函数
        if (starg.clienttype == 2)
            sendfilesmain();
        ChilEXIT(0);
    }
}

// 父进程退出程序
void FathEXIT(int sig)
{
    signal(2, SIG_IGN), signal(15, SIG_IGN);
    server.closelisten(); // 关闭监听的socket
    logfile.write("父进程退出");
    cout << "父进程退出" << endl;
    kill(0, 15);
    exit(0);
}

// 子进程退出程序
void ChilEXIT(int sig)
{
    signal(2, SIG_IGN), signal(15, SIG_IGN);
    server.closeclient();
    logfile.write("子进程退出");
    cout << "子进程退出" << endl;
    exit(0);
}
// 接收文件主函数
// 客户端应该只发生2种报文 1-心跳报文 2-文件报文
// 服务端也应该只回复2种报文 1-心跳报文 2-文件接收成功报文
void recvfilesmain()
{
    while (true)
    {
        // 更新心跳
        m_cpactive.uptatime();

        // 接收客户端报文
        if (server.read(strrecvbuffer, starg.timetvl + 10) == false)
        {
            logfile.write("server.read() failed\n");
            return;
        }
        logfile.write("strrecvbuffer=%s\n", strrecvbuffer.c_str());

        // 处理心跳报文
        if (strrecvbuffer == "<activetest>ok</activetest>")
        {
            strsendbuffer = "ok";
            logfile.write("strsendbuffer=%s\n", strsendbuffer.c_str());
            if (server.write(strsendbuffer) == false)
            {
                logfile.write("server.write() failed\n");
                return;
            }
        }

        // 处理文件上传报文-xml格式
        if (strrecvbuffer.find("<filename>") != string::npos)
        {
            // 解析xml格式
            string clientfilename; // 对端的文件名
            string mtime;          // 文件的时间
            int filesize = 0;      // 文件的大小

            getxmlbuffer(strrecvbuffer, "filename", clientfilename);
            getxmlbuffer(strrecvbuffer, "mtime", mtime);
            getxmlbuffer(strrecvbuffer, "size", filesize);

            // 得到服务端文件名
            string serverfilename = clientfilename;
            replacestr(serverfilename, starg.clientpath, starg.srvpath, false);

            // 接收文件并发送报文
            logfile.write("recv %s(%d)...", serverfilename.c_str(), filesize);
            if (recvfile(serverfilename, mtime, filesize) == true)
            {
                logfile << "ok\n";
                sformat(strsendbuffer, "<filename>%s</filename><result>ok</result>", clientfilename.c_str());
            }
            else
            {
                logfile << "failed\n";
                sformat(strsendbuffer, "<filename>%s</filename><result>failed<result>", clientfilename.c_str());
            }

            // 发送回应报文到客户端
            logfile.write("strsendbuffer=%s\n", strsendbuffer.c_str());
            if (server.write(strsendbuffer) == false)
            {
                logfile.write("server.write() failed\n");
                return;
            }
        }
    }
}

bool clientlogin()
{
    // 接收客户端初始化报文
    if (server.read(strrecvbuffer, 20) == false)
    {
        logfile.write("server.read() failed\n");
        return false;
    }
    // logfile.write("strrecvbuffer=%s\n", strrecvbuffer.c_str());
    memset(&starg, 0, sizeof(struct st_arg));
    // 必须要有的参数
    getxmlbuffer(strrecvbuffer, "clienttype", starg.clienttype); // 客户端连接类型
    getxmlbuffer(strrecvbuffer, "timetvl", starg.timetvl);       // 执行任务的周期
    getxmlbuffer(strrecvbuffer, "timeout", starg.timeout);       // 超时时间
    getxmlbuffer(strrecvbuffer, "pname", starg.panme, 50);       // 进程名

    // 进程1所需的
    getxmlbuffer(strrecvbuffer, "clientpath", starg.clientpath); // 客户端文件路径
    // getxmlbuffer(strrecvbuffer, "srvpath", starg.srvpath);       // 服务端文件路径

    // 进程2所需的
    getxmlbuffer(strrecvbuffer, "ptype", starg.ptype);              // 服务端文件的处理方式
    getxmlbuffer(strrecvbuffer, "srvpath", starg.srvpath);          // 服务端文件路径
    getxmlbuffer(strrecvbuffer, "srvpathbak", starg.srvpathbak);    // 服务端文件备份路径
    getxmlbuffer(strrecvbuffer, "matchname", starg.matchname, 256); // 服务端文件的匹配规则

    // 妨碍可疑连接
    if (starg.clienttype != 1 && starg.clienttype != 2)
    {
        strsendbuffer = "failed";
    }
    else
    {
        strsendbuffer = "ok";
    }

    // 发送连接结果报文
    if (server.write(strsendbuffer) == false)
    {
        logfile.write("server.write() failed\n");
        return false;
    }

    logfile.write("%s login %s\n%s\n", server.getip(), strsendbuffer.c_str(), strrecvbuffer.c_str());

    return true;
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

        if (server.read(buffer, onread) == false)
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

// 文件上传的主函数，执行一次文件上传的任务
bool _tcpputfiles(bool &flag)
{
    m_cpactive.uptatime();
    flag = false;
    cdir dir;
    if (dir.opendir(starg.srvpath, starg.matchname, 10000, starg.andchild) == false)
    {
        logfile.write("dir.opendir() failed\n");
        return false;
    }

    int cnt1 = 0; // 发送报文计数器
    int cnt2 = 0; // 接收报文计数器
    while (dir.readdir())
    {
        m_cpactive.uptatime();
        flag = true;
        // 把文件绝对路径 修改时间 文件大小组成报文 发送给对端
        sformat(strsendbuffer, "<filename>%s</filename><mtime>%s</mtime><size>%d</size>", dir.m_ffilename.c_str(), dir.m_mtime.c_str(), dir.m_filesize);
        if (server.write(strsendbuffer) == false)
        {
            logfile.write("server.write(%s)\n", strsendbuffer.c_str());
            return false;
        }
        cnt1++;
        logfile.write("send %s(%d)...", dir.m_ffilename.c_str(), dir.m_filesize);
        // 将文件传输到对端
        if (sendfile(dir.m_ffilename, dir.m_filesize) == false)
        {
            logfile << "failed\n";
            server.closeclient();
            return false;
        }
        else
        {
            logfile << "ok\n";
        }

        m_cpactive.uptatime();

        // 接收客户端报文
        while (server.read(strrecvbuffer, -1))
        {
            logfile.write("strrecvbuffer=%s\n", strrecvbuffer.c_str());
            cnt2++;
            // 处理客户端报文（将文件删除或者移动到备份目录）
            ackmessage(strrecvbuffer);
        }
    }
    while (cnt2 < cnt1)
    {
        if (server.read(strrecvbuffer, 10) == false)
        {
            logfile.write("client.read() failed");
            break;
        }
        // 处理客户端报文（将文件删除或者移动到备份目录）
        ackmessage(strrecvbuffer);
        logfile.write("strrecvbuffer=%s\n", strrecvbuffer.c_str());
        cnt2++;
    }
    return true;
}

bool ackmessage(const string &strrecvbuffer)
{
    m_cpactive.uptatime();
    string filename;
    string result;
    getxmlbuffer(strrecvbuffer, "filename", filename);
    getxmlbuffer(strrecvbuffer, "result", result);

    // 下次会重新上传
    if (result != "ok")
    {
        logfile.write("\n%s\n", strrecvbuffer.c_str());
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
        replacestr(filenamebak, starg.srvpath, starg.srvpathbak, false);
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
    m_cpactive.uptatime();
    // logfile.write("%s     %d\n", filename.c_str(), filesize);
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
        if (server.write(buffer, onread) == false)
            return false;

        totalbytes += onread;
        if (totalbytes == filesize)
            break;
    }
    return true;
}

// 心跳。
bool activetest()
{
    strsendbuffer = "<activetest>ok</activetest>";
    // xxxxxxxxxxxxx logfile.write("发送：%s\n",strsendbuffer.c_str());
    if (server.write(strsendbuffer) == false)
        return false; // 向服务端发送请求报文。

    if (server.read(strrecvbuffer, 20) == false)
        return false; // 接收服务端的回应报文。
    // xxxxxxxxxxxxx logfile.write("接收：%s\n",strrecvbuffer.c_str());

    return true;
}

void sendfilesmain()
{
    bool bcontinue = true; // 如果调用_tcpputfiles()发送了文件，bcontinue为true，否则为false。

    while (true)
    {
        // 调用文件下载的主函数，执行一次文件下载的任务。
        if (_tcpputfiles(bcontinue) == false)
        {
            logfile.write("_tcpputfiles() failed.\n");
            return;
        }

        if (bcontinue == false)
        {
            sleep(starg.timetvl);

            if (activetest() == false)
                break;
        }

        m_cpactive.uptatime();
    }
}