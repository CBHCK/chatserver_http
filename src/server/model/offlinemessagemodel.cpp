#include "offlinemessagemodel.hpp"
#include "db.h"
#include <regex> // 用于正则表达式
#include<iostream>
#include <string>
using namespace std;
// 存储用户的离线消息
/*
time在offlinemessage中为DATETIME类型，time参数必须符合MySQL的时间字符串格式，例如：
    YYYY-MM-DD HH:MM:SS（推荐，如"2025-08-03 13:30:00"）；
    YYYYMMDDHHMMSS（无分隔符，如"20250803133000"）。
*/
string convertISOToMySQL_regex(const string &isoTime)
{
    regex isoRegex(R"((\d{4})-(\d{2})-(\d{2})T(\d{2}):(\d{2}):(\d{2})(?:\.\d{3})?Z?)");
    smatch matches;

    if (regex_match(isoTime, matches, isoRegex))
    {
        return matches[1].str() + "-" + matches[2].str() + "-" + matches[3].str() +
               " " + matches[4].str() + ":" + matches[5].str() + ":" + matches[6].str();
    }

    // 转换失败，返回当前时间
    // time_t now = time(0);
    // char buffer[20];
    // strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", localtime(&now));
    // return string(buffer);
}

void OfflineMsgModel::insert(int userid, string msg, int fromid, string time)
{
    // 转换ISO时间格式为MySQL datetime格式
    //string mysqlTime = convertISOToMySQL_regex(time);
    // 1.组装sql语句
    char sql[1024] = {0};
    // sprintf(sql, "insert into offlinemessage values(%d, '%s',%d,'%s')", userid, msg.c_str(),fromid,mysqlTime.c_str());
    sprintf(sql, "insert into offlinemessage values(%d, '%s',%d,'%s')", userid, msg.c_str(), fromid, time.c_str());

    MySQL mysql;
    if (mysql.connect())
    {
        mysql.update(sql);
    }
    cout<<"onechat 写入offlinemessage更新成功"<<endl;
}

// 删除用户的离线消息
void OfflineMsgModel::remove(int userid)
{
    // 1.组装sql语句
    char sql[1024] = {0};
    sprintf(sql, "delete from offlinemessage where userid=%d", userid);

    MySQL mysql;
    if (mysql.connect())
    {
        mysql.update(sql);
    }
}

void OfflineMsgModel::removemessage(int userid, int fromid)
{
    // 1.组装sql语句
    char sql[1024] = {0};
    sprintf(sql, "delete from offlinemessage where userid=%d && fromid=%d", userid, fromid);

    MySQL mysql;
    if (mysql.connect())
    {
        mysql.update(sql);
    }
}
// 查询用户的离线消息
vector<string> OfflineMsgModel::query(int userid)
{
    // 1.组装sql语句
    char sql[1024] = {0};
    sprintf(sql, "select message from offlinemessage where userid = %d", userid);

    vector<string> vec;
    MySQL mysql;
    if (mysql.connect())
    {
        MYSQL_RES *res = mysql.query(sql);
        if (res != nullptr)
        {
            // 把userid用户的所有离线消息放入vec中返回
            MYSQL_ROW row;
            while ((row = mysql_fetch_row(res)) != nullptr)
            {
                vec.push_back(row[0]);
            }
            mysql_free_result(res);
            return vec;
        }
    }
    return vec;
}

vector<int> OfflineMsgModel::queryfromid(int toid)
{
    // 1.组装sql语句
    char sql[1024] = {0};
    sprintf(sql, "select fromid from offlinemessage where userid = %d", toid);

    vector<int> vec;
    MySQL mysql;
    if (mysql.connect())
    {
        MYSQL_RES *res = mysql.query(sql);
        if (res != nullptr)
        {
            // 把userid用户的所有离线消息的好友id中返回
            MYSQL_ROW row;
            while ((row = mysql_fetch_row(res)) != nullptr)
            {
                vec.push_back(atoi(row[0]));
            }
            mysql_free_result(res);
            return vec;
        }
        else
            return vec;
    }
    return vec;
}
// 查询来自fromid用户发给userid的离线消息和时间
vector<vector<string>> OfflineMsgModel::querymessage(int userid, int fromid)
{
    // 1.组装sql语句
    char sql[1024] = {0};
    sprintf(sql, "select message,time from offlinemessage where userid = %d and fromid=%d", userid, fromid);

    vector<vector<string>> vec;
    MySQL mysql;
    if (mysql.connect())
    {
        MYSQL_RES *res = mysql.query(sql);
        if (res != nullptr)
        {
            // 把userid用户的所有离线消息放入vec中返回
            MYSQL_ROW row;
            while ((row = mysql_fetch_row(res)) != nullptr)
            {
                if (mysql_num_fields(res) >= 2)
                {
                    vector<string> msg; // 单条消息：[message, time]
                    // 检查 row 不为空且至少有 2 个字段（避免越界）
                    if (row[0] != nullptr)
                        msg.push_back(row[0]); // message
                    else
                        msg.push_back(""); // 处理 NULL 情况
                    if (row[1] != nullptr)
                        msg.push_back(row[1]); // time
                    else
                        msg.push_back(""); // 处理 NULL 情况
                    vec.push_back(msg);    // 将单条消息添加到结果中
                }
                else
                cout<<"字段不足"<<endl;
            }
            mysql_free_result(res);
            return vec;
        }
        else
            return vec;
    }
    return vec;
}
