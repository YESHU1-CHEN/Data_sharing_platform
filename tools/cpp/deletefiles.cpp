#include "public.h"
using namespace idc;

void EXIT(int sig); // 设置程序在接收到信号2和信号15的退出程序

// 类的定义要放在程序外面，当程序退出的时候才会调用类的析构函数

cpactive m_cpactive; // 进程的心跳

cdir m_cdir; // 用于打开该目录并获取该目录下的全部文件，根据条件选择是否打开子目录

int main(int argc, char *argv[])
{

    // 程序的帮助。
    if (argc != 4)
    {
        printf("\n");
        printf("Using:/project/tools/bin/deletefiles pathname matchstr timeout\n\n");

        printf("Example:/project/tools/bin/deletefiles /tmp/idc/surfdata \"*.xml,*.json\" 0.01\n");
        cout << R"(        /project/tools/bin/deletefiles /log/idc "*.log.20*" 0.02)" << endl;
        printf("        /project/tools/bin/procctl 300 /project/tools/bin/deletefiles /log/idc \"*.log.20*\" 0.02\n");
        printf("        /project/tools/bin/procctl 300 /project/tools/bin/deletefiles /tmp/idc/surfdata \"*.xml,*.json\" 0.01\n\n");

        printf("这是一个工具程序，用于删除历史的数据文件或日志文件。\n");
        printf("本程序把pathname目录及子目录中timeout天之前的匹配matchstr文件全部删除，timeout可以是小数。\n");
        printf("本程序不写日志文件，也不会在控制台输出任何信息。\n\n\n");

        return -1;
    }
    m_cpactive.addpinfo(30, "deletefiles"); // 加入心跳，限定30s

     closeioandsignal(true);
    signal(2, EXIT);
    signal(15, EXIT);

    // cout << m_cdir.m_fmt << endl;
    if (m_cdir.opendir(argv[1], argv[2], 10000, true) == false)
    {
        cout << "<_cdir.opendir(" << argv[1] << ")failed\n";
        return -1;
    }

    // 获取deadline时间，所有在这个时间之前的文件都应该删除
    string deadline = ltime1("yyyymmddhh24miss", 0 - atof(argv[3]) * 24 * 60 * 60);

    //cout << deadline << endl;

    // makereturn 0;
    while (m_cdir.readdir())
    {
        // cout << m_cdir.m_mtime << ' ' << deadline << endl;
        if (m_cdir.m_mtime < deadline)
        {
            cout << "remove" << m_cdir.m_filename << "OK" << endl;
            remove(m_cdir.m_ffilename.c_str()); // 移除文件
        }
        else
        {
            cout << m_cdir.m_mtime << ' ' << deadline << endl;
            cout << "remove" << m_cdir.m_filename << "not" << endl;
        }
    }
    return 0;
}

void EXIT(int sig)
{
    exit(0);
}