#include "_ftp.h"
#include "public.h"
using namespace idc;
void EXIT(int sig);

cftpclient ftp; // 创建客户端

clogfile logfile; // 程序运行日志

cpactive m_cpactive; // 进程的心跳

// 用于服务端操作的参数
struct st_arg
{
    char host[31];           // 远程服务端的ip和端口
    int mode;                // 传输模式 1-被动模式 2-主动模式 缺省采用被动模式
    char username[31];       // 远程服务端ftp的用户名
    char password[31];       // 远程服务端ftp的密码
    char remotepath[256];    // 远程服务端存放文件的目录
    char localpath[256];     // 本地文件存放的目录
    char matchname[256];     // 待下载文件的匹配规则
    char remotepathbak[256]; // 文件下载成功后，服务端文件的备份目录
    char okfilename[256];    // 已下载文件成功清单
    bool checkmtime;         // 判断是否要查服务端文件的时间，true-需要，false-不需要
    int timeout;             // 下载文件超时时间 单位1/s
    char pname[256];         // 进程名
    int ptype;               // 文件下载成功后，远程服务端文件的处理方式

} starg;

// 文件信息结构体
struct st_fileinfo
{
    string filename; // 文件名
    string mtime;    // 文件时间
    st_fileinfo() = default;
    st_fileinfo(const string &in_filename, const string &in_mtime) : filename(in_filename), mtime(in_mtime) {}
    void clear()
    {
        filename.clear();
        mtime.clear();
    }
};

bool _xmltoarg(const char *strxmlbuffer); // 把xml解析到参数starg结构体中

map<string, string> vfromok;        // 容器一->存放已下载成功文件 从okfilename参数指定的文件中加载
list<struct st_fileinfo> vfilelist; // 容器二->下载列出服务端文件名的容器，从nlist文件中加载
list<struct st_fileinfo> vtook;     // 容器三->本次不需要下载的文件的容器
list<struct st_fileinfo> vdownload; // 容器四:->本次需要下载的文件的容器

bool loadokfile();                          // 把已下载成功的文件加载到容器一；
bool loadlistfile();                        // 把ftpclient.nlist（）方法获取到的list文件加载到容器vfilelist中
bool compmap();                             // 对比vfromok和vfilelist 得到vtook和vdownload
bool writetookfile();                       // 把vtook中的文件信息覆盖okfilename
bool appendtookfile(struct st_fileinfo &i); // 把下载成功的文件记录追加到okfilename中

void _help() //帮助文档。
{
    printf("\n");
    printf("Using:/project/tools/bin/ftpgetfiles logfilename xmlbuffer\n\n");
    printf("Sample:/project/tools/bin/procctl 30 /project/tools/bin/ftpgetfiles /log/idc/ftpgetfiles_test.log "
           "\"<host>192.168.150.128:21</host><mode>1</mode>"
           "<username>wucz</username><password>oracle</password>"
           "<remotepath>/tmp/ftp/server</remotepath><localpath>/tmp/ftp/client</localpath>"
           "<matchname>*.TXT</matchname>"
           "<ptype>1</ptype><okfilename>/idcdata/ftplist/ftpgetfiles_test.xml</okfilename>"
           "<checkmtime>true</checkmtime>"
           "<timeout>30</timeout><pname>ftpgetfiles_test</pname>\"\n\n\n");

    printf("本程序是通用的功能模块,用于把远程ftp服务端的文件下载到本地目录。\n");
    printf("logfilename是本程序运行的日志文件。\n");
    printf("xmlbuffer为文件下载的参数,如下：\n");
    printf("<host>192.168.150.128:21</host> 远程服务端的IP和端口。\n");
    printf("<mode>1</mode> 传输模式,1-被动模式,2-主动模式，缺省采用被动模式。\n");
    printf("<username>wucz</username> 远程服务端ftp的用户名。\n");
    printf("<password>oraccle</password> 远程服务端ftp的密码。\n");
    printf("<remotepath>/tmp/idc/surfdata</remotepath> 远程服务端存放文件的目录。\n");
    printf("<localpath>/idcdata/surfdata</localpath> 本地文件存放的目录。\n");
    printf("<matchname>SURF_ZH*.XML,SURF_ZH*.CSV</matchname> 待下载文件匹配的规则。"
           "不匹配的文件不会被下载，本字段尽可能设置精确，不建议用*匹配全部的文件。\n");
    printf("<ptype>1</ptype> 文件下载成功后，远程服务端文件的处理方式："
           "1-什么也不做:2-删除:3-备份,如果为3,还要指定备份的目录。\n");
    printf("<remotepathbak>/tmp/idc/surfdatabak</remotepathbak> 文件下载成功后，服务端文件的备份目录，"
           "此参数只有当ptype=3时才有效。\n");
    printf("<okfilename>/idcdata/ftplist/ftpgetfiles_test.xml</okfilename> 已下载成功文件名清单，"
           "此参数只有当ptype=1时才有效。\n");
    printf("<checkmtime>true</checkmtime> 是否需要检查服务端文件的时间,true-需要,false-不需要，"
           "此参数只有当ptype=1时才有效,缺省为false。\n");
    printf("<timeout>30</timeout> 下载文件超时时间，单位：秒，视文件大小和网络带宽而定。\n");
    printf("<pname>ftpgetfiles_test</pname> 进程名，尽可能采用易懂的、与其它进程不同的名称，方便故障排查。\n\n\n");
}

int main(int argc, char *argv[])
{

    if (argc != 3)
        _help();
    closeioandsignal();
    signal(2, EXIT);
    signal(15, EXIT);

    // 1.打开日志文件
    if (logfile.open(argv[1]) == false)
    {
        cout << sformat("logfile.open(%s) failed", argv[1]) << endl;
        return -1;
    }

    // 2.解析xml格式，获取程序运行所需参数
    if (_xmltoarg(argv[2]) == false)
    {
        cout << sformat("_xmltoarg(%s)failed", argv[2]) << endl;
        logfile.write(sformat("_xmltoarg(%s) failed\n", argv[2]).c_str());
        return -1;
    }

    m_cpactive.addpinfo(starg.timeout, starg.pname); // 加入心跳

    // 3.登录服务端
    if (ftp.login(starg.host, starg.username, starg.password, starg.mode) == false)
    {
        logfile.write("ftp.login(%s %s %s) failed\n%s\n", starg.host, starg.username, starg.password, ftp.response());
        return -1;
    }

    m_cpactive.uptatime();

    logfile.write("ftp.login(%s %s %s) OK\n", starg.host, starg.username, starg.password);

    // 4.进入服务端目录
    if (ftp.chdir(starg.remotepath) == false)
    {
        logfile.write("ftp.cdir(%s) failed\n%s\n", starg.remotepath, ftp.response());
        return -1;
    }

    m_cpactive.uptatime();

    // 5.调用ftpclient.nlist()方法列出服务器目录中的文件名 保存在本地文件中
    if (ftp.nlist(".", sformat("/tmp/nlist/ftpgetfiles_%d", getpid())) == false)
    {
        logfile.write("ftp.nlist(/tmp/nlist/ftpgetfiles_%d) \n%s\n", getpid(), ftp.response());
        return -1;
    }

    m_cpactive.uptatime();

    // 6.把调用ftpclient.nlist()方法列出服务器目录中的文件名保存在本地文件中的符合匹配要求的文件压入vfilelist中
    if (loadlistfile() == false)
    {
        logfile.write("loadlistfile() failed\n%s\n", ftp.response());
        return -1;
    }

    m_cpactive.uptatime();

    if (starg.ptype == 1)
    {
        // 加载okfilename文件中的数据到vfromok中
        loadokfile();

        // 比较vfilelist和vfromok 得到vtook和vdownload
        compmap();
        // 把容器vtook中的数据写入okfilename文件 覆盖之前旧的okfilename文件
        writetookfile();
    }
    else
    {
        vdownload.swap(vfilelist);
    }

    m_cpactive.uptatime();

    logfile.write("ftp.get...\n");
    string strremotefilename, strlocalfilename; // 服务端文件的全路径，客户端文件的全路径
    for (auto i : vdownload)
    {
        sformat(strremotefilename, "%s/%s", starg.remotepath, i.filename.c_str());
        sformat(strlocalfilename, "%s/%s", starg.localpath, i.filename.c_str());
        if (ftp.get(strremotefilename, strlocalfilename, starg.checkmtime) == false) // 从服务器上下载路径文件
        {
            logfile.write("ftp.get(%s,%s) failed\n%s\n", strremotefilename.c_str(), strlocalfilename.c_str(), ftp.response());
            return -1;
        }

        m_cpactive.uptatime();

        if (starg.ptype == 1)
        {
            // 把下载成功的文件记录追加到okfilename中
            appendtookfile(i);
        }

        if (starg.ptype == 2)
        {
            if (ftp.ftpdelete(strremotefilename) == false) // 调用ftp删除程序
            {
                logfile.write("ftp.ftpdelete(%s) failed\n%s\n", strremotefilename.c_str(), ftp.response());
            }
        }

        if (starg.ptype == 3) // 调用ftp备份函数，将服务端当前路径的当前文件移动到服务端备份目录
        {
            string strremotefilenamebak = sformat("%s/%s", starg.remotepathbak, i.filename.c_str());
            if (ftp.ftprename(strremotefilename, strremotefilenamebak) == false)
            {
                logfile.write("ftp.ftprename(%s,%s)failed\n%s\n", strremotefilename.c_str(), strremotefilenamebak.c_str(), ftp.response());
            }
        }
    }
    logfile.write("ftp.get OK\n");
    return 0;
}

void EXIT(int sig)
{
    exit(0);
}
bool _xmltoarg(const char *strxmlbuffer)
{
    memset(&starg, 0, sizeof(st_arg));

    getxmlbuffer(strxmlbuffer, "host", starg.host, 30); // 远程服务端的ip和端口
    if (strlen(starg.host) == 0)
    {
        logfile.write("host is null.\n");
        return false;
    }

    getxmlbuffer(strxmlbuffer, "mode", starg.mode); // 传输模式 1-被动模式 2-主动模式 缺省采用被动模式
    if (starg.mode != 2)
    {
        starg.mode = 1;
    }

    getxmlbuffer(strxmlbuffer, "username", starg.username, 30); // 远程服务端ftp的用户名
    if (strlen(starg.username) == 0)
    {
        logfile.write("username is null.\n");
        return false;
    }

    getxmlbuffer(strxmlbuffer, "password", starg.password, 30); // 远程服务端ftp的密码
    if (strlen(starg.password) == 0)
    {
        logfile.write("password is null.\n");
        return false;
    }

    getxmlbuffer(strxmlbuffer, "remotepath", starg.remotepath, 255); // 远程服务端存放文件的目录
    if (strlen(starg.remotepath) == 0)
    {
        logfile.write("remotepath is null.\n");
        return false;
    }

    getxmlbuffer(strxmlbuffer, "localpath", starg.localpath, 255); // 本地文件存放的目录
    if (strlen(starg.localpath) == 0)
    {
        logfile.write("localpath is null.\n");
        return false;
    }

    getxmlbuffer(strxmlbuffer, "matchname", starg.matchname, 100); // 待下载文件匹配的目录
    if (strlen(starg.matchname) == 0)
    {
        logfile.write("matchname is null.\n");
        return false;
    }

    getxmlbuffer(strxmlbuffer, "ptype", starg.ptype); // 文件下载成功后，远程服务端文件的处理方式
    if (starg.ptype > 3 || starg.ptype < 1)
    {
        logfile.write("ptype is null.\n");
        return false;
    }

    if (starg.ptype == 3)
    {
        getxmlbuffer(strxmlbuffer, "remotepathbak", starg.remotepathbak, 255); // 文件下载成功后，服务端文件的备份目录
        if (strlen(starg.remotepathbak) == 0)
        {
            logfile.write("remotepathbak is null.\n");
            return false;
        }
    }

    getxmlbuffer(strxmlbuffer, "pname", starg.pname, 255); // 进程名

    getxmlbuffer(strxmlbuffer, "timeout", starg.timeout); // 超时时间
    if (starg.timeout <= 0)
    {
        logfile.write("timeout is null.\n");
        return false;
    }

    if (starg.ptype == 1)
    {
        getxmlbuffer(strxmlbuffer, "okfilename", starg.okfilename, 255); // 已下载文件成功清单
        if (strlen(starg.okfilename) == 0)
        {
            logfile.write("okfilename is null.\n");
            return false;
        }

        getxmlbuffer(strxmlbuffer, "checkmtime", starg.checkmtime); // 是否要检查服务端文件时间
        if (starg.checkmtime != true)
        {
            starg.checkmtime = false;
        }
    }
    return true;
}

bool loadlistfile()
{
    cifile m_cifile;
    if (m_cifile.open(sformat("/tmp/nlist/ftpgetfiles_%d", getpid())) == false)
    {
        logfile.write("m_cifile.open(/tmp/nlist/ftpgetfiles_%d)  failed", getpid());
        return false;
    }

    string path;
    while (m_cifile.readline(path)) // 从目录中读取一行
    {
        // cout << path << endl;
        if (matchstr(path, starg.matchname))
        {
            if (starg.ptype == 1 && starg.checkmtime == true) // 获取文件当前时间
            {
                if (ftp.mtime(path) == false)
                {
                    // cout << ftp.mtime(path) << endl;
                    logfile.write("ftp.mtime(%s) failed\n%s\n", path.c_str(), ftp.response());
                    return false;
                }
            }
            // cout << ftp.m_mtime << endl;
            vfilelist.emplace_back(path, ftp.m_mtime);
        }
    }

    m_cifile.closeandremove();
    return true;
}

bool loadokfile()
{
    if (starg.ptype != 1)
        return true;
    vfromok.clear();             // 清空容器一
    cifile m_cifile;             // 打开okfilename
    struct st_fileinfo fileinfo; // 文件信息结构体
    // 如果这个程序第一次运行，okfilename文件是不存在的，所以这里应该返回true
    if (m_cifile.open(starg.okfilename) == false)
        return true;
    string strbuffer; // 接收一行xml格式的字符串 内应该包含有文件名和文件时间
    while (m_cifile.readline(strbuffer))
    {
        getxmlbuffer(strbuffer, "mtime", fileinfo.mtime);
        getxmlbuffer(strbuffer, "filename", fileinfo.filename);
        vfromok[fileinfo.filename] = fileinfo.mtime;
    }
    return true;
}

// 对比vfromok和vfilelist 得到vtook和vdownload
bool compmap()
{
    vtook.clear();
    vdownload.clear();

    for (auto i : vfilelist)
    {
        auto ii = vfromok.find(i.filename);
        if (ii != vfromok.end()) // 找到了
        {
            if (starg.checkmtime == true) // 是否判断文件时间
            {
                if (ii->second == i.mtime)
                    vtook.emplace_back(i);
                else
                    vdownload.emplace_back(i);
            }
            else
            {
                vtook.emplace_back(i);
            }
        }
        else // 没找到
        {
            vdownload.emplace_back(i);
        }
    }
    return true;
}

// 把vtook中的文件信息覆盖okfilename
bool writetookfile()
{
    cofile m_cofile;
    if (m_cofile.open(starg.okfilename) == false)
    {
        logfile.write("m_cofile.open(%s)failed\n", starg.okfilename);
        return false;
    }

    for (auto i : vtook)
    {
        m_cofile.writeline("<filename>%s</filename><mtime>%s</mtime>\n", i.filename.c_str(), i.mtime.c_str());
    }

    m_cofile.closeandrename();
    return true;
}

// 把下载成功的文件记录追加到okfilename中
bool appendtookfile(struct st_fileinfo &i)
{
    cofile m_cofile;
    if (m_cofile.open(starg.okfilename, false, ios::app) == false)
    {
        logfile.write("m_cofile.open(%s,false,ios::app) failed\n", starg.okfilename);
        return false;
    }
    m_cofile.writeline("<filename>%s</filename><mtime>%s</mtime>\n", i.filename.c_str(), i.mtime.c_str());
    return true;
}