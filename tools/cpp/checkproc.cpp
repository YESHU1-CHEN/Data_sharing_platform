#include "public.h"
using namespace idc;
clogfile logfile;
int main(int argc, char *argv[])
{ // 程序的帮助。
    if (argc != 2)
    {
        printf("\n");
        printf("Using:./checkproc logfilename\n");

        printf("Example:/project/tools/bin/procctl 10 /project/tools/bin/checkproc /tmp/log/checkproc.log\n\n");

        printf("本程序用于检查后台服务程序是否超时，如果已超时，就终止它。\n");
        printf("注意：\n");
        printf("  1）本程序由procctl启动，运行周期建议为10秒。\n");
        printf("  2）为了避免被普通用户误杀，本程序应该用root用户启动。\n");
        printf("  3）如果要停止本程序，只能用killall -9 终止。\n\n\n");
        return 0;
    }

    if (logfile.open(argv[1]) == false)
    {
        // cout << 11111 << endl;
        return -1;
    }
    logfile.write("checkproc开始运行\n");
    // 本程序是守护程序，由周期性程序运行
    closeioandsignal(); // 关闭所有的信号以及io 只可以通过-9终止

    int m_shmid = -1;
    struct st_procinfo *m_shm;
    if ((m_shmid = shmget(key_t(SHMKEYP), MAXNUMP * sizeof(struct st_procinfo), 0666 | IPC_CREAT)) == -1)
    {
        logfile.write("shmget()failed\n");
        return -1;
    }

    if ((m_shm = (struct st_procinfo *)shmat(m_shmid, 0, 0)) == (void *)-1)
    {
        logfile.write("shmat()failed\n");
        return -1;
    }

    for (int i = 0; i < MAXNUMP; i++)
    {

        if (m_shm[i].pid == 0)
            continue;
        struct st_procinfo tmp = m_shm[i];
        logfile.write("进程pid=%d(%s)存在\n", tmp.pid, tmp.pname);
        int iret = kill(tmp.pid, 0);
        if (iret == -1)
        {
            logfile.write("进程pid=%d(%s)已经不存在\n", tmp.pid, tmp.pname);
            memset(&m_shm[i], 0, sizeof(struct st_procinfo));
            continue;
        }
        if ((time(0) - m_shm[i].atime) > m_shm[i].timeout)
        {
            logfile.write("进程pid=%d(%s)已经超时。\n", tmp.pid, tmp.pname);
        }
        else
            continue;
        kill(m_shm[i].pid, 15);
        for (int j = 0; j < 5; j++)
        {
            sleep(1);
            if ((iret = kill(tmp.pid, 0)) == -1)
                break;
        }
        if (iret == -1)
        {
            logfile.write("程序pid=%d(%s)已正常被终止\n", tmp.pid, tmp.pname);
            continue;
        }
        else
        {
            kill(tmp.pid, 9);
            logfile.write("进程pid=%d(%s)已经被强制删除\n", tmp.pid, tmp.pname);
            memset(&m_shm[i], 0, sizeof(struct st_procinfo));
        }
    }
    logfile.write("checkproc结束运行\n");
    shmdt(m_shm);
    return 0;
}