#include "public.h"
using namespace idc;

cpactive m_cpactive; // 进程的心跳

void EXIT(int sig); // 捕获信号2和信号15

cdir m_cdir;

int main(int argc, char *argv[])
{
    // 程序的帮助。
    if (argc != 4)
    {
        printf("\n");
        printf("Using:/project/tools/bin/gzipfiles pathname matchstr timeout\n\n");

        printf("Example:/project/tools/bin/gzipfiles /tmp/idc/surfdata \"*.xml,*.json\" 0.01\n");
        cout << R"(        /project/tools/bin/gzipfiles /log/idc "*.log.20*" 0.02)" << endl;
        printf("        /project/tools/bin/procctl 300 /project/tools/bin/gzipfiles /log/idc \"*.log.20*\" 0.02\n");
        printf("        /project/tools/bin/procctl 300 /project/tools/bin/gzipfiles /tmp/idc/surfdata \"*.xml,*.json\" 0.01\n\n");

        printf("这是一个工具程序，用于压缩历史的数据文件或日志文件。\n");
        printf("本程序把pathname目录及子目录中timeout天之前的匹配matchstr文件全部压缩，timeout可以是小数。\n");
        printf("本程序不写日志文件，也不会在控制台输出任何信息。\n");
        printf("本程序调用/usr/bin/gzip命令压缩文件。\n\n\n");

        return -1;
    }

    signal(2, EXIT);
    signal(15, EXIT);
     closeioandsignal(true);
    m_cpactive.addpinfo(160, "gzipfiles");

    if (m_cdir.opendir(argv[1], argv[2], 10000, true) == false)
    {
        cout << "m_cdir.opendir(" << argv[1] << ")failed\n";
        return -1;
    }

    string deadline = ltime1("yyyymmddhh24miss", 0 - atof(argv[3]) * 24 * 60 * 60);
    while (m_cdir.readdir())
    {
        if ((m_cdir.m_mtime < deadline) && (matchstr(m_cdir.m_filename, "*.gz") == false))
        {
            // 压缩文件，调用操作系统的gzip命令。
            string strcmd = "/usr/bin/gzip -f " + m_cdir.m_ffilename + " 1>/dev/null 2>/dev/null";
            system(strcmd.c_str());
            cout << "/usr/bin/gzip -f " << m_cdir.m_ffilename << "OK" << endl;
        }
        else
        {
            cout << "/usr/bin/gzip -f " << m_cdir.m_ffilename << "failed" << endl;
        }
        m_cpactive.uptatime();
    }
    return 0;
}

void EXIT(int sig)
{
    exit(0);
}