#include <cstdio>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

int main(int argc, char *argv[])
{
    if (argc < 3)
    {
        printf("Using:./procctl timetvl program argv ...\n");
        printf("Example:/project/tools/bin/procctl 10 /usr/bin/tar zcvf /tmp/tmp.tgz /usr/include\n");
        printf("Example:/project/tools/bin/procctl 60 /project/idc/bin/crtsurfdata /project/idc/ini/stcode.ini /tmp/idc/surfdata /log/idc/crtsurfdata.log csv,xml,json\n");

        printf("本程序是服务程序的调度程序，周期性启动服务程序或shell脚本。\n");
        printf("timetvl 运行周期，单位：秒。\n");
        printf("        被调度的程序运行结束后，在timetvl秒后会被procctl重新启动。\n");
        printf("        如果被调度的程序是周期性的任务，timetvl设置为运行周期。\n");
        printf("        如果被调度的程序是常驻内存的服务程序，timetvl设置小于5秒。\n");
        printf("program 被调度的程序名，必须使用全路径。\n");
        printf("...     被调度的程序的参数。\n");
        printf("注意，本程序不会被kill杀死，但可以用kill -9强行杀死。\n\n\n");

        return -1;
    }

    // 关闭所有的信号和IO 子进程也会继承这一点 并且调用的可执行程序也会继承这一点
    for (int i = 1; i < 64; i++)
    {
        signal(i, SIG_IGN);
        close(i);
    }

    // 生成子进程，父进程退出，让程序运行在后台，由系统1号进程托管，不受shell的控制。
    if (fork() != 0)
        exit(0);

    // 把子进程退出的信号SIGCHLD恢复为默认行为，让父进程可以调用wait()函数等待子进程退出。
    signal(SIGCHLD, SIG_DFL);

    // 用于execv调用可执行程序
    char *grcv[argc];
    for (int i = 2; i < argc; i++)
        grcv[i - 2] = argv[i];
    grcv[argc - 2] = nullptr;
    while (true)
    {
        if (fork() == 0) // 子程序执行程序
        {
            execv(argv[2], grcv);
            exit(0);
        }
        else // 父程序等待子程序结束后再次启动
        {
            wait(nullptr);
            sleep(atoi(argv[1]));
        }
    }
}

/*int execv(const char *path, char *const argv[]);
path：新程序的完整路径（如 "/bin/ls"）。

argv[]：参数数组（以 NULL 结尾的字符串数组），argv[0] 通常是程序名。

特点
参数传递：使用数组（argv[]）传递命令行参数。

环境变量：继承当前进程的环境变量。

路径要求：必须提供完整路径（不能仅用程序名）。

比如我要执行一个/home/mysql/project-test/public.cpp程序
那么我应该先编译他 比如g++ -o public public.cpp
那么path为/home/mysql/project-test/public
argv 对应 /home/mysql/project-test/public，参数1，参数2，参数...*/