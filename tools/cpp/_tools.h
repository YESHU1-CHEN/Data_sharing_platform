#ifndef _TOOLS_H
#define _TOOLS_H

#include "public.h"
#include "_ooci.h"
using namespace idc;

// 获取这个表的主键以及所有字段
class ctcols
{
    struct st_columns
    {
        char colname[31];  // 列名
        char datatype[31]; // 列的数据类型，分number、date、char
        int collen;        // 列的长度；number固定20，date固定19，插入的长度则由表结构定义
        int pkseq;         // 如果列是主键的字段，则存放主键字段的顺序，从1开始，不是主键取值为0
    } stcolumns;

public:
    vector<struct st_columns> m_vallcols; // 存放全部字段信息的容器
    vector<struct st_columns> m_vpkcols;  // 存放主键字段信息的容器
    string m_allcols;                     // 全部的字段名列表，以字符串存放，中间用半角的逗号分隔
    string m_pkcols;                      // 主键字段名列表，以字符串存放，主键用半角的逗号分隔
    void inidata();

    // 获取指定表的全部字段信息
    bool allcols(connection &conn, char *tablename);

    // 获取指定表的主键字段信息
    bool pkcols(connection &conn, char *tablename);
};
#endif