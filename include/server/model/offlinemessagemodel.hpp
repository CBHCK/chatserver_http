#ifndef OFFLINEMESSAGEMODEL_H
#define OFFLINEMESSAGEMODEL_H

#include <string>
#include <vector>
using namespace std;

// 提供离线消息表的操作接口方法
class OfflineMsgModel
{
public:
    // 存储用户的离线消息
    void insert(int userid, string msg,int fromid,string time);

    // 删除用户的离线消息
    void remove(int userid);

    // 查询用户的离线消息
    vector<string> query(int userid);
    //查询用户的离线消息的好友id
    vector<int> queryfromid(int toid);
    // 查询来自fromid用户发给userid的离线消息和时间
    vector<vector<string>> querymessage(int userid,int fromid);
    // 删除查询用户的离线消息
    void removemessage(int userid,int fromid);
};

#endif