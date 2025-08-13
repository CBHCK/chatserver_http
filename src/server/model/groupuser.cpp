#include "groupuser.hpp"
#include "db.h"
#include <vector>
void GroupUser::queryIdName(int userid, vector<string> &groupname, vector<int> &groupid, vector<int> &cntmember)
{
    // 1.组装sql语句

    MySQL mysql;
    if (!mysql.connect())
        return; // 数据库连接失败

    // 联合查询SQL：通过userid关联groupuser和allgroup，获取groupid和groupname
    char sql[1024] = {0};
    snprintf(sql, sizeof(sql),
             "SELECT gu.groupid, ag.groupname, COUNT(gu2.userid) as member_count "
             "FROM groupuser gu "
             "INNER JOIN allgroup ag ON gu.groupid = ag.id "         // 关联群组信息
             "INNER JOIN groupuser gu2 ON gu.groupid = gu2.groupid " // 关联同群的所有用户
             "WHERE gu.userid = %d "                                 // 筛选目标用户
             "GROUP BY gu.groupid, ag.groupname",                    // 按群组分组统计
             userid);

    MYSQL_RES *res = mysql.query(sql);
    if (res != nullptr)
    {
        MYSQL_ROW row;
        while ((row = mysql_fetch_row(res)) != nullptr)
        {
            groupid.emplace_back(atoi(row[0]));
            groupname.emplace_back(row[1]);
            cntmember.emplace_back(atoi(row[2]));
        }
        mysql_free_result(res);
    }
}