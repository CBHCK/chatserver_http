#ifndef GROUPUSER_H
#define GROUPUSER_H

#include "user.hpp"
#include<vector>
// 群组用户，多了一个role角色信息，从User类直接继承，复用User的其它信息
class GroupUser : public User
{
public:
    void setRole(string role) { this->role = role; }
    //查询用户id 所在群组id和name
    void queryIdName(int userid, vector<string> &groupname, vector<int> &groupid,vector<int>&cntmember);
    string getRole() { return this->role; }

private:
    string role;
};

#endif