#include "_tools.h"

void ctcols::inidata()
{
    m_vallcols.clear();
    m_vpkcols.clear();
    m_allcols.clear();
    m_pkcols.clear();
}

bool ctcols::allcols(connection &conn, char *tablename)
{
    sqlstatement sql(&conn);
    memset(&stcolumns, 0, sizeof stcolumns);
    sql.prepare("select lower(column_name),lower(data_type),data_length from USER_TAB_COLUMNS where table_name=upper(:1) order by column_id");
    sql.bindin(1, tablename, 30);
    sql.bindout(1, stcolumns.colname, 30);
    sql.bindout(2, stcolumns.datatype, 30);
    sql.bindout(3, stcolumns.collen);
    if (sql.execute() != 0)
    {
        return false;
    }
    while (sql.next() == 0)
    {
        // 各种字符串类型
        {
            if (strcmp(stcolumns.datatype, "char") == 0)
            {
                strcpy(stcolumns.datatype, "char");
            }

            if (strcmp(stcolumns.datatype, "nchar") == 0)
            {
                strcpy(stcolumns.datatype, "char");
            }

            if (strcmp(stcolumns.datatype, "varchar2") == 0)
            {
                strcpy(stcolumns.datatype, "char");
            }

            if (strcmp(stcolumns.datatype, "nvarchar2") == 0)
            {
                strcpy(stcolumns.datatype, "char");
            }

            if (strcmp(stcolumns.datatype, "rowid") == 0)
            {
                strcpy(stcolumns.datatype, "char");
                stcolumns.collen = 18;
            }
        }

        // 日期类型
        if (strcmp(stcolumns.datatype, "date") == 0)
        {
            strcpy(stcolumns.datatype, "date");
            stcolumns.collen = 14;
        }

        // 数字类型
        {
            if (strcmp(stcolumns.datatype, "number") == 0)
            {
                strcpy(stcolumns.datatype, "number");
            }

            if (strcmp(stcolumns.datatype, "integer") == 0)
            {
                strcpy(stcolumns.datatype, "number");
            }

            if (strcmp(stcolumns.datatype, "float") == 0)
            {
                strcpy(stcolumns.datatype, "number");
            }
        }

        // 其他数据类型
        {
            if ((strcmp(stcolumns.datatype, "number") != 0) && (strcmp(stcolumns.datatype, "date") != 0) && (strcmp(stcolumns.datatype, "char") != 0))
            {
                continue;
            }
        }

        if ((strcmp(stcolumns.datatype, "number") == 0))
        {
            stcolumns.collen = 22;
        }

        m_allcols = m_allcols + stcolumns.colname + ",";

        m_vallcols.push_back(stcolumns);
        memset(&stcolumns, 0, sizeof stcolumns);
    }

    if (sql.rpc() > 0)
    {
        deleterstr(m_allcols, ',');
    }
    return true;
}

bool ctcols::pkcols(connection &conn, char *tablename)
{
    sqlstatement sql(&conn);
    sql.prepare("select lower(column_name),position from USER_CONS_COLUMNS where table_name=upper(:1) and constraint_name=(select constraint_name from USER_CONSTRAINTS where table_name=upper(:2) and constraint_type='P' and generated = 'USER NAME') order by position");
    sql.bindin(1, tablename, 30);
    sql.bindin(2, tablename, 30);
    sql.bindout(1, stcolumns.colname, 30);
    sql.bindout(2, stcolumns.pkseq);
    memset(&stcolumns, 0, sizeof stcolumns);
    if (sql.execute() != 0)
    {
        return false;
    }
    while (sql.next() == 0)
    {
        m_pkcols = m_pkcols + stcolumns.colname + ",";
        m_vpkcols.push_back(stcolumns);
        memset(&stcolumns, 0, sizeof stcolumns);
    }

    if (sql.rpc() > 0)
    {
        deleterstr(m_allcols, ',');
    }

    for (auto &a : m_vpkcols)
    {
        for (auto &b : m_vallcols)
        {
            if (strcmp(a.colname, b.colname) == 0)
            {
                b.pkseq = a.pkseq;
                break;
            }
        }
    }
    return true;
}