#ifndef PUBLIC_H
#define PUBLIC_H
#include "cmpublic.h"
using namespace std;
namespace idc
{
    char *deletelstr(char *str, char c = ' ');     // 删除char*类型的字符串左边的特定字符c
    string &deletelstr(string &str, char c = ' '); // 删除string类型的字符串左边的特定字符c

    char *deleterstr(char *str, char c = ' ');     // 删除char*类型的字符串右边的特定字符c
    string &deleterstr(string &str, char c = ' '); // 删除string类型的字符串右边的特定字符c

    char *deletelrstr(char *str, char c = ' ');     // 删除char*类型的字符串左右边的特定字符c
    string &deletelrstr(string &str, char c = ' '); // 删除string类型的字符串左右边的特定字符c

    char *toupper(char *str);     // 小写字母变大写字母，无视非字母字符
    string &toupper(string &str); // 小写字母变大写字母，无视非字母字符

    char *tolower(char *str);     // 大写字母变小写字母，无视非字母字符
    string &tolower(string &str); // 大写字母变小写字母，无视非字母字符

    // 把char*类型的字符串内的字符串str1换成str2
    // 如果str2包含str1，而且是循环替换，则不可以
    char *replacestr(char *str, const string str1, const string str2, bool flag = false);
    // 把string类型的字符串内的字符串str1换成str2
    // 如果str2包含str1，而且是循环替换，则不可以
    string &replacestr(string &str, const string str1, const string str2, bool flag = false);

    // 将str中的数字，符号，小数点提取出来放到目标字符串dest上
    // bsigned表示是否提取符号+和-，bdot表示是否提取小数点（.）
    char *picknumber(const string &str, char *dest, const bool bsigned = false, const bool bdot = false);
    string &picknumber(const string &str, string &dest, const bool bsigned = false, const bool bdot = false);
    string picknumber(const string &str, const bool bsigned = false, const bool bdot = false);

    // 正则表达式，判断一个字符串是否匹配另一个字符串。
    // str：需要判断的字符串，是精确表示的，如文件名"_public.cpp"。
    // rules：匹配规则的表达式，用星号"*"代表任意字符，多个表达式之间用半角的逗号分隔，如"*.h,*.cpp"。
    // 注意：1）str参数不需要支持"*"，rules参数支持"*"；2）函数在判断str是否匹配rules的时候，会忽略字母的大小写。
    bool matchstr(const string &str, const string &rules);

    class ccmdstr
    {
    private:
        vector<string> m_cmdstr; // 存放拆分后的字段内容
        ccmdstr(const ccmdstr &) = delete;
        ccmdstr &operator=(const ccmdstr &) = delete;

    public:
        ccmdstr() {}
        ccmdstr(const string &buffer, const string &sepstr, const bool bdelspace = false);
        ~ccmdstr() {}
        const string &operator[](int i) const;
        // 把字符串buffer根据sepstr分段存储到m_cmdstr，由flag决定要不要把每一段前后的空格删去
        void splittocmd(const string &buffer, const string &sepstr, bool flag = false);

        int size() { return m_cmdstr.size(); }
        int cmdcount() { return m_cmdstr.size(); }

        void printf()
        {
            for (auto i : m_cmdstr)
            {
                cout << i << endl;
            }
        }

        // 将m_cmdstr对于索引值为i的位置的字符串赋值给value，ilen缺省值为0，代表全赋值，其他值代表将字符串0-ilen部分赋值给value，ilen超出字符串长度代表全赋值
        bool getvalue(const int i, string &value, const int ilen = 0) const;

        // 将m_cmdstr对于索引值为i的位置的字符串赋值给value，ilen缺省值为0，代表全赋值，其他值代表将字符串0-ilen部分赋值给value，ilen超出字符串长度代表全赋值
        bool getvalue(const int i, char *value, const int ilen = 0) const;

        // 将m_cmdstr[i]中的字符串把数字部分以及+和-号部分提取出来赋值给value
        bool getvalue(const int i, int &value) const;

        // 将m_cmdstr[i]中的字符串把数字部分提取出来赋值给value
        bool getvalue(const int i, unsigned int &value) const;

        // 将m_cmdstr[i]中的字符串把数字部分以及+和-号部分提取出来赋值给value
        bool getvalue(const int i, long &value) const;

        // 将m_cmdstr[i]中的字符串把数字部分提取出来赋值给value
        bool getvalue(const int i, unsigned long &value) const;

        // 将m_cmdstr[i]中的字符串把数字部分以及+和-号部分和小数点提取出来赋值给value
        bool getvalue(const int i, double &value) const;

        // 将m_cmdstr[i]中的字符串把数字部分以及+和-号部分和小数点提取出来赋值给value
        bool getvalue(const int i, float &value) const;

        // 将m_cmdstr[i]中的字符串赋值给value
        bool getvalue(const int i, bool &value) const;
    };

    // 将在xmlbuffer中由<fieldname>和</fieldname>包裹的字符串赋值给value
    bool getxmlbuffer(const string &xmlbuffer, const string &fieldname, string &value, const int ilen = 0);

    // 将在xmlbuffer中由<fieldname>和</fieldname>包裹的字符串赋值给value
    bool getxmlbuffer(const string &xmlbuffer, const string &fieldname, char *value, const int ilen = 0);

    // 将在xmlbuffer中由<fieldname>和</fieldname>包裹的字符串根据false或者true赋值给value
    bool getxmlbuffer(const string &xmlbuffer, const string &fieldname, bool &value);

    // 将在xmluffer中由<fieldname>和</fieldname>包裹的字符串中的数字以及+/-提取后赋值给value
    bool getxmlbuffer(const string &xmlbuffer, const string &fieldname, int &value);

    // 将在xmlbuffer中由<fieldname>和</fieldname>包裹的字符串中的数字提取后赋值给value
    bool getxmlbuffer(const string &xmlbuffer, const string &fieldname, unsigned int &value);

    // 将在xmlbuffer中由<fieldname>和</fieldname>包裹的字符串中的数字以及+/-提取后赋值给value
    bool getxmlbuffer(const string &xmlbuffer, const string &fieldname, long &value);

    // 将在xmlbuffer中由<fieldname>和</fieldname>包裹的字符串中的数字提取后赋值给value
    bool getxmlbuffer(const string &xmlbuffer, const string &fieldname, unsigned long &value);

    // 将在xmlbuffer中由<fieldname>和</fieldname>包裹的字符串中的数字以及+/-和小数点提取后赋值给value
    bool getxmlbuffer(const string &xmlbuffer, const string &fieldname, double &value);

    // 将在xmlbuffer中由<fieldname>和</fieldname>包裹的字符串中的数字以及+/-和小数点提取后赋值给value
    bool getxmlbuffer(const string &xmlbuffer, const string &fieldname, float &value);

    // 格式化输出
    template <typename... Args>                              // 可变参数列表
    bool sformat(string &str, const char *fmt, Args... args) // str是字符串最终存储位置，fmt是输入，args... 是等待输入内容
    {
        if (fmt == nullptr)
        {
            str.clear();
            return true;
        }
        int len = snprintf(nullptr, 0, fmt, args...); // 第一个参数设为nullptr，第二个参数设为0，代表只关心输入后的字符串长度
        if (len < 0)                                  // 小于0，代表输入失败
            return false;
        if (len == 0) // 等于0 代表输入后字符串长度为0
        {
            str.clear();
            return true;
        }
        str.resize(len);                          // 为str分配内存
        snprintf(&str[0], len + 1, fmt, args...); // 填充str linux的第二个参数是len+1，windows第二个参数是len
        return true;
    }

    // 格式化输出
    template <typename... Args>                   // 可变参数列表
    string sformat(const char *fmt, Args... args) // fmt是输入，args... 是等待输入内容
    {
        string s;
        if (fmt == nullptr)
            return s;
        int len = snprintf(nullptr, 0, fmt, args...);
        if (len == 0) // 等于0 代表输入后字符串长度为0
            return s;
        if (len < 0) // 小于0，代表输入失败
            return s;
        s.resize(len);                          // 为s分配内存
        snprintf(&s[0], len + 1, fmt, args...); // 填充s linux的第二个参数是len+1，windows第二个参数是len
        return s;
    }

    // 将time_t转变成对应fmt格式的字符串，然后存储到string类型的strtime里
    string &timetostr(const time_t time, string &strtime, const string &fmt = "");

    // 将time_t转变成对应fmt格式的字符串，然后存储到char*类型的strtime里
    char *timetostr(const time_t time, char *strtime, const string &fmt = "");

    // 将time_t转变成对应fmt格式的字符串
    string timetostr1(const time_t time, const string &fmt);

    // 将time_t进行加减后转变成对应fmt格式的字符串，然后存储到string类型的strtime
    string &ltime(string &strtime, const string &fmt = "", const int timetvl = 0);

    //// 将time_t进行加减后转变成对应fmt格式的字符串，然后存储到char*类型的strtime
    char *ltime(char *strtime, const string &fmt = "", int timetvl = 0);

    // 将time_t进行加减后转变成对应fmt格式的字符串
    string ltime1(const string &fmt = "", const int timetvl = 0);

    // 将字符串时间转为time_t,字符串格式必须包含yyyy mm dd hh mi ss
    time_t strtotime(const string &str);

    // 将时间串st_time时间加timetvl后存储到ed_timr，保持fmt格式
    bool addtime(const string &st_time, char *ed_time, const int timetvl, const string &fmt = "");

    // 将时间串st_time时间加timetvl后存储到ed_time，保持fmt格式
    bool addtime(const string &st_time, string &ed_time, int timetvl, const string &fmt = "");

    // 获取当前文件的最后一次修改时间并且以fmt格式保存在mtime
    bool filemtime(const string &file, char *mtime, const string &fmt = "yyyymmddhh24miss");

    // 获取当前文件的最后一次修改时间并且以fmt格式保存在mtime
    bool filemtime(const string &file, string &mtime, const string &fmt = "yyyymmddhh24miss");

    // 修改目录或者文件的时间
    bool setmtime(const string &file, const string &mtime);

    // 计时器
    class ctimer
    {
    private:
        struct timeval st;
        struct timeval ed;

    public:
        ctimer();         // 默认调用start开始计时
        void start();     // 开始计时。
        double elapsed(); // 结束计时，返回消耗值
    };

    // 创建文件所在目录/目录，缺省值为true，代表创建的是文件
    bool newdir(const string &str, bool flag = true);

    // 重命名文件名，在重命名文件名之前会先查看原文件是否存在，如果存在就创建目标文件所在目录
    bool renamefile(const string &st_str, const string &ed_str);

    // 复制文件，复制前先检查原文件是否存在，创建目标文件目录，然后进行复制
    bool copyfile(const string &st_str, const string &ed_str);

    // 查看文件大小
    int filesize(const string &file);

    // 读取文件的类
    class cifile
    {
    private:
        ifstream fin; // 读取文件的对象
        string file;  // 文件名
    public:
        cifile() {}

        // 判断是否打开文件
        bool isopen() const { return fin.is_open(); }

        // 打开文件，缺省值默认是ios::in
        bool open(const string &filename, const ios::openmode mode = ios::in);

        // 以行文的方式读取文件
        bool readline(string &buffer, const string &end = "");

        // 以二进制的方式读取文件，每次读取的内容大小不应该超过bufsize的大小，把读取到的数据存储到buffer内,返回读取到的字节
        int read(void *buffer, const int bufzie);

        // 关闭并且删除文件
        bool closeandremove();

        // 关闭文件
        void close();
        ~cifile() { close(); }
    };

    class cofile
    {
    private:
        ofstream fout; // 写的对象
        string file1;  // 文件名
        string file2;  // 临时文件名
    public:
        cofile() {};

        // 打开文件 btmp缺省值为true，启动临时文件 mode缺省值为ios::in，代表打开方式，flag、缺省值默认是true 表示开启缓存区
        bool open(const string &file, const bool btmp = true, const ios::openmode mode = ios::out, const bool flag = true);

        // 把数据以文本的方式格式化输出到文件
        template <typename... Args>
        bool writeline(const char *fmt, Args... args)
        {
            if (fout.is_open() == false)
                return false;
            fout << sformat(fmt, args...);
            return fout.good();
        }

        // 重载<<运算符，把数据以文本的方式输出到文件
        // 换行符只可以用\n，不可以用endl
        template <typename T>
        cofile &operator<<(const T &value)
        {
            fout << value;
            return *this;
        }

        // 以二进制形式写入文件
        bool write(void *buffer, int bufsize);

        // 关闭文件并且把临时文件更改为正式文件
        bool closeandrename();

        // 关闭文件并且删除临时文件
        void close();

        // 判断文件是否打开
        bool is_open();
        ~cofile() { close(); };
    };

    // 获取某目录及其子目录中的文件列表的类。
    class cdir
    {
    private:
        vector<string> m_filelist; // 存储文件信息
        int m_pos;                 // 索引
        string m_fmt;              // 文件的时间格式 缺省值为yyyymmddhh24miss
        cdir(const cdir &) = delete;
        cdir &operator=(const cdir &) = delete;

    public:
        // 用于查看当前m_pos索引的文件的信息
        string m_dirname;   // 目录名
        string m_filename;  // 文件名
        string m_ffilename; // 文件的绝对路径
        int m_filesize;     // 文件大小
        string m_mtime;     // 文件最后一次修改的时间，格式为m_fmt
        string m_ctime;     // 文件生成的时间
        string m_atime;     // 文件最后一次访问的时间

        cdir() : m_pos(0), m_fmt("yyyymmddhh24miss") {};
        ~cdir();
        // 设置文件的时间格式
        void setfmt(const string &str);

        // 打开目录，获取目录中文件的列表，存入m_filename中
        // dirname 目录名
        // ruler 文件名匹配规则
        // maxfile 本次获取文件的最大数量
        // bandchild 是否打开各级子目录 缺省值为false 表示不打开
        // bsort 是否按文件名排序
        bool opendir(const string &dirname, const string &ruler, const int max = 1000, bool bandchild = false, bool bsort = false);

        // 读取文件
        bool readdir();

    private:
        // 打开文件
        bool _opendir(const string &dirname, const string &ruler, const int max, bool bandchild);
    };

    // 自旋锁
    //  基于核心机制 - atomic_flag
    //  atomic_flag 是最基础的原子布尔类型，只有两种状态：置位（true） 和 清零（false）
    //  它提供两个关键原子操作：
    //  test_and_set()：测试当前值并同时置位（返回旧值）
    //  clear()：清零标志
    class spinlock_mutex
    {
    private:
        atomic_flag flag;
        spinlock_mutex &operator=(spinlock_mutex &) = delete;
        spinlock_mutex(spinlock_mutex &) = delete;

    public:
        spinlock_mutex()
        {
            flag.clear();
        }
        void lock() // 开锁
        {
            while (flag.test_and_set())
                ;
        }
        void unlock() // 解锁
        {
            flag.clear();
        }
    };

    // 文件日志操作
    class clogfile
    {
    private:
        ofstream fout;           // 写入文件的类
        string m_filename;       // 文件路径
        ios::openmode m_mode;    // 文件打开方式
        bool m_backup;           // 是否自动切换日志
        bool m_enbuffer;         // 是否启用文件缓冲区
        int m_maxsize;           // 当日志文件的大小超过本参数时，自动切换日志
        spinlock_mutex m_splock; // 自旋锁
    public:
        // 缺省值为100，默认是100m
        clogfile(int maxsize = 100) : m_maxsize(maxsize) {}

        // 文件日志的打开操作
        // 文件打开方式缺省值默认是ios::app
        // backup为是否自动切换日志，缺省值为true
        // enbuffer是否启用文件缓存区，缺省值为false
        bool open(const string &filename, const ios::openmode = ios::app, bool backup = true, bool enbuffer = false);

        // 第一类输入，在输入内容前输入时间，并且将内容格式化输入到文件
        template <typename... Argc>
        bool write(const char *fmt, Argc... argc)
        {
            if (fout.is_open() == false)
                return false;
            backup();
            m_splock.lock();
            fout << ltime1() << " " << sformat(fmt, argc...);
            m_splock.unlock();
            return fout.good();
        }

        // 第二类输入，将内容输入到文件
        template <class T>
        clogfile &operator<<(const T &t)
        {
            backup();
            m_splock.lock();
            fout << t;
            m_splock.unlock();
            return *this;
        }

        void close() { fout.close(); }

        ~clogfile() { fout.close(); }

    private:
        bool backup(); // 自动切换日志
    };

    // 接收socket的对端发送过来的数据。
    // sockfd：可用的socket连接。
    // buffer：接收数据缓冲区的地址。
    // ibuflen：本次成功接收数据的字节数。
    // itimeout：读取数据超时的时间，单位：秒，-1-不等待；0-无限等待；>0-等待的秒数。
    // 返回值：true-成功；false-失败，失败有两种情况：1）等待超时；2）socket连接已不可用。
    bool tcpread(const int sockfd, string &buffer, const int itimeout = 0);                  // 读取文本数据。
    bool tcpread(const int sockfd, void *buffer, const int ibuflen, const int itimeout = 0); // 读取二进制数据。

    // 向socket的对端发送数据。
    // sockfd：可用的socket连接。
    // buffer：待发送数据缓冲区的地址。
    // ibuflen：待发送数据的字节数。
    // 返回值：true-成功；false-失败，如果失败，表示socket连接已不可用。
    bool tcpwrite(const int sockfd, const string &buffer);                  // 写入文本数据。
    bool tcpwrite(const int sockfd, const void *buffer, const int ibuflen); // 写入二进制数据。

    // 从已经准备好的socket中读取数据。
    // sockfd：已经准备好的socket连接。
    // buffer：存放数据的地址。
    // n：本次打算读取数据的字节数。
    // 返回值：成功接收到n字节的数据后返回true，socket连接不可用返回false。
    bool readn(const int sockfd, char *buffer, const size_t n);

    // 向已经准备好的socket中写入数据。
    // sockfd：已经准备好的socket连接。
    // buffer：待写入数据的地址。
    // n：待写入数据的字节数。
    // 返回值：成功写入完n字节的数据后返回true，socket连接不可用返回false。
    bool writen(const int sockfd, const char *buffer, const size_t n);

    // socket通讯的服务端类
    class ctcpserver
    {
    private:
        int m_socklen;                   // 结构体struct sockadde_in的大小
        struct sockaddr_in m_clientaddr; // 客户端地址信息
        struct sockaddr_in m_servaddr;   // 服务端地址信息
        int m_listenfd;                  // 服务端用于监听的socket
        int m_connfd;                    // 客户端连上的socket

    public:
        ctcpserver() : m_listenfd(-1), m_connfd(-1) {}

        // 服务端初始化
        // port 指定服务端用于监听的端口
        bool initserver(const unsigned int port, const int backlog = 5);

        // 从已连接队列中获取一个客户端连接如果已连接队列为空，将阻塞等待
        // 返回值，true 成功获取了一个客户端连接，false 失败 如果accept失败 可以重新accept
        bool accept();

        // 获取客户端的ip地址
        // 返回值，客户端的ip地址 如192.16.1.100
        char *getip();

        // 接收对端发送的信息
        // buffer 存储接收数据的缓存区
        // ibuflen 打算接收数据的大小
        // itimeout dendritic数据的超时时间 -1不等待 0 无限等待 >0 等待的秒数
        // 返回 true 成功 false 失败 1.超时 2.socket不可用
        bool read(string &buffer, const int itimeout = 0);                  // 有报头
        bool read(void *buffer, const int ibuflen, const int itimeout = 0); // 没有报头，自己设置此次接收数据的长度

        // 向对端发送数据
        // buffer 待发送数据缓冲区
        // ibuflen 待发送数据大小
        // 返回值 true 成功 false 失败 代码socket连接不可以用
        bool write(const string &buffer);                  // 先发送报头，再发送内容 发送文本数据
        bool write(const void *buffer, const int ibuflen); // 直接发送内容 发送二进制数据

        void closelisten();
        void closeclient();
        ~ctcpserver()
        {
            closelisten();
            closeclient();
        }
    };

    // 客户端socket
    class ctcpclient
    {
    private:
        int m_connfd; // 客户端的socket
        string m_ip;  // 服务端ip
        int m_port;   // 服务端端口
    public:
        ctcpclient() : m_connfd(-1), m_port(0) {}

        // 传入服务端ip与端口，将其存储在struct sockaddr_in 里，通过connct函数链接
        bool connect(const string &ip, const int port);

        // 接收对端发送过来的数据
        // buffer 存储接收数据缓冲区
        // ibuflen 打算接收数据的大小
        // itimeout 等待数据的超时实际 -1 不等 0无序等待 >0 等待的秒数
        bool read(string &buffer, const int itimeout = 0);                 // 接收文本数据
        bool read(void *buffer, const int ibuflen, const int itimeot = 0); // 接收二进制数据

        // 向对端发送数据
        // buffer 待发送数据的缓冲区
        // ibuflen 发送数据的大小
        bool write(const string &buffer);            // 发送文本数据
        bool write(const void *buffer, int lbuflen); // 发送二进制数据

        void close();

        ~ctcpclient();
    };

    // 忽视所有信号，缺省值为false 如果是true 则会关闭全部的可以关闭的IO
    void closeioandsignal(bool bcloseio = false);

    // 信号量
    class csemp
    {
    private:
        int m_mid;  // semget返回的信号量操作id，用于后续对信号量进行操作
        int m_kind; // 信号量类型 用于互斥锁为0 用于生产消费队列为SEM_UNDO。
        union semun // 自定义结构体，满足程序初始化的需求，注重value（用于初始化信号量的值），另外两个不重要；
        {
            int val; // 用于初始化信号量的值
            struct semid_ds *buf;
            unsigned short *arry;
        };

    public:
        csemp() : m_mid(-1) {}
        csemp(const csemp &) = delete;            // 禁用拷贝构造函数
        csemp &operator=(const csemp &) = delete; // 禁用赋值函数

        // 如果信号量已存在，获取信号量；如果信号量不存在，则创建它并初始化为value。
        // 如果用于互斥锁，value填1，sem_flg填SEM_UNDO。
        // 如果用于生产消费者模型，value填0，sem_flg填0。
        bool init(key_t key, const unsigned int value = 1, int kind = SEM_UNDO);

        bool wait(int value = -1); // 将信号量的值加上value 如果信号量的值小于或等于0 则等待

        bool post(int value = 1); // 将信号量的值加上value
        ~csemp() {}               // 析构函数

        int getvalue(); // 返回信号量的值

        bool destroy(); // 销毁信号量
    };

// 以下几个宏用于进程的心跳。
#define MAXNUMP 1000   // 最大的进程数量。
#define SHMKEYP 0x5095 // 共享内存的key。
#define SEMKEYP 0x5095 // 信号量的key。

    // 进程心跳信息的结构体。
    struct st_procinfo
    {
        int pid = 0;             // 进程id。
        char pname[51] = {0};    // 进程名称，可以为空。
        int timeout = 0;         // 超时时间，单位：秒。
        time_t atime = 0;        // 最后一次心跳的时间，用整数表示。
        st_procinfo() = default; // 有了自定义的构造函数，编译器将不提供默认构造函数，所以启用默认构造函数。
        st_procinfo(const int in_pid, const string &in_pname, const int in_timeout, const time_t in_atime)
            : pid(in_pid), timeout(in_timeout), atime(in_atime) { strncpy(pname, in_pname.c_str(), 50); }
    };

    // 进程心跳操作类。
    class cpactive
    {
    public:
        int m_shmid;        // 共享内存的id。
        int m_pos;          // 当前进程在共享内存进程组中的位置。
        st_procinfo *m_shm; // 指向共享内存的地址空间。

    public:
        cpactive() : m_shmid(-1), m_pos(-1), m_shm(nullptr) {}; // 初始化成员变量。

        // 把当前进程的信息加入共享内存进程组中。
        bool addpinfo(const int timeout, const string &pname = "", clogfile *logfile = nullptr);

        // 更新共享内存进程组中当前进程的心跳时间。
        bool uptatime();

        ~cpactive(); // 从共享内存中删除当前进程的心跳记录。
    };
}
#endif
