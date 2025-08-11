#include "_ooci.h"
using namespace idc;
struct girls
{
    int id;
    char birthday[21];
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
    // sql.prepare("insert into girl(id,birthday,yz,memo) values(2,to_date('2025-07-23 19:58:00','yyyy-mm-dd hh24:mi:ss'),'沉鱼落雁',empty_clob())");

    sql.prepare("select pic from girl where id=1");
    sql.bindblob();
    if (sql.execute() != 0)
    {
        printf("%d %s\n", sql.rc(), sql.message());
        return -1;
    }

    if (sql.next() != 0)
    {
        printf("1\n");
        return 0;
    }
    if (sql.lobtofile("/home/mysql/project-test/public/db/oracle/2.jpeg") != 0)
    {
        printf("%d %s\n", sql.rc(), sql.message());
        return -1;
    }
    conn.commit();
}