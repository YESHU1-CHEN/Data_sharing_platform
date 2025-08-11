#include "_tools.h"
using namespace idc;

clogfile logfile; // 日志对象
connection conn;  // 数据库连接对象
cpactive pactive; // 程序的心跳
struct st_columns
{
    char colname[31];  // 列名
    char datatype[31]; // 列的数据类型，分number、date、char
    int collen;        // 列的长度；number固定20，date固定19，插入的长度则由表结构定义
    int pkseq;         // 如果列是主键的字段，则存放主键字段的顺序，从1开始，不是主键取值为0
} stcolumns;
// 帮助文档
void help();
void EXIT(int sig);
bool _xmltoarg(const string str);
bool _xmltodb();                                                                                  // 处理文件入库的主函数
bool _xmltodb(const string &ffilename, const string &filename, int &num_, const string &dirname); // 处理文件入库的字函数
bool loadxmltodb(const string &xmlfilename);                                                      // 把数据入库的参数配置文件starg.inifilename加载导vxmltotable容器中
vector<struct st_xmltotable> vxmltotable;                                                         // 数据入库的参数的容器
bool findxmltotable(const string filename);                                                       // 根据待入库的文件名，查找入库参数，得到对应的表名
bool movefile(const string &filename, const string &ffilename, bool flag);                        // 将已处理的文件放入成功备份目录或失败备份目录
int exe_(sqlstatement &sql_insert, sqlstatement &sql_update, vector<st_columns> &insert_1, vector<string> &insert_, vector<st_columns> &update_1, vector<string> &update_, const string &ffilename, const string &filename, int &num_);
// 程序运行参数的结构体
struct st_arg
{
    char connstr[101];     // 数据库的连接参数
    char charset[51];      // 数据库的字符集
    char inifilename[301]; // 数据入库的参数配置文件
    char xmlpath[301];     // 待入库xml文件存放的目录
    char xmlpathbak[301];  // xml文件入库后的备份目录
    char xmlpatherr[301];  // 入库失败的xml文件存放的目录
    int timetvl;           // 本程序运行的时间间隔，本程序常驻内存
    int timeout;           // 本程序运行时的超时时间
    char pname[51];        // 本程序运行时的程序名
} starg;

// 数据入库参数的结构体
struct st_xmltotable
{
    char filename[101]; // xml文件的匹配规则，用逗号分隔
    char tname[31];     // 待入库的表名
    int uptbz;          // 更新标志 1-更新 2-不更新
    char execsql[301];  // 处理xml文件前，执行的SQL语句
} stxmltotable;

int main(int argc, char *argv[])
{
    signal(2, EXIT);
    signal(15, EXIT);
    if (argc != 3)
    {
        help();
        return -1;
    }
    // 打开日志文件
    if (logfile.open(argv[1]) == false)
    {
        printf("打开文件日志失败\n");
        return -1;
    }
    // 解析xml
    if (_xmltoarg(argv[2]) == false)
    {
        cout << 1 << endl;
        return -1;
    }
    pactive.addpinfo(starg.timeout, starg.pname);
    // 业务处理主函数
    _xmltodb();
}

bool _xmltodb()
{
    // 把数据入库的参数配置文件starg.inifilename加载导vxmltotable容器中
    if (loadxmltodb(starg.inifilename) == false)
    {
        return false;
    }
    // 登录数据库
    if (conn.connecttodb(starg.connstr, starg.charset) != 0)
    {
        logfile.write("conn.connecttodb(%s %s) failed\n错误代码:%d 错误信息:%s\n", starg.connstr, starg.charset, conn.rc(), conn.message());
        return false;
    }
    pactive.uptatime();
    cdir dir;
    while (true)
    {
        pactive.uptatime();
        // 打开xml存放的目录文件
        if (dir.opendir(starg.xmlpath, "*.XML", 10000, false, true) == false)
        {
            logfile.write("dir.open(%s) failed\n", starg.xmlpath);
            return false;
        }
        // 处理文件入库的字函数
        int num_ = 0;
        while (dir.readdir())
        {
            pactive.uptatime();
            if (_xmltodb(dir.m_ffilename, dir.m_filename, num_, dir.m_dirname) == false)
            {
                movefile(dir.m_filename, dir.m_ffilename, false);
            }
            else
            {
                movefile(dir.m_filename, dir.m_ffilename, true);
            }
            // break;
        }
        // break;
        if (num_ == 0)
            sleep(starg.timetvl);
    }
    return true;
}
// 处理文件入库的字函数
bool _xmltodb(const string &ffilename, const string &filename, int &num_, const string &dirname)
{
    pactive.uptatime();
    // 得到这个文件属于的表的表名
    if (findxmltotable(filename) == false)
    {
        return false;
    }
    // logfile.write("%s\n", filename.c_str());
    //  获取这个表的所有字段和所有主键
    ctcols tcols;
    if (tcols.allcols(conn, stxmltotable.tname) == false)
        return false;
    if (tcols.pkcols(conn, stxmltotable.tname) == false)
        return false;
    string insertstr_1;
    string insertstr_2;
    string insertstr;
    vector<st_columns> insert_1;
    string updatestr_1;
    string updatestr_2;
    string updatestr;
    vector<st_columns> update_1;
    int cnt = 0;
    for (auto &i : tcols.m_vallcols)
    {
        // logfile.write("colname:%s\n", i.colname);
        if (strcmp(i.colname, "upttime") == 0)
            continue;

        insertstr_1 = insertstr_1 + i.colname + ',';
        if (strcmp(i.colname, "keyid") == 0)
        {
            insertstr_2 = insertstr_2 + sformat("SEQ_%s.nextval", stxmltotable.tname + 2) + ',';
            continue;
        }
        else if (strcmp(i.datatype, "date") == 0)
        {
            insertstr_2 = insertstr_2 + sformat("to_date(:%d,'yyyymmddhh24miss')", ++cnt) + ',';
        }
        else
        {
            insertstr_2 = insertstr_2 + sformat(":%d", ++cnt) + ',';
        }
        stcolumns.collen = i.collen;
        stcolumns.pkseq = i.pkseq;
        strcpy(stcolumns.colname, i.colname);
        strcpy(stcolumns.datatype, i.datatype);
        insert_1.push_back(stcolumns);
    }
    deleterstr(insertstr_1, ',');
    deleterstr(insertstr_2, ',');
    insertstr = sformat("insert into %s(%s) values(%s)", stxmltotable.tname, insertstr_1.c_str(), insertstr_2.c_str());
    sqlstatement sql_insert(&conn);
    sql_insert.prepare(insertstr);
    vector<string> insert_;
    insert_.resize(cnt);
    pactive.uptatime();
    for (int i = 0; i < cnt; i++)
    {
        sql_insert.bindin(i + 1, insert_[i], insert_1[i].collen);
    }

    cnt = 0;
    for (auto &i : tcols.m_vallcols)
    {
        if (i.pkseq != 0)
            continue;
        if (strcmp(i.colname, "keyid") == 0)
            continue;
        if (strcmp(i.colname, "upttime") == 0)
        {
            updatestr_1 = updatestr_1 + sformat("%s=sysdate", i.colname) + ',';
            continue;
        }
        else if (strcmp(i.datatype, "date") == 0)
        {
            updatestr_1 = updatestr_1 + sformat("%s=to_date(:%d)", i.colname, ++cnt) + ',';
            stcolumns.collen = i.collen;
            stcolumns.pkseq = i.pkseq;
            strcpy(stcolumns.colname, i.colname);
            strcpy(stcolumns.datatype, i.datatype);
            update_1.push_back(stcolumns);
        }
        else
        {
            updatestr_1 = updatestr_1 + sformat("%s=:%d", i.colname, ++cnt) + ',';
            stcolumns.collen = i.collen;
            stcolumns.pkseq = i.pkseq;
            strcpy(stcolumns.colname, i.colname);
            strcpy(stcolumns.datatype, i.datatype);
            update_1.push_back(stcolumns);
        }
    }
    pactive.uptatime();
    for (auto &i : tcols.m_vallcols)
    {
        if (i.pkseq == 0)
            continue;
        if (strcmp(i.datatype, "date") == 0)
        {
            updatestr_2 = updatestr_2 + sformat("and %s=to_date(:%d,'yyyymmddhh24miss')", i.colname, ++cnt) + ' ';
        }
        else if (strcmp(i.colname, "date") != 0)
        {
            updatestr_2 = updatestr_2 + sformat("and %s=:%d", i.colname, ++cnt) + ' ';
        }
        stcolumns.collen = i.collen;
        stcolumns.pkseq = i.pkseq;
        strcpy(stcolumns.colname, i.colname);
        strcpy(stcolumns.datatype, i.datatype);
        update_1.push_back(stcolumns);
    }
    deleterstr(updatestr_1, ',');
    deleterstr(updatestr_2, ' ');
    updatestr = sformat("update %s set %s where 1=1 %s", stxmltotable.tname, updatestr_1.c_str(), updatestr_2.c_str());
    sqlstatement sql_update(&conn);
    sql_update.prepare(updatestr);
    vector<string> update_;
    // logfile.write("insert:%s\n update:%s\n", insertstr.c_str(), updatestr.c_str());
    update_.resize(cnt);
    for (int i = 0; i < cnt; i++)
    {
        sql_update.bindin(i + 1, update_[i], update_1[i].collen);
    }
    int res = exe_(sql_insert, sql_update, insert_1, insert_, update_1, update_, ffilename, filename, num_);
    if (res == 5)
    {
        logfile.write("日志文件打开失败\n");
        return false;
    }
    else if (res == 4)
    {
        logfile.write("执行先行sql语句失败\n");
        return false;
    }
    else if (res == 3)
    {
        logfile.write("数据库连接失败或网络问题\n");
        return false;
    }
    pactive.uptatime();
    return true;
}

// 将已处理的文件放入成功备份目录或失败备份目录
bool movefile(const string &filename, const string &ffilename, bool flag)
{
    if (flag == true)
    {
        string tmpffilename = ffilename;
        tmpffilename = replacestr(tmpffilename, starg.xmlpath, starg.xmlpathbak, false);
        rename(ffilename.c_str(), tmpffilename.c_str());
    }
    else
    {
        string tmpffilename = ffilename;
        tmpffilename = replacestr(tmpffilename, starg.xmlpath, starg.xmlpatherr, false);
        rename(ffilename.c_str(), tmpffilename.c_str());
    }
    return true;
}

int exe_(sqlstatement &sql_insert, sqlstatement &sql_update, vector<st_columns> &insert_1, vector<string> &insert_, vector<st_columns> &update_1, vector<string> &update_, const string &ffilename, const string &filename, int &num_)
{
    pactive.uptatime();
    // cout << update_1.size() << ' ' << update_.size() << endl;
    int insert_cnt = 0;
    int update_cnt = 0;
    int total_cnt = 0;
    ctimer timer;
    if (strlen(stxmltotable.execsql) != 0)
    {
        sqlstatement sql__(&conn);
        sql__.prepare(stxmltotable.execsql);
        if (sql__.execute() != 0)
        {
            logfile.write("sql__.execute() failed\n SQL语句:%s\n错误代码:%d 错误信息:%s\n", sql__.sql(), sql__.rc(), sql__.message());
            return 4;
        }
        conn.commit();
    }
    cifile fin;
    if (fin.open(ffilename) == false)
    {
        logfile.write("fin.open(%s) failed\n", ffilename.c_str());
        conn.rollback();
        return 5;
    }
    string buffer;
    bool flag = true;
    while (fin.readline(buffer, "<endl/>"))
    {
        pactive.uptatime();
        int cnt = 0;
        for (auto &i : insert_1)
        {
            string tmp;
            getxmlbuffer(buffer, i.colname, tmp, i.collen);
            picknumber(tmp, false, false);
            if (strcmp(i.datatype, "date") == 0)
            {
                picknumber(tmp, false, false);
                insert_[cnt] = tmp.c_str();
            }
            else if (strcmp(i.datatype, "number") == 0)
            {
                picknumber(tmp, true, true);
                insert_[cnt] = tmp.c_str();
            }
            else
            {
                insert_[cnt] = tmp.c_str();
            }
            cnt++;
        }
        cnt = 0;
        for (auto &i : update_1)
        {
            pactive.uptatime();
            string tmp;
            getxmlbuffer(buffer, i.colname, tmp, i.collen);
            if (strcmp(i.datatype, "date") == 0)
            {
                picknumber(tmp, false, false);
                update_[cnt] = tmp.c_str();
                // cout << tmp.c_str() << endl;
            }
            else if (strcmp(i.datatype, "number") == 0)
            {
                picknumber(tmp, true, true);
                update_[cnt] = tmp.c_str();
                // cout << tmp.c_str() << endl;
            }
            else
            {
                update_[cnt] = tmp.c_str();
                // cout << tmp.c_str() << endl;
            }
            cnt++;
        }
        total_cnt++;
        if (sql_insert.execute() != 0)
        {
            // 违反唯一性约束
            if (sql_insert.rc() == 1)
            {
                if (stxmltotable.uptbz == 1)
                {
                    // cout << 1 << endl;
                    if (sql_update.execute() != 0)
                    {
                        logfile.write("sql_update.execute() failed\n SQL语句:%s\n错误代码:%d 错误信息:%s\n", sql_update.sql(), sql_update.rc(), sql_update.message());
                        // 数据库连接失败或网络问题
                        if (sql_update.rc() == 03113 || sql_update.rc() == 03114 || sql_update.rc() == 03135 || sql_update.rc() == 13014)
                        {
                            return 2;
                        }
                    }
                    else
                    {
                        update_cnt++;
                    }
                }
                else
                {
                    logfile.write("sql_insert.execute() failed\n SQL语句:%s\n错误代码:%d 错误信息:%s\n", sql_insert.sql(), sql_insert.rc(), sql_insert.message());
                    // 数据库连接失败或网络问题
                    if (sql_insert.rc() == 03113 || sql_insert.rc() == 03114 || sql_insert.rc() == 03135 || sql_insert.rc() == 13014)
                    {
                        return 2;
                    }
                }
            }
            else
            {
                logfile.write("sql_insert.execute() failed\n SQL语句:%s\n错误代码:%d 错误信息:%s\n", sql_insert.sql(), sql_insert.rc(), sql_insert.message());
            }
        }
        else
        {
            insert_cnt++;
        }
    }
    logfile.write("处理文件%s成功,总记录数:%d,插入总数:%d,更新总数:%d,花费时间:%.2f\n", filename.c_str(), total_cnt, insert_cnt, update_cnt, timer.elapsed());
    num_++;
    conn.commit();
    return 0;
}
// 根据待入库的文件名，查找入库参数，得到对应的表名
bool findxmltotable(const string filename)
{
    for (auto &ii : vxmltotable)
    {
        pactive.uptatime();
        if (matchstr(filename, ii.filename))
        {
            // logfile.write("%s\n", ii.tname);
            stxmltotable = ii;
            return true;
        }
    }
    return false;
}
// 解析程序运行时所需的参数
bool _xmltoarg(const string str)
{
    // 解析数据库连接参数
    getxmlbuffer(str, "connstr", starg.connstr, 100);
    if (strlen(starg.connstr) == 0)
    {
        logfile.write("connstr is null\n");
        return false;
    }

    // 解析数据库字符集参数
    getxmlbuffer(str, "charset", starg.charset, 50);
    if (strlen(starg.charset) == 0)
    {
        logfile.write("charset is null\n");
        return false;
    }

    // 解析数据入库的参数配置文件
    getxmlbuffer(str, "inifilename", starg.inifilename, 300);
    if (strlen(starg.inifilename) == 0)
    {
        logfile.write("inifilename is null\n");
        return false;
    }

    // 解析待入库xml文件存放的目录
    getxmlbuffer(str, "xmlpath", starg.xmlpath, 300);
    if (strlen(starg.xmlpath) == 0)
    {
        logfile.write("xmlpath is null\n");
        return false;
    }

    // 解析待xml文件入库后的备份目录
    getxmlbuffer(str, "xmlpathbak", starg.xmlpathbak, 300);
    if (strlen(starg.xmlpathbak) == 0)
    {
        logfile.write("xmlpathbak is null\n");
        return false;
    }

    // 解析待入库失败的xml文件存放的目录
    getxmlbuffer(str, "xmlpatherr", starg.xmlpatherr, 300);
    if (strlen(starg.xmlpatherr) == 0)
    {
        logfile.write("xmlpatherr is null\n");
        return false;
    }

    // 解析本程序运行的时间间隔
    getxmlbuffer(str, "timetvl", starg.timetvl);
    if (starg.timetvl <= 0)
    {
        starg.timetvl = 120;
    }
    // 解析本程序运行的超时时间
    getxmlbuffer(str, "timeout", starg.timeout);
    if (starg.timeout <= 0)
    {
        starg.timeout = 120;
    }

    // 解析本程序运行的程序名
    getxmlbuffer(str, "pname", starg.pname, 50);
    return true;
}

void EXIT(int sig)
{
    logfile.write("程序退出,退出信号:%d\n", sig);
    exit(0);
}
// 显示程序的帮助
void help()
{
    printf("Using:/project/tools/bin/xmltodb logfilename xmlbuffer\n\n");

    printf("Sample:/project/tools/bin/procctl 10 /project/tools/bin/xmltodb /log/idc/xmltodb_vip.log "
           "\"<connstr>idc/idcpwd@snorcl11g_128</connstr><charset>Simplified Chinese_China.AL32UTF8</charset>"
           "<inifilename>/project/idc/ini/xmltodb.xml</inifilename>"
           "<xmlpath>/idcdata/xmltodb/vip</xmlpath><xmlpathbak>/idcdata/xmltodb/vipbak</xmlpathbak>"
           "<xmlpatherr>/idcdata/xmltodb/viperr</xmlpatherr>"
           "<timetvl>5</timetvl><timeout>50</timeout><pname>xmltodb_vip</pname>\"\n\n");

    printf("本程序是共享平台的公共功能模块,用于把xml文件入库到Oracle的表中。\n");
    printf("logfilename   本程序运行的日志文件。\n");
    printf("xmlbuffer     本程序运行的参数,用xml表示,具体如下:\n\n");

    printf("connstr     数据库的连接参数,格式:username/passwd@tnsname。\n");
    printf("charset     数据库的字符集，这个参数要与数据源数据库保持一致，否则会出现中文乱码的情况。\n");
    printf("inifilename 数据入库的参数配置文件。\n");
    printf("xmlpath     待入库xml文件存放的目录。\n");
    printf("xmlpathbak  xml文件入库后的备份目录。\n");
    printf("xmlpatherr  入库失败的xml文件存放的目录。\n");
    printf("timetvl     扫描xmlpath目录的时间间隔(执行入库任务的时间间隔),单位:秒,视业务需求而定,2-30之间。\n");
    printf("timeout     本程序的超时时间,单位:秒,视xml文件大小而定,建议设置30以上。\n");
    printf("pname       进程名，尽可能采用易懂的、与其它进程不同的名称，方便故障排查。\n\n");
}
// 获取程序入库的参数
bool loadxmltodb(const string &xmlfilename)
{
    cifile fin;
    if (fin.open(starg.inifilename) == false)
    {
        logfile.write("fin.open(%s) failed\n", starg.inifilename);
        return false;
    }
    string buffer;
    while (fin.readline(buffer, "<endl/>"))
    {
        memset(&stxmltotable, 0, sizeof stxmltotable);

        getxmlbuffer(buffer, "filename", stxmltotable.filename, 100);
        getxmlbuffer(buffer, "tname", stxmltotable.tname, 30);
        getxmlbuffer(buffer, "uptbz", stxmltotable.uptbz);
        getxmlbuffer(buffer, "execsql", stxmltotable.execsql, 300);

        vxmltotable.push_back(stxmltotable);
    }
    return true;
}