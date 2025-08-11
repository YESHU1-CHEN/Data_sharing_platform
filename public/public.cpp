#include "cmpublic.h"
#include "public.h"
using namespace std;

// 关于char str【】，如果规定大小是10，那么只可以使用9，系统会留一个位置给\0
namespace idc
{
    // 删除char*类型的字符串左边的特定字符c
    char *deletelstr(char *str, char c)
    {
        if (str == nullptr)
            return nullptr;
        char *p = str;
        while (*p == c) // 从左边开始遍历，找到第一个不是特定字符c的字符位置
        {
            p++;
        }
        // 关于char类型的字符串，我们通过strlen获取长度是从指针位置开始，直到遇到第一个\0截止
        // 关于memmove函数，memmove（char*a，char*b，size_t n)
        // 从b开始，把后续的n个字节地址复制到a，我们为了保护复制后的\0，需要把需要在\0调整到我们需要的位置
        // 这里我们把需要复制的长度+1，使得a复制的b的内容包括b的\0符号
        memmove(str, p, strlen(p) + 1);
        return str;
    }

    // 删除string类型的字符串左边的特定字符c
    string &deletelstr(string &s, char c)
    {
        int st, ed;
        st = ed = 0;
        if (s.size())
        {
            while (ed < s.size() && s[ed] == c)
            {
                ed++;
            }
            s.erase(st, ed);
        }
        return s;
    }

    // 删除char*类型的字符串右边的特定字符c
    char *deleterstr(char *str, char c)
    {
        if (str == nullptr)
            return nullptr;
        char *p = str + strlen(str) - 1; // 字符串str最右边的位置
        int cnt = strlen(str);
        while (*p == c) // 从左边开始遍历，找到第一个不是特定字符c的字符位置
        {
            p--;
            cnt--;
        }
        // 关于char类型的字符串，我们通过strlen获取长度是从指针位置开始，直到遇到第一个\0截止
        // 关于memmove函数，memmove（char*a，char*b，size_t n)
        // 从b开始，把后续的n个字节地址复制到a，我们为了保护复制后的\0，需要把需要在\0调整到我们需要的位置
        memmove(str, str, cnt);
        str[cnt] = '\0';
        return str;
    }

    // 删除string类型的字符串右边边的特定字符c
    string &deleterstr(string &str, char c)
    {
        int st, cnt;
        st = str.size() - 1;
        cnt = str.size();
        if (str.size())
        {
            while (st >= 0 && str[st] == c)
            {
                st--;
            }
            str.erase(st + 1, cnt - st);
        }
        return str;
    }

    char *deletelrstr(char *str, char c) // 删除char*类型的字符串左右边的特定字符c
    {
        deletelstr(str, c);
        deleterstr(str, c);
        return str;
    }
    string &deletelrstr(string &str, char c) // 删除string类型的字符串左右边的特定字符c
    {
        deletelstr(str, c);
        deleterstr(str, c);
        return str;
    }

    char *toupper(char *str) // 小写字母变大写字母，无视非字母字符
    {
        if (str == nullptr)
            return nullptr;
        for (int i = 0; i < strlen(str); i++)
        {
            if (str[i] <= 122 && str[i] >= 97)
            {
                str[i] -= 32;
            }
        }
        return str;
    }
    string &toupper(string &str) // 小写字母变大写字母，无视非字母字符
    {
        for (int i = 0; i < str.size(); i++)
        {
            if (str[i] <= 122 && str[i] >= 97)
            {
                str[i] -= 32;
            }
        }
        return str;
    }

    char *tolower(char *str) // 大写字母变小写字母，无视非字母字符
    {
        if (str == nullptr)
            return nullptr;
        for (int i = 0; i < strlen(str); i++)
        {
            if (str[i] <= 90 && str[i] >= 65)
            {
                str[i] += 32;
            }
        }
        return str;
    }
    string &tolower(string &str) // 大写字母变小写字母，无视非字母字符
    {
        for (int i = 0; i < str.size(); i++)
        {
            if (str[i] <= 90 && str[i] >= 65)
            {
                str[i] += 32;
            }
        }
        return str;
    }

    // 将char*str内的字符串str1变成str2，由flag决定是否循环转换
    // 不足，str的内存可能不够导致在memcpy时出现错误
    char *replacestr(char *str, const string str1, const string str2, bool flag)
    {
        string restr;
        if (flag && str2.find(str1) != std::string::npos)
            return str;
        if (flag)
        {
            string s(str);
            while (s.find(str1) != std::string::npos) // 循环替换，通过string类型的str进行循环替换，再把替换后的结构复制回char*类型的str
            {
                int st = s.find(str1);
                s.replace(st, str1.size(), str2);
            }
            memcpy(str, s.c_str(), s.size()); // 第三个参数是字节数，由于char类型数据大小就是1个字节，这里直接填长度
            str[s.size()] = '\0';             // 确保最后一位是0， 如果str是string类型则不需要
            return str;
        }
        for (int i = 0; i < strlen(str); i++)
        {
            if (str[i] == str1[0])
            {
                int cnt = 0;                          // 推测是否匹配成功
                for (int j = i; i < strlen(str); j++) // 发生匹配
                {
                    if (str[j] == str1[cnt])
                        cnt++;
                    else
                        break;
                }
                if (cnt == str1.size()) // 匹配成功
                    restr += str2, i += str1.size() - 1;
                else // 匹配失败
                    restr += str[i];
            }
            else // 匹配失败
                restr += str[i];
        }
        memcpy(str, restr.c_str(), restr.size()); // 复制
        str[restr.size()] = '\0';                 // 确保最后一位是'\0'
        return str;
    }

    string &replacestr(string &str, const string str1, const string str2, bool flag)
    {
        string restr;
        if (flag && str2.find(str1) != std::string::npos)
            return str;
        if (flag)
        {
            while (str.find(str1) != std::string::npos)
            {
                int st = str.find(str1);
                str.replace(st, str1.size(), str2);
            }
            return str;
        }
        for (int i = 0; i < str.size(); i++)
        {
            if (str[i] == str1[0])
            {
                int cnt = 0;
                for (int j = i; i < str.size(); j++)
                {
                    if (str[j] == str1[cnt])
                        cnt++;
                    else
                        break;
                }
                if (cnt == str1.size())
                    restr += str2, i += str1.size() - 1;
                else
                    restr += str[i];
            }
            else
                restr += str[i];
        }
        str = restr;
        return str;
    }

    ccmdstr::ccmdstr(const string &buffer, const string &sepstr, const bool bdelspace)
    {
        splittocmd(buffer, sepstr, bdelspace);
    }

    // 将str里的数字复制出来放到dest中，根据bsigned决定是否复制+和-符号，根据bdot决定是否提取小数点
    char *picknumber(const string &str, char *dest, const bool bsigned, const bool bdot)
    {
        if (dest == nullptr)
            return nullptr; // 判断空指针
        string s(dest);
        picknumber(str, s, bsigned, bdot);
        dest[s.size()] = '\0';
        return dest;
    }
    // 将str里的数字复制出来放到dest中，根据bsigned决定是否复制+和-符号，根据bdot决定是否复制小数点
    string &picknumber(const string &str, string &dest, const bool bsigned, const bool bdot)
    {
        for (int i = 0; i < str.size(); i++)
        {
            if (str[i] >= '0' && str[i] <= '9')
                dest += str[i];
            else if (bsigned && (str[i] == '+' || str[i] == '-'))
                dest += str[i];
            else if (bdot && str[i] == '.')
                dest += str[i];
        }
        return dest;
    }
    // 把自己的数字提取出来，根据bsigned决定是否提取+和-符号，根据bdot决定是否提取小数点
    string picknumber(const string &str, const bool bsigned, const bool bdot)
    {
        string s;
        picknumber(str, s, bsigned, bdot);
        return s;
    }

#include <vector>
#include <string>
#include <cctype>
#include <algorithm>

    // 辅助函数：分割字符串
    std::vector<std::string> split(const std::string &str, char delimiter)
    {
        std::vector<std::string> tokens;
        size_t start = 0;
        size_t end = str.find(delimiter);

        while (end != std::string::npos)
        {
            tokens.push_back(str.substr(start, end - start));
            start = end + 1;
            end = str.find(delimiter, start);
        }
        tokens.push_back(str.substr(start));
        return tokens;
    }

    bool matchstr(const std::string &str, const std::string &rules)
    {
        // 如果匹配规则表达式的内容是空的，返回false
        if (rules.empty())
            return false;

        // 如果匹配规则表达式的内容是"*"，直接返回true
        if (rules == "*")
            return true;

        std::string filename = str;
        std::string matchstr = rules;

        // 把字符串都转换成大写后再来比较
        toupper(filename);
        toupper(matchstr);

        // 分割规则字符串（支持多个模式，用逗号分隔）
        std::vector<std::string> patterns = split(matchstr, ',');

        for (const auto &pattern : patterns)
        {
            // 跳过空模式
            if (pattern.empty())
                continue;

            // 全星号模式（如***）直接匹配
            if (pattern.find_first_not_of('*') == std::string::npos)
                return true;

            // 分割通配符模式
            std::vector<std::string> parts = split(pattern, '*');

            // 移除空的部分（由连续**产生）
            parts.erase(std::remove_if(parts.begin(), parts.end(),
                                       [](const std::string &s)
                                       { return s.empty(); }),
                        parts.end());

            // 如果移除后没有内容，说明是***模式
            if (parts.empty())
                return true;

            size_t current_pos = 0; // 当前在目标字符串中的位置
            bool match_failed = false;

            // 处理第一个部分（如果存在）
            if (!pattern.empty() && pattern[0] != '*')
            {
                // 规则不以*开头，要求首部分匹配
                if (filename.substr(0, parts[0].size()) != parts[0])
                {
                    continue; // 尝试下一个模式
                }
                current_pos = parts[0].size();
            }

            // 处理中间部分（如果有多个部分）
            for (size_t i = 0; i < parts.size(); i++)
            {
                // 对于第一个部分，如果规则以*开头，我们已经跳过直接处理
                if (i == 0 && pattern[0] == '*')
                {
                    // 规则以*开头，第一个部分可以在任意位置
                    size_t pos = filename.find(parts[0], current_pos);
                    if (pos == std::string::npos)
                    {
                        match_failed = true;
                        break;
                    }
                    current_pos = pos + parts[0].size();
                }
                // 中间部分（非首尾）
                else if (i > 0 && i < parts.size() - 1)
                {
                    size_t pos = filename.find(parts[i], current_pos);
                    if (pos == std::string::npos)
                    {
                        match_failed = true;
                        break;
                    }
                    current_pos = pos + parts[i].size();
                }
                // 最后一个部分
                else if (i == parts.size() - 1)
                {
                    // 规则以*结尾，最后一个部分可以在任意位置
                    if (pattern.back() == '*')
                    {
                        size_t pos = filename.find(parts[i], current_pos);
                        if (pos == std::string::npos)
                        {
                            match_failed = true;
                            break;
                        }
                    }
                    // 规则不以*结尾，要求精确结尾匹配
                    else
                    {
                        if (filename.size() < parts[i].size() ||
                            filename.substr(filename.size() - parts[i].size()) != parts[i])
                        {
                            match_failed = true;
                            break;
                        }
                    }
                }
            }

            // 如果当前模式匹配成功，返回true
            if (!match_failed)
                return true;
        }

        // 所有模式都不匹配
        return false;
    }

    void ccmdstr::splittocmd(const string &buffer, const string &sepstr, bool flag)
    {
        m_cmdstr.clear();
        int st, ed;
        st = ed = 0;
        while (buffer.find(sepstr, st) != string::npos)
        {
            int ed = buffer.find(sepstr, st);

            string s = buffer.substr(st, ed - st);
            // cout << st << ' ' << ed << s<<endl;
            if (flag)
                deletelrstr(s); // 根据flag决定是否删除左右两边空格
            m_cmdstr.push_back(s);
            st = ed + sepstr.size();
        }
        if (st != buffer.size())
            m_cmdstr.push_back(buffer.substr(st));
    }

    const string &ccmdstr::operator[](int i) const
    {
        return m_cmdstr[i];
    }

    // 将m_cmdstr对于索引值为i的位置的字符串赋值给value，ilen缺省值为0，代表全赋值，其他值代表将字符串0-ilen部分赋值给value，ilen超出字符串长度代表全赋值
    bool ccmdstr::getvalue(const int i, string &value, const int ilen) const
    {
        if (i >= m_cmdstr.size())
            return false;
        string s = m_cmdstr[i];
        int len = s.size();
        if (ilen > 0 && ilen < len)
            len = ilen;
        value = s.substr(0, len);
        return true;
    }
    // 将m_cmdstr对于索引值为i的位置的字符串赋值给value，ilen缺省值为0，代表全赋值，其他值代表将字符串0-ilen部分赋值给value，ilen超出字符串长度代表全赋值
    bool ccmdstr::getvalue(const int i, char *value, const int ilen) const
    {
        if (value == nullptr)
            return false;
        if (i >= m_cmdstr.size())
            return false;
        string s = m_cmdstr[i];
        int len = s.size();
        if (ilen > 0 && ilen < len)
            len = ilen;
        memcpy(value, s.c_str(), len);
        value[len] = '\0'; // 字符串不包括'\0'
        return true;
    }
    // 将m_cmdstr[i]中的字符串把数字部分以及+和-号部分提取出来赋值给value
    bool ccmdstr::getvalue(const int i, int &value) const
    {
        if (i >= m_cmdstr.size())
            return false;
        try
        {
            value = stoi(picknumber(m_cmdstr[i], true));
        }
        catch (const std::exception &e) // 接收stoi的报错
        {
            return false;
        }
        return true;
    }

    // 将m_cmdstr[i]中的字符串把数字部分提取出来赋值给value
    bool ccmdstr::getvalue(const int i, unsigned int &value) const
    {
        if (i >= m_cmdstr.size())
            return false;
        try
        {
            value = stoi(picknumber(m_cmdstr[i]));
        }
        catch (const std::exception &e) // 接收stoi的报错
        {
            return false;
        }
        return true;
    }
    // 将m_cmdstr[i]中的字符串把数字部分以及+和-号部分提取出来赋值给value
    bool ccmdstr::getvalue(const int i, long &value) const
    {
        if (i >= m_cmdstr.size())
            return false;
        try
        {
            value = stol(picknumber(m_cmdstr[i], true));
        }
        catch (const std::exception &e) // 接收stol的报错
        {
            return false;
        }
        return true;
    }
    // 将m_cmdstr[i]中的字符串把数字部分提取出来赋值给value
    bool ccmdstr::getvalue(const int i, unsigned long &value) const
    {
        if (i >= m_cmdstr.size())
            return false;
        try
        {
            value = stoul(picknumber(m_cmdstr[i]));
        }
        catch (const std::exception &e) // 接收stoul的报错
        {
            return false;
        }
        return true;
    }
    // 将m_cmdstr[i]中的字符串把数字部分以及+和-号部分和小数点提取出来赋值给value
    bool ccmdstr::getvalue(const int i, double &value) const
    {
        if (i >= m_cmdstr.size())
            return false;
        try
        {
            value = stod(picknumber(m_cmdstr[i], true, true));
        }
        catch (const std::exception &e) // 接收stod的报错
        {
            return false;
        }
        return true;
    }

    // 将m_cmdstr[i]中的字符串把数字部分以及+和-号部分和小数点提取出来赋值给value
    bool ccmdstr::getvalue(const int i, float &value) const
    {
        if (i >= m_cmdstr.size())
            return false;
        try
        {
            value = stof(picknumber(m_cmdstr[i], true, true));
        }
        catch (const std::exception &e) // 接收stof报错
        {
            return false;
        }
        return true;
    }

    // 将m_cmdstr[i]中的字符串赋值给value
    bool ccmdstr::getvalue(const int i, bool &value) const
    {
        if (i >= m_cmdstr.size())
            return false;
        string s = m_cmdstr[i];
        toupper(s);
        if (s == "TRUE")
            value = true;
        else
            value = false;
        return false;
    }

    // 将在xmlbuffer中由<fieldname>和</fieldname>包裹的字符串赋值给value
    bool getxmlbuffer(const string &xmlbuffer, const string &fieldname, string &value, const int ilen)
    {
        string st = "<" + fieldname + ">";
        string ed = "</" + fieldname + ">";
        int sti = xmlbuffer.find(st);
        if (sti == string::npos)
            return false;
        int edi = xmlbuffer.find(ed);
        if (edi == string::npos)
            return false;
        int len = edi - sti - st.size();
        if (ilen > len || ilen == 0)
            value = xmlbuffer.substr(sti + st.size(), len);
        else
            value = xmlbuffer.substr(sti + st.size(), ilen);
        return true;
    }

    // 将在xmlbuffer中由<fieldname>和</fieldname>包裹的字符串赋值给value
    bool getxmlbuffer(const string &xmlbuffer, const string &fieldname, char *value, const int ilen)
    {
        if (value == nullptr)
            return false;
        string s;
        if (getxmlbuffer(xmlbuffer, fieldname, s, ilen))
        {
            memcpy(value, s.c_str(), s.size());
            value[s.size()] = '\0';
            return true;
        }
        else
            return false;
    }

    // 将在xmlbuffer中由<fieldname>和</fieldname>包裹的字符串根据false或者true赋值给value
    bool getxmlbuffer(const string &xmlbuffer, const string &fieldname, bool &value)
    {
        string s;
        if (getxmlbuffer(xmlbuffer, fieldname, s))
        {
            toupper(s);
            if (s == "TRUE")
                value = true;
            else
                value = false;
            return true;
        }
        else
            return false;
    }

    // 将在xmluffer中由<fieldname>和</fieldname>包裹的字符串中的数字以及+/-提取后赋值给value
    bool getxmlbuffer(const string &xmlbuffer, const string &fieldname, int &value)
    {
        string s;
        if (getxmlbuffer(xmlbuffer, fieldname, s))
        {
            try
            {
                value = stoi(picknumber(s, true));
            }
            catch (const std::exception &e)
            {
                return false;
            }
            return true;
        }
        else
            return true;
    }

    // 将在xmlbuffer中由<fieldname>和</fieldname>包裹的字符串中的数字提取后赋值给value
    bool getxmlbuffer(const string &xmlbuffer, const string &fieldname, unsigned int &value)
    {
        string s;
        if (getxmlbuffer(xmlbuffer, fieldname, s))
        {
            try
            {
                value = stoi(picknumber(s));
            }
            catch (const std::exception &e)
            {
                return false;
            }
            return true;
        }
        else
            return false;
    }

    // 将在xmlbuffer中由<fieldname>和</fieldname>包裹的字符串中的数字以及+/-提取后赋值给value
    bool getxmlbuffer(const string &xmlbuffer, const string &fieldname, long &value)
    {
        string s;
        if (getxmlbuffer(xmlbuffer, fieldname, s))
        {
            try
            {
                value = stol(picknumber(s, true));
            }
            catch (const std::exception &e)
            {
                return false;
            }
            return true;
        }
        else
            return false;
    }

    // 将在xmlbuffer中由<fieldname>和</fieldname>包裹的字符串中的数字提取后赋值给value
    bool getxmlbuffer(const string &xmlbuffer, const string &fieldname, unsigned long &value)
    {
        string s;
        if (getxmlbuffer(xmlbuffer, fieldname, s))
        {
            try
            {
                value = stoul(picknumber(s));
            }
            catch (const std::exception &e)
            {
                return false;
            }
            return true;
        }
        else
            return true;
    }

    // 将在xmlbuffer中由<fieldname>和</fieldname>包裹的字符串中的数字以及+/-和小数点提取后赋值给value
    bool getxmlbuffer(const string &xmlbuffer, const string &fieldname, double &value)
    {
        string s;
        if (getxmlbuffer(xmlbuffer, fieldname, s))
        {
            try
            {
                value = stod(picknumber(s, true, true));
            }
            catch (const std::exception &e)
            {
                return false;
            }
            return true;
        }
        else
            return false;
    }

    // 将在xmlbuffer中由<fieldname>和</fieldname>包裹的字符串中的数字以及+/-和小数点提取后赋值给value
    bool getxmlbuffer(const string &xmlbuffer, const string &fieldname, float &value)
    {
        string s;
        if (getxmlbuffer(xmlbuffer, fieldname, s))
        {
            try
            {
                value = stof(picknumber(s, true, true));
            }
            catch (const std::exception &e)
            {
                return false;
            }
            return true;
        }
        else
            return true;
    }
    // 将time_t转变成对应fmt格式的字符串，然后存储到string类型的strtime里
    string &timetostr(const time_t time, string &strtime, const string &fmt)
    {
        // cout << fmt << endl;
        //   tm 结构体
        /*struct tm
        {
            int tm_sec;   // 秒 [0, 60]（60 用于闰秒）
            int tm_min;   // 分 [0, 59]
            int tm_hour;  // 时 [0, 23]
            int tm_mday;  // 月内日期 [1, 31]
            int tm_mon;   // 月份 [0, 11]（0=一月）
            int tm_year;  // 自 1900 起的年数（2023 年为 123）
            int tm_wday;  // 周几 [0, 6]（0=周日）
            int tm_yday;  // 年内第几天 [0, 365]
            int tm_isdst; // 夏令时标志：>0（启用）、0（禁用）、<0（未知）
        };*/
        // time_t转换成tm localtime(&time_t,&tm)
        struct tm sttm;
        localtime_r(&time, &sttm); // 将time_t转变成tm
        // Linux是localtime_r(&time_t, &tm)
        // windows是localtime_r(&tm, &time_t)
        sttm.tm_year += 1900;
        sttm.tm_mon++;

        // 缺省的时间格式。
        if ((fmt == "") || (fmt == "yyyy-mm-dd hh24:mi:ss"))
        {
            strtime = sformat("%04u-%02u-%02u %02u:%02u:%02u", sttm.tm_year, sttm.tm_mon, sttm.tm_mday,
                              sttm.tm_hour, sttm.tm_min, sttm.tm_sec);
            return strtime;
        }

        if (fmt == "yyyy-mm-dd hh24:mi")
        {
            strtime = sformat("%04u-%02u-%02u %02u:%02u", sttm.tm_year, sttm.tm_mon, sttm.tm_mday,
                              sttm.tm_hour, sttm.tm_min);
            return strtime;
        }

        if (fmt == "yyyy-mm-dd hh24")
        {
            strtime = sformat("%04u-%02u-%02u %02u", sttm.tm_year, sttm.tm_mon, sttm.tm_mday, sttm.tm_hour);
            return strtime;
        }

        if (fmt == "yyyy-mm-dd")
        {
            strtime = sformat("%04u-%02u-%02u", sttm.tm_year, sttm.tm_mon, sttm.tm_mday);
            return strtime;
        }

        if (fmt == "yyyy-mm")
        {
            strtime = sformat("%04u-%02u", sttm.tm_year, sttm.tm_mon);
            return strtime;
        }

        if (fmt == "yyyymmddhh24miss")
        {
            strtime = sformat("%04u%02u%02u%02u%02u%02u", sttm.tm_year, sttm.tm_mon, sttm.tm_mday,
                              sttm.tm_hour, sttm.tm_min, sttm.tm_sec);
            // cout << strtime << endl;
            return strtime;
        }

        if (fmt == "yyyymmddhh24mi")
        {
            strtime = sformat("%04u%02u%02u%02u%02u", sttm.tm_year, sttm.tm_mon, sttm.tm_mday,
                              sttm.tm_hour, sttm.tm_min);
            return strtime;
        }

        if (fmt == "yyyymmddhh24")
        {
            strtime = sformat("%04u%02u%02u%02u", sttm.tm_year, sttm.tm_mon, sttm.tm_mday, sttm.tm_hour);
            return strtime;
        }

        if (fmt == "yyyymmdd")
        {
            strtime = sformat("%04u%02u%02u", sttm.tm_year, sttm.tm_mon, sttm.tm_mday);
            return strtime;
        }

        if (fmt == "hh24miss")
        {
            strtime = sformat("%02u%02u%02u", sttm.tm_hour, sttm.tm_min, sttm.tm_sec);
            return strtime;
        }

        if (fmt == "hh24mi")
        {
            strtime = sformat("%02u%02u", sttm.tm_hour, sttm.tm_min);
            return strtime;
        }

        if (fmt == "hh24")
        {
            strtime = sformat("%02u", sttm.tm_hour);
            return strtime;
        }

        if (fmt == "mi")
        {
            strtime = sformat("%02u", sttm.tm_min);
            return strtime;
        }

        return strtime;
    }

    // 将time_t转变成对应fmt格式的字符串，然后存储到char*类型的strtime里
    char *timetostr(const time_t time, char *strtime, const string &fmt)
    {
        // cout << fmt << endl;
        if (strtime == nullptr)
            return nullptr;
        string s;
        timetostr(time, s, fmt);
        // size_type copy(char* dest, size_type count, size_type pos = 0) const;
        // dest	    char*	    目标字符数组的指针（必须预先分配足够内存）
        // count	size_type	要复制的最大字符数
        // pos	    size_type	源字符串中的起始位置（默认为 0，即从开头复制）
        // 返回实际复制的字符数量（可能小于 count，如果字符串长度不足）
        // 复制的内容不会自动添加 '\0' 终止符，需要手动添加
        s.copy(strtime, s.size());
        strtime[s.size()] = '\0';
        return strtime;
    }

    // 将time_t转变成对应fmt格式的字符串
    string timetostr1(const time_t time, const string &fmt)
    {
        // cout << fmt << endl;
        string str;
        timetostr(time, str, fmt);
        return str;
    }

    // 将time_t进行加减后转变成对应fmt格式的字符串，然后存储到string类型的strtime
    string &ltime(string &strtime, const string &fmt, const int timetvl)
    {
        time_t time_;
        time(&time_);
        time_ += timetvl;
        timetostr(time_, strtime, fmt);
        return strtime;
    }
    //// 将time_t进行加减后转变成对应fmt格式的字符串，然后存储到char*类型的strtime
    char *ltime(char *strtime, const string &fmt, int timetvl)
    {
        time_t time_;
        time(&time_);
        time_ += timetvl;
        timetostr(time_, strtime, fmt);
        return strtime;
    }

    // 将time_t进行加减后转变成对应fmt格式的字符串
    string ltime1(const string &fmt, const int timetvl)
    {
        string str;
        time_t time_;
        time(&time_);
        time_ += timetvl;
        // cout << fmt << endl;
        //  cout << time_ << endl;
        timetostr(time_, str, fmt);
        // cout << str << endl;
        return str;
    }

    // 将字符串时间转为time_t,字符串格式必须包含yyyy mm dd hh mi ss
    time_t strtotime(const string &str)
    {
        string yyyy, mm, dd, hh, mi, ss;
        string time = picknumber(str);
        if (time.size() != 14)
            return -1;
        yyyy = time.substr(0, 4);
        mm = time.substr(4, 2);
        dd = time.substr(6, 2);
        hh = time.substr(8, 2);
        mi = time.substr(10, 2);
        ss = time.substr(12, 2);
        struct tm stmm;
        try
        {
            stmm.tm_year = stoi(yyyy) - 1900;
            stmm.tm_mon = stoi(mm) - 1;
            stmm.tm_mday = stoi(dd);
            stmm.tm_hour = stoi(hh);
            stmm.tm_min = stoi(mi);
            stmm.tm_sec = stoi(ss);
        }
        catch (const std::exception &e)
        {
            return -1;
        }
        // time_t mktime(tm* timeptr);
        return mktime(&stmm);
    }

    // 将时间串st_time时间加timetvl后存储到ed_timr，保持fmt格式
    bool addtime(const string &st_time, char *ed_time, const int timetvl, const string &fmt)
    {
        if (ed_time == nullptr)
            return false;
        time_t time = strtotime(st_time) + timetvl;
        timetostr(time, ed_time, fmt);
        if (ed_time == nullptr)
            return false;
        return true;
    }
    // 将时间串st_time时间加timetvl后存储到ed_time，保持fmt格式
    bool addtime(const string &st_time, string &ed_time, int timetvl, const string &fmt)
    {
        time_t time = strtotime(st_time) + timetvl;
        timetostr(time, ed_time, fmt);
        if (ed_time.size() == 0)
            return false;
        return true;
    }

    // 计时器构造函数，调用start函数
    ctimer::ctimer()
    {
        start();
    }

    // start，开始计时，初始化开始时间和结束时间，获取开始时间
    void ctimer::start()
    {
        memset(&st, 0, sizeof(timeval));
        memset(&ed, 0, sizeof(timeval));
        gettimeofday(&st, 0);
    }

    // elapsed，结束计时，返回消耗时间s，精确到微秒，再次调用start函数
    double ctimer::elapsed()
    {
        gettimeofday(&ed, 0);
        string stt;
        stt = sformat("%d.%06d", st.tv_sec, st.tv_usec);
        string edd;
        edd = sformat("%d.%06d", ed.tv_sec, ed.tv_usec);
        double time = stod(edd) - stod(stt);
        start();
        return time;
    }

    // 创建目录或文件所在目录
    bool newdir(const string &str, bool flag)
    {
        int st = 1; // 0是根目录
        int ed = 0;
        while (str.find('/', st) != string::npos)
        {
            ed = str.find('/', st);
            string str_ = str.substr(0, ed);
            st = ed + 1;
            if (access(str_.c_str(), F_OK) == 0) // 判断目录是否存在
                continue;
            if (mkdir(str_.c_str(), 0755) != 0) // 创建目录
            {
                perror("mkdir()failed");
                return false;
            }
            cout << str_ << endl;
        }
        if (!flag) // 表示最后一个'/'后面的是目录
        {
            string str_ = str.substr(st);
            if (access(str_.c_str(), F_OK) == 0) // 判断目录是否存在
                return true;
            if (mkdir(str_.c_str(), 0755) != 0) // 创建目录
            {
                perror("mkdir()failed");
                return false;
            }
            // cout << str_ << endl;
        }
        return true;
    }

    // 重命名文件
    bool renamefile(const string &st_str, const string &ed_str)
    {
        if (access(st_str.c_str(), F_OK) == -1) // 查看原文件是否存在
            return false;
        if (newdir(ed_str, true) == false) // 创建目标文件所在目录
            return false;
        if (rename(st_str.c_str(), ed_str.c_str()) == -1) // 重命名
            return false;
        return true;
    }

    // 打开文件，缺省值默认是ios::in
    bool cifile::open(const string &filename, const ios::openmode mode)
    {
        if (fin.is_open())
            fin.close();
        fin.open(filename, mode);
        file = filename;
        return fin.is_open();
    }

    // 以行文的方式读取文件
    bool cifile::readline(string &buffer, const string &end)
    {
        buffer.clear();
        while (true)
        {
            if (fin.eof()) // 读完
                break;
            string bufferline;
            getline(fin, bufferline); // 获取一行
            buffer += bufferline;
            if (end == "") // 无截至符，直接退出循环
                return true;
            if (buffer.find(end, buffer.length() - end.length()) != string::npos) // 有截止符，看这次读取是否读取到截至符
                return true;
            buffer += '\n'; // getline从文件中读取一行的时候，会删除\n，所以，这里要补上\n，因为这个\n不应该被删除。
        }
        return false;
    }

    // 以二进制方式读取文件，每次读取的内容大小不应该超过bufsize的大小，把读取到的数据存储到buffer内
    int cifile::read(void *buffer, const int bufsize)
    {
        memset(buffer, 0, sizeof bufsize);
        fin.read(static_cast<char *>(buffer), bufsize);
        return fin.gcount();
    }

    // 关闭并且删除文件
    bool cifile::closeandremove()
    {
        if (fin.is_open() == false)
            return false;
        fin.close();
        if (remove(file.c_str()) == -1)
            return false;
        return true;
    }

    // 关闭文件
    void cifile::close()
    {
        fin.close();
    }

    // 打开文件 btmp缺省值为true，启动临时文件 mode缺省值为ios::in，代表打开方式，flag、缺省值默认是true 表示开启缓存区
    bool cofile::open(const string &file, const bool btmp, const ios::openmode mode, const bool flag)
    {
        // 如果fout已打开，则关闭它
        if (fout.is_open())
            fout.close();
        newdir(file); // 创建文件所在目录
        file1 = file;
        if (btmp) // 启动临时文件
        {
            file2 = file + ".tmp";
            fout.open(file2, mode);
        }
        else // 不启动临时文件
        {
            file2.clear();
            fout.open(file1, mode);
        }

        // 关闭缓存区
        if (flag == false)
            fout << unitbuf;

        return fout.is_open();
    }

    // 以二进制方式写入文件
    bool cofile::write(void *buffer, int bufsize)
    {
        if (fout.is_open() == false)
            return false;
        fout.write(static_cast<char *>(buffer), bufsize);
        return fout.good();
    }

    // 关闭文件并且把临时文件变为正式文件
    bool cofile::closeandrename()
    {
        if (fout.is_open() == false)
            return false;
        fout.close();
        if (!file2.empty())
            if (renamefile(file2, file1))
                return true;
            else
                return false;
        return true;
    }

    // 关闭文件并且删除临时文件
    void cofile::close()
    {
        if (fout.is_open() == false)
            return;
        fout.close();
        if (!file2.empty())
        {
            remove(file2.c_str());
        }
        return;
    }

    // 获取文件字节大小
    int filesize(const string &file)
    {
        struct stat st;
        if (stat(file.c_str(), &st) == -1)
            return -1;
        return st.st_size;
    }

    // 获取当前文件的最后一次修改时间并且以fmt格式保存在mtime
    bool filemtime(const string &file, char *mtime, const string &fmt)
    {
        struct stat st;
        if (stat(file.c_str(), &st) == -1)
            return false;
        timetostr(st.st_mtime, mtime, fmt);
        return true;
    }

    // 获取当前文件的最后一次修改时间并且以fmt格式保存在mtime
    bool filemtime(const string &file, string &mtime, const string &fmt)
    {
        struct stat st;
        if (stat(file.c_str(), &st) == -1)
            return false;
        timetostr(st.st_mtime, mtime, fmt);
        return true;
    }

    // 修改目录或者文件的时间
    bool setmtime(const string &file, const string &mtime)
    {
        struct utimbuf st;
        st.actime = st.modtime = strtotime(mtime);
        if (utime(file.c_str(), &st) == -1)
            return false;
        return true;
    }

    // 复制文件，复制前先检查原文件是否存在，创建目标文件目录，然后进行复制
    bool copyfile(const string &st_str, const string &ed_str)
    {
        cofile file1;
        cifile file2;
        int total = filesize(st_str);
        int haveread = 0;
        int nowread = 0;

        if (access(st_str.c_str(), F_OK) != 0)
            return false;

        newdir(ed_str);

        char buffer[5000];

        if (file2.open(st_str, ios::in | ios::binary) == false)
            return false;
        if (file1.open(ed_str, true, ios::out | ios::binary) == false)
            return false;

        while (true)
        {
            if (total - haveread >= 5000)
                nowread = 5000;
            else
                nowread = total - haveread;
            file2.read(buffer, nowread);
            file1.write(buffer, nowread);

            haveread += nowread;
            if (total == haveread)
                break;
        }
        file1.closeandrename();
        file2.close();

        string time;
        filemtime(st_str, time);
        setmtime(ed_str, time);
        return true;
    }

    // 设置文件的时间格式
    void cdir::setfmt(const string &str)
    {
        m_fmt = str;
        return;
    }

    // 打开目录，获取目录中文件的列表，存入m_filename中
    // dirname 目录名
    // ruler 文件名匹配规则
    // maxfile 本次获取文件的最大数量
    // bandchild 是否打开各级子目录 缺省值为false 表示不打开
    // bsort 是否按文件名排序
    bool cdir::opendir(const string &dirname, const string &ruler, const int max, bool bandchild, bool bsort)
    {
        // cout << dirname << endl;
        m_filelist.clear(); // 每次打开一个目录都清空之前打开的目录信息
        m_pos = 0;          // 索引重置
        if (newdir(dirname, false) == false)
            return false; // 如果目录不存在就创建它

        if (_opendir(dirname, ruler, max, bandchild) == false)
            return false; // 打开目录

        if (bsort) // 升序排序
        {
            sort(m_filelist.begin(), m_filelist.end());
        }
        return true;
    }

    // 获取目录文件
    bool cdir::_opendir(const string &dirname, const string &ruler, const int max, bool bandchild)
    {
        // cout << ruler << endl;
        DIR *dir;                // 目录对象
        struct dirent *m_dirent; // 目录内对象
        if ((dir = ::opendir(dirname.c_str())) == nullptr)
            return false;

        while ((m_dirent = ::readdir(dir)) != nullptr)
        {
            if (m_filelist.size() >= max)
                break;

            // 文件名以"."打头的文件不处理。.是当前目录，..是上一级目录，其它以.打头的都是特殊目录和文件。
            if (m_dirent->d_name[0] == '.')
                continue;

            string dirname_or_filename = dirname + '/' + m_dirent->d_name; // 得到全路径
            // cout << dirname_or_filename << endl;
            //   cout << m_dirent->d_type << endl;
            if (static_cast<int>(m_dirent->d_type) == 4 && bandchild) // 是目录，根据条件打开
            {
                if (_opendir(dirname_or_filename, ruler, max, bandchild) == false)
                {
                    closedir(dir);
                    return false;
                }
            }
            if (static_cast<int>(m_dirent->d_type) == 8) // 是文件
            {
                // cout << dirname_or_filename << endl;
                // cout << m_dirent->d_name << endl;
                if (matchstr(m_dirent->d_name, ruler))
                {
                    m_filelist.push_back(std::move(dirname_or_filename));
                    // cout << dirname_or_filename << endl;
                }
            }
        }

        closedir(dir);
        return true;
    }

    // 读取文件
    bool cdir::readdir()
    {
        // 已经读完全部文件
        if (m_pos >= m_filelist.size())
        {
            m_pos = 0;
            m_filelist.clear();
            return false;
        }
        // cout << m_fmt << endl;
        struct stat st;                  // 文件结构体
        m_ffilename = m_filelist[m_pos]; // 文件绝对路径
        int pos = m_ffilename.find_last_of('/');
        m_dirname = m_ffilename.substr(0, pos);   // 文件目录
        m_filename = m_ffilename.substr(pos + 1); // 文件名
        if (stat(m_ffilename.c_str(), &st) != 0)
            return false;
        m_filesize = st.st_size;                  // 文件大小。
        m_ctime = timetostr1(st.st_ctime, m_fmt); // 获取文件的创建时间
        m_atime = timetostr1(st.st_atime, m_fmt); // 获取文件的最后一次访问时间
        m_mtime = timetostr1(st.st_mtime, m_fmt); // 获取文件最后一次修改时间
        // cout << m_fmt << endl;
        m_pos++;
        return true;
    }

    cdir::~cdir()
    {
        m_filelist.clear();
    }

    // 打开文件
    bool clogfile::open(const string &filename, ios::openmode mode, bool backup, bool enbuffer)
    {
        if (fout.is_open())
            fout.close();
        m_filename = filename;
        m_mode = mode;
        m_backup = backup;
        m_enbuffer = enbuffer;
        newdir(m_filename, true);
        fout.open(m_filename, m_mode);
        if (m_enbuffer == false)
            fout << unitbuf; // 是否启用文件缓冲区。
        return fout.is_open();
    }

    // 自动切换日志
    bool clogfile::backup()
    {
        if (m_backup == false)
            return true;
        if (fout.is_open() == false) // 文件未打开
            return false;
        if (fout.tellp() > m_maxsize * 1024 * 1024)
        {
            m_splock.lock();                                                    // 上锁
            fout.close();                                                       // 先关闭文件
            string newfilename = m_filename + '.' + ltime1("yyyymmddhh24miss"); // 原文件名.当前时间
            rename(m_filename.c_str(), newfilename.c_str());
            fout.open(m_filename, m_mode); // 打开文件
            if (m_enbuffer == false)
                fout << unitbuf; // 判断是否启动文件缓冲区。
            m_splock.unlock();   // 解锁
            return fout.is_open();
        }
        return true;
    }
    // 服务端初始化
    // port 指定服务端用于监听的端口
    bool ctcpserver::initserver(const unsigned int port, const int backlog)
    {
        if (m_listenfd > 0)
        {
            ::close(m_listenfd);
            m_listenfd = -1;
        }

        if ((m_listenfd = socket(AF_INET, SOCK_STREAM, 0)) <= 0)
            return false;

        // 忽略SIGPIPE信号，防止程序异常退出
        // 如果往已关闭的socket继续写数据，会产生SIGPIPE信号，会中断程序
        signal(SIGPIPE, SIG_IGN);

        // 解决服务器重启时，发生端口被占用的事情，使得重启的服务器可以连接上旧有端口
        int opt = 1;
        setsockopt(m_listenfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

        memset(&m_servaddr, 0, sizeof(m_servaddr));
        m_servaddr.sin_family = AF_INET;
        m_servaddr.sin_addr.s_addr = htonl(INADDR_ANY); // 任意ip地址
        m_servaddr.sin_port = htons(port);
        if (bind(m_listenfd, (struct sockaddr *)&m_servaddr, sizeof(m_servaddr)) != 0)
        {
            closelisten();
            return false;
        }

        // 将服务端设置为监听状态
        if (listen(m_listenfd, backlog) != 0)
        {
            closelisten();
            return false;
        }
        return true;
    }

    bool ctcpserver::accept()
    {
        if (m_listenfd == -1)
            return false;

        int m_socklen = sizeof(struct sockaddr_in);
        if ((m_connfd = ::accept(m_listenfd, (struct sockaddr *)&m_clientaddr, (socklen_t *)&m_socklen)) < 0)
            return false;

        return true;
    }
    void ctcpserver::closelisten()
    {
        if (m_listenfd > 0)
        {
            close(m_listenfd);
            m_listenfd = -1;
        }
        return;
    }

    // 用于从类成员 m_clientaddr 中提取并返回客户端的 IP 地址字符串。
    char *ctcpserver::getip()
    {
        return (inet_ntoa(m_clientaddr.sin_addr));
    }

    bool tcpread(const int socket, void *buffer, const int ibuflen, const int itimeout)
    {

        // struct pollfd 是 Unix/Linux 系统中用于 I/O 多路复用的核心数据结构
        // 主要与 poll() 或 ppoll() 系统调用配合使用
        // 它用于监视多个文件描述符（如套接字、管道等）的状态变化（如可读、可写、错误等）。其标准定义在 <poll.h> 头文件中：
        // struct pollfd
        //{
        //    int fd;        /* 文件描述符 */
        //    short events;  /* 要监视的事件（输入参数） */
        //    short revents; /* 实际发生的事件（输出参数） */
        //};
        // 工作流程
        // 用户初始化一个 struct pollfd 数组，为每个需监视的 fd 设置 fd 和 events。
        // 调用 poll(fds, nfds, timeout)：
        // fds : struct pollfd 数组
        // nfds : 数组长度
        // timeout : 超时时间（毫秒）
        // poll() 阻塞直到：
        // 有事件发生
        // 超时
        // 被信号中断
        // 返回后，检查每个 pollfd.revents 判断哪些文件描述符发生了事件。
        if (socket == -1)
            return false;
        if (itimeout > 0)
        {
            struct pollfd fds;
            fds.fd = socket;
            fds.events = POLLIN;
            if (poll(&fds, 1, itimeout * 1000) <= 0)
                return false;
        }
        if (itimeout == -1)
        {
            struct pollfd fds;
            fds.fd = socket;
            fds.events = POLLIN;
            if (poll(&fds, 1, 0) <= 0)
                return false;
        }
        if (readn(socket, (char *)buffer, ibuflen) == false)
            return false;
        return true;
    }

    // 从已经准备好的socket中读取数据
    // socket 已经准备好的socket连接
    // buffer 接收数据缓存区的地址
    // n 本次接收数据的字节数
    bool readn(const int socket, char *buffer, const size_t n)
    {
        int nleft = n; // 剩余需要读取的字节数
        int idx = 0;   // 已经成功读取的字节数
        int nread;     // 每次调用recv函数读到的字节数
        while (nleft > 0)
        {
            if ((nread = recv(socket, buffer + idx, nleft, 0)) <= 0)
                // ssize_t recv(int sockfd, void *buf, size_t len, int flags);
                // 参数	        说明
                // sockfd	    已连接的套接字描述符（accept() 或 connect() 返回的 fd）
                // buf	        数据缓冲区指针（接收时为写入位置，发送时为读取位置）
                // len	        缓冲区长度（字节数）
                // flags	    控制标志位（常用值：0 或位组合）
                // 返回此次接收的数据大小
                return false;
            idx = idx + nread;
            nleft = nleft - nread;
        }
        return true;
    }

    bool tcpread(const int socket, string &buffer, const int itimeout)
    {
        if (socket == -1)
            return false;
        // struct pollfd 在这里我们用于监听我们连上来的这个socket是否有数据传过来
        // struct pollfd
        // {
        //     int fd;        /* 文件描述符 */
        //     short events;  /* 要监视的事件（输入参数） */
        //     short revents; /* 实际发生的事件（输出参数） */
        // };
        if (itimeout > 0)
        {
            struct pollfd fds;
            fds.fd = socket;
            fds.events = POLLIN; // 有数据传输过来
            // 调用 poll(fds, nfds, timeout)：
            // fds : struct pollfd 数组
            // nfds : 数组长度
            // timeout : 超时时间（毫秒）
            // poll() 阻塞直到：
            // 有事件发生
            // 超时
            // 被信号中断
            if (poll(&fds, 1, itimeout * 1000) <= 0)
                return false;
        }
        if (itimeout == -1)
        {
            struct pollfd fds;
            fds.fd = socket;
            fds.events = POLLIN;
            if (poll(&fds, 1, 0) <= 0)
                return false;
        }

        int buflen = 0;
        // 先接受传过来的报头，是我们接下来要传过来的数据大小
        if (readn(socket, (char *)&buflen, 4) == false)
            return false;
        buffer.resize(buflen); //
        if (readn(socket, &buffer[0], buflen) == false)
            return false;
        return true;
    }

    bool ctcpserver::read(string &buffer, const int itimeout)
    {
        if (m_connfd == -1)
            return false;
        if (tcpread(m_connfd, buffer, itimeout) == false)
            return false;
        return true;
    }

    bool ctcpserver::read(void *buffer, const int ibuflen, const int itimeout)
    {
        if (m_connfd == -1)
            return false;
        if (tcpread(m_connfd, buffer, ibuflen, itimeout) == false)
            return false;
        return true;
    }

    // 向准备好的socket中写入数据
    // socket 已经准备好的socket连接
    // buffer 待发送数据缓冲区地址
    // n 待发送的字节数
    // 返回值 成功返回true socket不可以连接返回false
    bool writen(const int socket, const char *buffer, const size_t n)
    {
        int nleft = n; // 剩余待发送的数据
        int idx = 0;   // 已成功写入的字节数
        int nwritten;  // 每次写入的字节数
        while (nleft > 0)
        {
            if ((nwritten = send(socket, buffer + idx, nleft, 0)) <= 0)
                // ssize_t send(int sockfd, const void *buf, size_t len, int flags);
                // 参数	        说明
                // sockfd	    已连接的套接字描述符（accept() 或 connect() 返回的 fd）
                // buf	        数据缓冲区指针（接收时为写入位置，发送时为读取位置）
                // len	        缓冲区长度（字节数）
                // flags	    控制标志位（常用值：0 或位组合）
                // 返回发送的实际数据大小
                return false;
            nleft -= nwritten;
            idx += nwritten;
        }
        return true;
    }

    bool tcpwrite(const int socket, const void *buffer, const int ibuflen)
    {
        if (socket == -1)
            return false;
        if (writen(socket, (char *)buffer, ibuflen) == false)
            return false;
        return true;
    }

    bool tcpwrite(const int socket, const string &buffer)
    {
        if (socket == -1)
            return false;
        int buflen = buffer.size();
        if (writen(socket, (char *)&buflen, 4) == false) // 发送报头
            return false;
        if (writen(socket, buffer.c_str(), buflen) == false) // 发送内容
            return false;
        return true;
    }

    bool ctcpserver::write(const string &buffer)
    {
        if (m_connfd == -1)
            return false;
        return tcpwrite(m_connfd, buffer);
    }
    bool ctcpserver::write(const void *buffer, const int ibuflen)
    {
        if (m_connfd == -1)
            return false;
        return tcpwrite(m_connfd, buffer, ibuflen);
    }

    void ctcpserver::closeclient()
    {
        if (m_connfd > 0)
        {
            close(m_connfd);
            m_connfd = -1;
        }
        return;
    }
    bool ctcpclient::connect(const string &ip, const int port)
    {
        if (m_connfd != -1)
        {
            ::close(m_connfd);
            m_connfd = -1;
        }
        m_ip = ip;
        m_port = port;
        // 忽略SIGPIPE信号，防止程序异常退出。
        // 如果send到一个disconnected socket上，内核就会发出SIGPIPE信号。这个信号
        // 的缺省处理方法是终止进程，大多数时候这都不是我们期望的。我们重新定义这
        // 个信号的处理方法，大多数情况是直接屏蔽它。
        signal(SIGPIPE, SIG_IGN);
        if ((m_connfd = socket(AF_INET, SOCK_STREAM, 0)) < 0)
        {
            return false;
        }
        struct sockaddr_in servaddr;
        servaddr.sin_port = htons(m_port);
        servaddr.sin_family = AF_INET;
        struct hostent *h;
        // struct hostent {
        //      char  *h_name;       // 主机的正式规范名称 (Official name)
        //      char **h_aliases;    // 主机别名列表 (以 NULL 结尾的字符串数组)
        //      int    h_addrtype;   // 地址类型 (通常为 AF_INET 或 AF_INET6)
        //      int    h_length;     // 地址长度 (字节数，IPv4 为 4，IPv6 为 16)
        //      char **h_addr_list;  // IP 地址列表 (以 NULL 结尾的网络字节序地址数组)
        //  };
        if (!(h = gethostbyname(m_ip.c_str())))
        {
            ::close(m_connfd);
            m_connfd = -1;
            return false;
        }
        memcpy(&servaddr.sin_addr, h->h_addr, h->h_length);
        if (::connect(m_connfd, (struct sockaddr *)&servaddr, sizeof(servaddr)) != 0)
        {
            ::close(m_connfd);
            return false;
        }
        return true;
    }

    bool ctcpclient::read(string &buffer, const int itimeout)
    {
        if (m_connfd == -1)
            return false;
        if (tcpread(m_connfd, buffer, itimeout) == false)
            return false;
        return true;
    }
    bool ctcpclient::read(void *buffer, const int ibuflen, const int itimeout)
    {
        if (m_connfd == -1)
            return false;
        if (tcpread(m_connfd, buffer, ibuflen, itimeout) == false)
            return false;
        return true;
    }

    bool ctcpclient::write(const string &buffer)
    {
        // cout << m_connfd << endl;
        if (m_connfd == -1)
        {
            cout << "m_connfd=-1" << endl;
            return false;
        }
        return tcpwrite(m_connfd, buffer);
    }
    bool ctcpclient::write(const void *buffer, const int ibuflen)
    {
        if (m_connfd == -1)
            return false;
        return tcpwrite(m_connfd, (char *)buffer, ibuflen);
    }

    void ctcpclient::close()
    {
        ::close(m_connfd);
        m_connfd = -1;
    }

    ctcpclient::~ctcpclient()
    {
        close();
    }

    void closeioandsignal(bool bcloseio)
    {
        int ii = 0;
        for (ii = 0; ii < 64; ii++)
        {
            if (bcloseio == true)
                close(ii);
            signal(ii, SIG_IGN);
        }
    }

    bool csemp::init(key_t key, const unsigned int value, int kind)
    {
        if (m_mid != -1)
        {
            return false;
        }
        m_kind = kind;
        if ((m_mid = semget(key, 1, 0666)) == -1) // 尝试获取失败 检查是否存在
        {
            if (errno == ENOENT)
            {
                if ((m_mid = semget(key, 1, 0666 | IPC_CREAT | IPC_EXCL)) == -1) // IPC_CREAT代表如果信号量操作的id不存在则创建它 IPC_EXCL表示存在情况下返回-1
                {
                    if (errno == EEXIST)
                    { // 在多进程情况下 可能会由其他进程创建
                        if ((m_mid = semget(key, 1, 0666)) == -1)
                        {
                            perror("init 1 semget()");
                            return false;
                        }
                        else
                        {
                            return true;
                        }
                    }
                    else
                    {
                        perror("init 2 semget()");
                        return false;
                    }
                }
                union semun sem;
                sem.val = value;
                if (semctl(m_mid, 0, SETVAL, sem) < 0)
                {
                    perror("init semctl()");
                    return false;
                }
                return true;
            }
            else
            {
                perror("init 3 semget()");
                return false;
            }
        }
        return true;
    }

    bool csemp::wait(int value) // 将信号量的值加上value 如果信号量的值小于或等于0 则等待
    {
        if (m_mid == -1)
            return false;
        struct sembuf sem_buf;
        sem_buf.sem_num = 0;
        sem_buf.sem_op = value;
        sem_buf.sem_flg = m_kind;
        if (semop(m_mid, &sem_buf, 1) == -1)
        {
            perror("p semop()");
            return false;
        }
        return true;
    }

    bool csemp::post(int value) // 将信号量的值加上value
    {
        if (m_mid == -1)
            return false;
        struct sembuf sem_buf;
        sem_buf.sem_num = 0;
        sem_buf.sem_op = value;
        sem_buf.sem_flg = m_kind;
        if (semop(m_mid, &sem_buf, 1) == -1)
        {
            perror("V semop()");
            return false;
        }
        return true;
    }

    int csemp::getvalue()
    {
        return semctl(m_mid, 0, GETVAL);
    }
    bool csemp::destroy()
    {
        if (m_mid == -1)
            return false;

        if (semctl(m_mid, 0, IPC_RMID) == -1)
        {
            return false;
        }

        return true;
    }

    // 把当前进程的信息加入共享内存进程组中。
    bool cpactive::addpinfo(const int timeout, const string &pname, clogfile *logfile)
    {
        if (m_pos != -1)
            return true;
        if ((m_shmid = shmget((key_t)SHMKEYP, MAXNUMP * sizeof(struct st_procinfo), 0666 | IPC_CREAT)) == -1)
        {
            if (logfile != nullptr)
                logfile->write("shmget(%d)failed\n", SHMKEYP);
            return false;
        }

        if ((m_shm = (struct st_procinfo *)shmat(m_shmid, 0, 0)) == (void *)-1)
        {
            if (logfile != nullptr)
                logfile->write("shmat(%d)failed\n", m_shmid);
            return false;
        }
        struct st_procinfo procinfo(getpid(), pname.c_str(), timeout, time(0));
        for (int i = 0; i < MAXNUMP; i++)
        {
            if (m_shm[i].pid == procinfo.pid)
            {
                m_pos = i;
                break;
            }
        }
        csemp mutex;
        if (mutex.init(SEMKEYP) == false)
        {
            if (logfile != nullptr)
                logfile->write("mutex.init()failed\n");
            cout << "mutex.init()failed" << endl;
            return false;
        }
        mutex.wait();
        if (m_pos == -1)
        {
            for (int i = 0; i < MAXNUMP; i++)
            {
                if (m_shm[i].pid == 0)
                {
                    m_pos = i;
                    break;
                }
            }
        }
        if (m_pos == -1)
        {
            if (logfile != nullptr)
                logfile->write("共享内存空间不足\n");
            cout << "共享内存空间不足" << endl;
            mutex.post();
            return false;
        }
        // 把当前进程的心跳信息存入共享内存的进程组中。
        memcpy(m_shm + m_pos, &procinfo, sizeof(struct st_procinfo));
        mutex.post();
        return true;
    }

    // 更新共享内存进程组中当前进程的心跳时间。
    bool cpactive::uptatime()
    {
        if (m_pos == -1)
            return false;
        m_shm[m_pos].atime = time(0);
        return true;
    }

    cpactive::~cpactive()
    {
        // 把当前进程从共享内存的进程组中移去。
        if (m_pos != -1)
            memset(m_shm + m_pos, 0, sizeof(struct st_procinfo));

        // 把共享内存从当前进程中分离。
        if (m_shm != 0)
            shmdt(m_shm);
    }

    bool cofile::is_open()
    {
        return fout.is_open();
    }
}