#include "groupmessagemodel.hpp"
#include "db.h"
#include <iostream>

// 查询群组的离线消息和时间 发送消息用户的名字和id
vector<vector<string>> GroupMessageModel ::querymessage(int groupid)
{
    char sql[1024] = {0};
    sprintf(sql, "select gm.message,gm.time,u.name,gm.fromid from groupmessage gm "
                 "INNER JOIN user u ON gm.fromid = u.id where groupid = %d",
            groupid);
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
                if (mysql_num_fields(res) >= 4)
                {
                    vector<string> msg; // 单条消息：[message, time,name,fromid]
                    // 检查 row 不为空且至少有 4 个字段（避免越界）
                    if (row[0] != nullptr)
                        msg.push_back(row[0]); // message
                    else
                        msg.push_back(""); // 处理 NULL 情况
                    if (row[1] != nullptr)
                        msg.push_back(row[1]); // time
                    else
                        msg.push_back(""); // 处理 NULL 情况
                    if (row[2] != nullptr)
                        msg.push_back(row[2]); // time
                    else
                        msg.push_back(""); // 处理 NULL 情况
                    if (row[3] != nullptr)
                        msg.push_back(row[3]); // time
                    else
                        msg.push_back(""); // 处理 NULL 情况
                    vec.push_back(msg);    // 将单条消息添加到结果中
                }
                else
                    cout << "字段不足" << endl;
            }
            mysql_free_result(res);
            return vec;
        }
        else
            return vec;
    }
    return vec;
}

// 用来记录群组的离线消息的个数
vector<int> GroupMessageModel ::querygroupid(int groupid)
{
    // 1.组装sql语句
    char sql[1024] = {0};
    sprintf(sql, "select fromid from groupmessage where groupid = %d", groupid);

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
void GroupMessageModel ::insertmessage(int groupid, string msg, int fromid, string time)
{
    // 1.组装sql语句
    char sql[1024] = {0};
    sprintf(sql, "insert into groupmessage values(%d, '%s',%d,'%s')", groupid, msg.c_str(), fromid, time.c_str());

    MySQL mysql;
    if (mysql.connect())
    {
        mysql.update(sql);
    }
}
// 删除查询群组的离线消息
void GroupMessageModel ::removemessage(int groupid)
{
}