#include "public.h"
#include "_ftp.h"
using namespace idc;
void _help();
void EXIT(int sig);
bool _xmltoarg(const char *strxmlbuffer);   // 把xml解析到参数starg结构体中
bool loadlistfile();                        // 通过cdir将本次要下载文件的文件名列出
bool loadokfile();                          // 把已下载成功的文件加载到容器一；
bool writetookfile();                       // 把vtook中的文件信息覆盖okfilename
bool compmap();                             // 对比vfromok和vfilelist 得到vtook和vdownload
bool appendtookfile(struct st_fileinfo &i); // 把下载成功的文件记录追加到okfilename中
// 程序运行参数的结构体
struct st_arg
{
    char host[31];          // 远程服务端的ip和端口
    int mode;               // 传输模式 1-被动模式 2-主动模式 缺省采用被动模式
    char username[31];      // 用户名
    char password[31];      // 密码
    char remotepath[256];   // 远程服务端存放文件的目录
    char localpath[256];    // 本地文件存放的目录
    char matchname[101];    // 待上传文件匹配的规则
    int ptype;              // 上传文件后客户端文件的处理方式 1-什么也不做 2-删除 3-备份
    char localpathbak[256]; // 上传后客户端文件的备份目录
    char okfilename[256];   // 已上传成功文件民清单
    int timeout;            // 进程超时时间
    char pname[51];         // 进程名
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

// 程序运行的日志
clogfile logfile;

// 进程的心跳
cpactive m_cpactive;

// 远程服务端
cftpclient ftp;

map<string, string> vfromok;        // 容器一->存放已下载成功文件 从okfilename参数指定的文件中加载
list<struct st_fileinfo> vfilelist; // 容器二->下载列出文件名的容器，从cdir文件中加载
list<struct st_fileinfo> vtook;     // 容器三->本次不需要下载的文件的容器
list<struct st_fileinfo> vdownload; // 容器四:->本次需要下载的文件的容器

int main(int agrc, char *agrv[])
{
    if (agrc != 3)
        _help();

    signal(2, EXIT);
    signal(15, EXIT);
    closeioandsignal();

    // 打开程序日志
    if (logfile.open(agrv[1]) == false)
    {
        cout << sformat("logfile.open(%s) failed\n", agrv[1]);
        return -1;
    }

    // 解析xml格式
    if (_xmltoarg(agrv[2]) == false)
    {
        logfile.write("_xmltoarg(%s) failed\n", agrv[2]);
        return -1;
    }

    // 添加心跳
    m_cpactive.addpinfo(starg.timeout, starg.pname);

    // 登录远程服务器
    if (ftp.login(starg.host, starg.username, starg.password, starg.mode) == false)
    {
        logfile.write("ftp.login(%s %s %s) failed\n%s\n", starg.host, starg.username, starg.password, ftp.response());
        return -1;
    }

    m_cpactive.uptatime();

    // 获取本地文件清单
    if (loadlistfile() == false)
    {
        logfile.write("loadlistfile(%s) failed\n", starg.localpath);
        return -1;
    }

    m_cpactive.uptatime();

    if (starg.ptype == 1)
    {
        // 获取okfilename中的信息 添加进容器一
        loadokfile();

        // 对比容器一与容器二 得到容器三与容器四
        compmap();

        // 将容器三中的信息覆盖okfilename
        writetookfile();
    }
    else
    {
        vdownload.swap(vfilelist);
    }

    m_cpactive.uptatime();

    logfile.write("ftp.put...\n");
    string strremotefilename, strlocalfilename; // 服务端文件的全路径，客户端文件的全路径
    for (auto i : vdownload)
    {
        sformat(strremotefilename, "%s/%s", starg.remotepath, i.filename.c_str());
        sformat(strlocalfilename, "%s/%s", starg.localpath, i.filename.c_str());
        if (ftp.put(strlocalfilename, strremotefilename, true) == false) // 从将文件上传服务器
        {
            logfile.write("ftp.put(%s,%s) failed\n%s\n", strlocalfilename.c_str(), strremotefilename.c_str(), ftp.response());
            return -1;
        }

        m_cpactive.uptatime();

        // 把下载成功的文件记录追加到okfilename中
        if (starg.ptype == 1)
        {

            appendtookfile(i);
        }

        // 调用删除程序
        if (starg.ptype == 2)
        {
            if (remove(strlocalfilename.c_str()) != 0)
            {
                logfile.write("remove(%s) failed\n%s\n", strlocalfilename.c_str(), errno);
            }
        }

        // 转存到备份目录。
        if (starg.ptype == 3)
        {
            string strlocalfilenamebak = sformat("%s/%s", starg.localpathbak, i.filename.c_str());
            if (renamefile(strlocalfilename, strlocalfilenamebak) == false)
            {
                logfile.write("renamefile(%s,%s) failed.\n", strlocalfilename.c_str(), strlocalfilenamebak.c_str());
                return -1;
            }
        }
    }
    logfile.write("ftp.put OK\n");
}

void _help()
{
    printf("\n");
    printf("Using:/project/tools/bin/ftpputfiles logfilename xmlbuffer\n\n");

    printf("Sample:/project/tools/bin/procctl 30 /project/tools/bin/ftpputfiles /log/idc/ftpputfiles_surfdata.log "
           "\"<host>127.0.0.1:21</host><mode>1</mode><username>wucz</username><password>oracle</password>"
           "<localpath>/tmp/idc/surfdata</localpath><remotepath>/idcdata/surfdata</remotepath>"
           "<matchname>SURF_ZH*.JSON</matchname>"
           "<ptype>1</ptype><localpathbak>/tmp/idc/surfdatabak</localpathbak>"
           "<okfilename>/idcdata/ftplist/ftpputfiles_surfdata.xml</okfilename>"
           "<timeout>80</timeout><pname>ftpputfiles_surfdata</pname>\"\n\n\n");

    printf("本程序是通用的功能模块，用于把本地目录中的文件上传到远程的ftp服务器。\n");
    printf("logfilename是本程序运行的日志文件。\n");
    printf("xmlbuffer为文件上传的参数，如下：\n");
    printf("<host>127.0.0.1:21</host> 远程服务端的IP和端口。\n");
    printf("<mode>1</mode> 传输模式，1-被动模式，2-主动模式，缺省采用被动模式。\n");
    printf("<username>wucz</username> 远程服务端ftp的用户名。\n");
    printf("<password>wuczpwd</password> 远程服务端ftp的密码。\n");
    printf("<remotepath>/tmp/ftpputest</remotepath> 远程服务端存放文件的目录。\n");
    printf("<localpath>/tmp/idc/surfdata</localpath> 本地文件存放的目录。\n");
    printf("<matchname>SURF_ZH*.JSON</matchname> 待上传文件匹配的规则。"
           "不匹配的文件不会被上传，本字段尽可能设置精确，不建议用*匹配全部的文件。\n");
    printf("<ptype>1</ptype> 文件上传成功后，本地文件的处理方式：1-什么也不做；2-删除；3-备份，如果为3，还要指定备份的目录。\n");
    printf("<localpathbak>/tmp/idc/surfdatabak</localpathbak> 文件上传成功后，本地文件的备份目录，此参数只有当ptype=3时才有效。\n");
    printf("<okfilename>/idcdata/ftplist/ftpputfiles_surfdata.xml</okfilename> 已上传成功文件名清单，此参数只有当ptype=1时才有效。\n");
    printf("<timeout>80</timeout> 上传文件超时时间，单位：秒，视文件大小和网络带宽而定。\n");
    printf("<pname>ftpputfiles_surfdata</pname> 进程名，尽可能采用易懂的、与其它进程不同的名称，方便故障排查。\n\n\n");
}

void EXIT(int sig)
{
    exit(0);
}

// 解析xml格式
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

    getxmlbuffer(strxmlbuffer, "ptype", starg.ptype); // 文件下载成功后，客户端文件的处理方式
    if (starg.ptype > 3 || starg.ptype < 1)
    {
        logfile.write("ptype is null.\n");
        return false;
    }

    if (starg.ptype == 3)
    {
        getxmlbuffer(strxmlbuffer, "localpathbak", starg.localpathbak, 255); // 文件下载成功后，客户端文件的备份目录
        if (strlen(starg.localpathbak) == 0)
        {
            logfile.write("localpathbak is null.\n");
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
    }
    return true;
}

// 通过cdir将本次要下载文件的文件名列出
bool loadlistfile()
{
    cdir dir;
    // 打开本地文件存放目录，将满足匹配要求的文件拿出
    if (dir.opendir(starg.localpath, starg.matchname, 10000, true) == false)
    {
        logfile.write("dir.opendir(%s) failed\n", starg.localpath);
        return false;
    }
    while (dir.readdir())
    {
        // 将文件信息压入容器二
        vfilelist.emplace_back(dir.m_filename, dir.m_mtime);
    }
    return true;
}

// 把已下载成功的文件加载到容器一；
bool loadokfile()
{
    struct st_fileinfo fileinfo;
    cifile m_cifile;
    // 第一次运行程序 该目录可能不存在
    if (m_cifile.open(starg.okfilename) == false)
        return true;
    vfromok.clear();
    string strbuffer;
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
        if (ii != vfromok.end())
        {
            if (ii->second != i.mtime)
            {
                vdownload.emplace_back(i.filename, i.mtime);
            }
            else
            {
                vtook.emplace_back(i.filename, i.mtime);
            }
        }
        else
        {
            vdownload.emplace_back(i.filename, i.mtime);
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