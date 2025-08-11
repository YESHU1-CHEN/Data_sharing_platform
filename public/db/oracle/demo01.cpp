#include "_ooci.h"
using namespace idc;

struct girls
{
    int id;
    char btime[21];
    char yz[31];
} girl;
int main()
{
    connection conn;
    if (conn.connecttodb("scott/tiger@snorcl11g_128", "Simplified Chinese_China.AL32UTF8") != 0)
    {
        printf("%d %s\n", conn.rc(), conn.message());
        return -1;
    }

    sqlstatement sql(&conn);
    sql.prepare("drop table girl");
    if (sql.execute() != 0)
    {
        printf("sql.execute(drop table girl)failed\n %d %s\n", sql.rc(), sql.message());
    }

    sql.prepare("create table girl(id number(2),birthday date,yz varchar2(30))");

    if (sql.execute() != 0)
    {
        printf("create table girl(id number(2),birthday date,yz varchar2(30))\n %d %s\n", sql.rc(), sql.message());
        return -1;
    }

    sql.prepare("insert into girl(id,birthday,yz) values(:1,to_date(:3,'yyyy-mm-dd hh24:mi:ss'),:3)");
    sql.bindin(1, girl.id);
    sql.bindin(2, girl.btime, 20);
    sql.bindin(3, girl.yz, 30);
    for (int i = 1; i <= 10; i++)
    {
        girl.id = i;
        sprintf(girl.btime, "2025-07-22 22:48:%02d", i);
        sprintf(girl.yz, "倾城倾国");
        if (sql.execute() != 0)
        {
            printf("insert into girl(id,birthday,yz) values(:1,:2,to_date(:3,'yyyy-mm-dd hh24:mi:ss  failed\n %d %s\n", sql.rc(), sql.message());
            return -1;
        }
    }

    sql.prepare("select id,birthday,yz from girl where id>=:1 and id<=:2");
    if (sql.execute() != 0)
    {
        printf("select id,birthday,yz from girl where id>=1 and id<=5 failed\n %d %s\n", sql.rc(), sql.message());
        return -1;
    }
    sql.bindout(1, girl.id);
    sql.bindout(2, girl.btime, 20);
    sql.bindout(3, girl.yz, 30);

    while (true)
    {
        memset(&girl, 0, sizeof(girl));
        if (sql.next() != 0)
            break;
        printf("id:%d birthday:%s yz:%s\n", girl.id, girl.btime, girl.yz);
    }
    conn.commit();
    return 0;
}