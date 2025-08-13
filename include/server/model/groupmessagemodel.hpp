#ifndef GROUPMESSAGEMEDEL_H
#define GROUPMESSAGEMEDEL_H

#include<vector>
#include<string>

using namespace std;
class GroupMessageModel
{
private:
    /* data */
public:

    // 查询群组的离线消息和时间 用户名
    vector<vector<string>> querymessage(int groupid);
    // 插入聊天消息
    void insertmessage(int groupid,string msg,int fromid, string time);
    //用来记录群组的离线消息的个数
    vector<int> querygroupid(int groupid);
    // 删除查询群组的离线消息
    void removemessage(int groupid);
};









#endif