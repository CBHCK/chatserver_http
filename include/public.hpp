#ifndef PUBLIC_H
#define PUBLIC_H

/*
server和client的公共文件
*/
enum EnMsgType
{
    LOGIN_MSG = 1, // 登录消息
    LOGIN_MSG_ACK, // 登录响应消息
    LOGINOUT_MSG, // 注销消息
    REG_MSG, // 注册消息
    REG_MSG_ACK, // 注册响应消息
    ONE_CHAT_MSG, // 聊天消息
    ADD_FRIEND_MSG, // 添加好友消息

    CREATE_GROUP_MSG, // 创建群组
    ADD_GROUP_MSG, // 加入群组
    GROUP_CHAT_MSG, // 群聊天
    GET_MEG_STATUS, //获取所有好友是否有消息处理句柄
    GET_MEG,//获取选中好友的未读消息的处理句柄
    GET_GROUP,//获取群组列表
    GET_GROUP_MEG_STATUS, //获取所有群组是否有消息处理句柄
    GET_GROUP_MEG,//获取选中群组的未读消息的处理句柄
    SEND_GROUP_MEG//发送群组消息
};

#endif