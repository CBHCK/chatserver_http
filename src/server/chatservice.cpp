#include "chatservice.hpp"
#include "public.hpp"
#include <muduo/base/Logging.h>
#include <vector>
using namespace std;
using namespace muduo;
using namespace std::placeholders;
// 获取单例对象的接口函数
ChatService *ChatService::instance()
{
    static ChatService service;
    return &service;
}

// 注册消息以及对应的Handler回调操作
ChatService::ChatService()
{

    // 用户基本业务管理相关事件处理回调注册
    _msgHandlerMap.insert({LOGIN_MSG, std::bind(&ChatService::login, this, _1, _2, _3, _4)});
    _msgHandlerMap.insert({LOGINOUT_MSG, std::bind(&ChatService::loginout, this, _1, _2, _3, _4)});
    _msgHandlerMap.insert({REG_MSG, std::bind(&ChatService::reg, this, _1, _2, _3, _4)});
    _msgHandlerMap.insert({ONE_CHAT_MSG, std::bind(&ChatService::oneChat, this, _1, _2, _3, _4)});
    _msgHandlerMap.insert({GET_MEG_STATUS, std::bind(&ChatService::getmessagestatus, this, _1, _2, _3, _4)});
    _msgHandlerMap.insert({GET_MEG, std::bind(&ChatService::getmessage, this, _1, _2, _3, _4)});

    _msgHandlerMap.insert({ADD_FRIEND_MSG, std::bind(&ChatService::addFriend, this, _1, _2, _3, _4)});

    // // 群组业务管理相关事件处理回调注册
    _msgHandlerMap.insert({CREATE_GROUP_MSG, std::bind(&ChatService::createGroup, this, _1, _2, _3, _4)});
    _msgHandlerMap.insert({GET_GROUP, std::bind(&ChatService::GetGroup, this, _1, _2, _3, _4)});
    _msgHandlerMap.insert({GET_GROUP_MEG_STATUS, std::bind(&ChatService::getGroupmessagestatus, this, _1, _2, _3, _4)});
    _msgHandlerMap.insert({SEND_GROUP_MEG, std::bind(&ChatService::sendGroupmessage, this, _1, _2, _3, _4)});
    _msgHandlerMap.insert({GET_GROUP_MEG, std::bind(&ChatService::getGroupmessage, this, _1, _2, _3, _4)});
    // _msgHandlerMap.insert({ADD_GROUP_MSG, std::bind(&ChatService::addGroup, this, _1, _2, _3)});
    // _msgHandlerMap.insert({GROUP_CHAT_MSG, std::bind(&ChatService::groupChat, this, _1, _2, _3)});

    // // 连接redis服务器
    // if (_redis.connect())
    // {
    //     // 设置上报消息的回调
    //     _redis.init_notify_handler(std::bind(&ChatService::handleRedisSubscribeMessage, this, _1, _2));
    // }
}

// 服务器异常，业务重置方法
void ChatService::reset()
{
    // 把online状态的用户，设置成offline
    _userModel.resetState();
}

// 获取消息对应的处理器
MsgHandler ChatService::getHandler(int msgid)
{
    // 记录错误日志，msgid没有对应的事件处理回调
    auto it = _msgHandlerMap.find(msgid);
    if (it == _msgHandlerMap.end())
    {
        // 返回一个默认的处理器，空操作
        return [=](const TcpConnectionPtr &conn, json &js, Timestamp time, HttpResponse *resp)
        {
            LOG_ERROR << "msgid:" << msgid << " can not find handler!";
        };
    }
    else
    {
        return _msgHandlerMap[msgid];
    }
}

// 处理登录业务  id  pwd   pwd
void ChatService::login(const TcpConnectionPtr &conn, json &js, Timestamp time, HttpResponse *resp)
{
    LOG_INFO << "running login service";
    int id = js["id"].get<int>();
    string pwd = js["password"];

    User user = _userModel.query(id);
    if (user.getId() == id && user.getPwd() == pwd)
    {
        if (user.getState() == "online")
        {
            LOG_INFO << "running login service:online";
            // 该用户已经登录，不允许重复登录
            resp->setStatusCode(HttpResponse::k400BadRequest);
            json jsresp;
            jsresp["message"] = "this account is using, input another!";
            resp->setContentType("application/json");
            resp->setBody(jsresp.dump());
        }
        else
        {
            LOG_INFO << "running login service:offline";
            // 登录成功，记录用户连接信息
            {
                lock_guard<mutex> lock(_connMutex);
                _userConnMap.insert({id, conn});
            }
            resp->setStatusCode(HttpResponse::k200Ok);
            json jsresp;
            jsresp["message"] = "login success!";
            jsresp["id"] = id;
            jsresp["name"] = user.getName();
            resp->setContentType("application/json");
            resp->setBody(jsresp.dump());

            // // id用户登录成功后，向redis订阅channel(id)
            // _redis.subscribe(id);

            // 登录成功，更新用户状态信息 state offline=>online
            LOG_INFO << "更新用户状态信息 state offline=>online";
            user.setState("online");
            _userModel.updateState(user);
            LOG_INFO << "更新用户状态信息成功";
            // json response;
            // response["msgid"] = LOGIN_MSG_ACK;
            // response["errno"] = 0;
            // response["id"] = user.getId();
            // response["name"] = user.getName();
            // // 查询该用户是否有离线消息
            // vector<string> vec = _offlineMsgModel.query(id);
            // if (!vec.empty())
            // {
            //     response["offlinemsg"] = vec;
            //     // 读取该用户的离线消息后，把该用户的所有离线消息删除掉
            //     _offlineMsgModel.remove(id);
            // }

            // // 查询用户的群组信息
            // vector<Group> groupuserVec = _groupModel.queryGroups(id);
            // if (!groupuserVec.empty())
            // {
            //     // group:[{groupid:[xxx, xxx, xxx, xxx]}]
            //     vector<string> groupV;
            //     for (Group &group : groupuserVec)
            //     {
            //         json grpjson;
            //         grpjson["id"] = group.getId();
            //         grpjson["groupname"] = group.getName();
            //         grpjson["groupdesc"] = group.getDesc();
            //         vector<string> userV;
            //         for (GroupUser &user : group.getUsers())
            //         {
            //             json js;
            //             js["id"] = user.getId();
            //             js["name"] = user.getName();
            //             js["state"] = user.getState();
            //             js["role"] = user.getRole();
            //             userV.push_back(js.dump());
            //         }
            //         grpjson["users"] = userV;
            //         groupV.push_back(grpjson.dump());
            //     }

            //     response["groups"] = groupV;
            // }
        }
    }
    else
    {
        LOG_INFO << "running login service:no user";
        // 该用户不存在，用户存在但是密码错误，登录失败
        resp->setStatusCode(HttpResponse::k400BadRequest);
        json jsresp;
        jsresp["message"] = "id or password is invalid!";
        resp->setContentType("application/json");
        resp->setBody(jsresp.dump());
    }
}

// 处理注册业务  name  password
void ChatService::reg(const TcpConnectionPtr &conn, json &js, Timestamp time, HttpResponse *resp)
{
    LOG_INFO << "running register service";
    string name = js["name"];
    string pwd = js["password"];

    User user;
    user.setName(name);
    user.setPwd(pwd);
    bool state = _userModel.insert(user);
    if (state)
    {
        // 注册成功
        resp->setStatusCode(HttpResponse::k200Ok);
        json jsresp;
        jsresp["message"] = "注册成功!";
        jsresp["id"] = user.getId();
        resp->setContentType("application/json");
        resp->setBody(jsresp.dump());
    }
    else
    {
        // 注册失败
        resp->setStatusCode(HttpResponse::k400BadRequest);
        json jsresp;
        jsresp["message"] = "用户名重复或者密码为空";
        resp->setContentType("application/json");
        resp->setBody(jsresp.dump());
    }
}

// 处理注销业务
void ChatService::loginout(const TcpConnectionPtr &conn, json &js, Timestamp time, HttpResponse *resp)
{
    int userid = js["id"].get<int>();

    {
        lock_guard<mutex> lock(_connMutex);
        auto it = _userConnMap.find(userid);
        if (it != _userConnMap.end())
        {
            _userConnMap.erase(it);
        }
    }

    // 用户注销，相当于就是下线，在redis中取消订阅通道
    //_redis.unsubscribe(userid);

    // 更新用户的状态信息
    User user(userid, "", "", "offline");
    _userModel.updateState(user);
    resp->setStatusCode(HttpResponse::k200Ok);
    json jsresp;
    jsresp["message"] = "退出登录成功!";
    resp->setContentType("application/json");
    resp->setBody(jsresp.dump());
}

// 处理客户端异常退出
void ChatService::clientCloseException(const TcpConnectionPtr &conn)
{
    User user;
    {
        lock_guard<mutex> lock(_connMutex);
        for (auto it = _userConnMap.begin(); it != _userConnMap.end(); ++it)
        {
            if (it->second == conn)
            {
                // 从map表删除用户的链接信息
                user.setId(it->first);
                _userConnMap.erase(it);
                break;
            }
        }
    }

    // // 用户注销，相当于就是下线，在redis中取消订阅通道
    // _redis.unsubscribe(user.getId());

    // 更新用户的状态信息
    if (user.getId() != -1)
    {
        user.setState("offline");
        _userModel.updateState(user);
    }
}

// 一对一聊天业务
/*json应该包含以下信息
| toid    | int(11)      | NO   |     | NULL              |       |
| message | varchar(500) | NO   |     | NULL              |       |
| fromid  | int(11)      | NO   |     | NULL              |       |
| time    | datetime     | NO   |     | CURRENT_TIMESTAMP |       |
msgid:6
*/
void ChatService::oneChat(const TcpConnectionPtr &conn, json &js, Timestamp time, HttpResponse *resp)
{
    int toid = js["toid"].get<int>();
    int fromid = js["fromid"].get<int>();
    // http是请求响应模式 服务器没办法主动推送，因此所有的消息都被写入offlinemessage，即使用户此时在线
    // 用户chatmain界面可以以1s为单位轮询offlinemessage，如果有消息 那么显示在用户界面
    //  {
    //      lock_guard<mutex> lock(_connMutex);
    //      auto it = _userConnMap.find(toid);
    //      if (it != _userConnMap.end())
    //      {
    //          // toid在线，转发消息   服务器主动推送消息给toid用户
    //          it->second->send(js.dump());
    //          return;
    //      }
    //  }

    // redis查询toid是否在线，不在本机的情况
    // User user = _userModel.query(toid);
    // if (user.getState() == "online")
    // {
    //     _redis.publish(toid, js.dump());
    //     return;
    // }

    _offlineMsgModel.insert(toid, js["message"], fromid, js["time"]);
    LOG_INFO << "成功添加离线消息";
}

/*
json的内容
toid: currentUser.id,
msgid: 11
返回的response应该包括
json["data"]={[fromid]}
注意json["data"]应该是个json arraylist
如果有一个好友给当前用户发送了多条消息，那么将会传输n个好友id
前端通过计数好友id的个数确定未读消息的个数
*/
void ChatService::getmessagestatus(const TcpConnectionPtr &conn, json &js, Timestamp time, HttpResponse *resp)
{
    int toid = js["toid"].get<int>();
    // 查询该用户的好友信息并返回
    vector<int> userVec = _offlineMsgModel.queryfromid(toid);
    json jsresp;
    // 初始化一个JSON数组，用于存储好友对象（对象数组）
    json friendsArray = json::array(); // 关键：用JSON数组替代字符串数组
    if (!userVec.empty())
    {
        for (int &user : userVec)
        {
            json js;
            js["fromid"] = user;
            friendsArray.push_back(js);
        }
    }
    jsresp["data"] = friendsArray;
    resp->setContentType("application/json");
    LOG_INFO << "根据toid查询出：" << jsresp.dump();
    resp->setBody(jsresp.dump());
}

/*
json的内容
fromid:currentSelectedFriend.id，
toid: currentUser.id,
msgid: 12
返回的response应该包括
json["data"]={[fromid]}
注意json["data"]应该是个json arraylist
并且针对已读的消息需要删除
*/
void ChatService::getmessage(const TcpConnectionPtr &conn, json &js, Timestamp time, HttpResponse *resp)
{
    LOG_INFO << "执行ChatService:: getmessage";
    int toid = js["toid"].get<int>();
    int fromid = js["fromid"].get<int>();
    OfflineMsgModel _offlineMsgModel;
    // 查询发送给用户的信息和时间并返回
    vector<vector<string>> userVec = _offlineMsgModel.querymessage(toid, fromid);
    json jsresp;
    // 初始化一个JSON数组，用于存储好友对象（对象数组）
    json friendsArray = json::array(); // 关键：用JSON数组替代字符串数组
    if (!userVec.empty())
    {
        for (auto &msg : userVec)
        {
            json js;
            js["message"] = msg[0];
            js["time"] = msg[1];
            js["fromid"] = fromid;
            friendsArray.push_back(js);
        }
    }
    jsresp["data"] = friendsArray;
    resp->setContentType("application/json");
    LOG_INFO << "根据toid查询出：" << jsresp.dump();
    resp->setBody(jsresp.dump());

    // 对于已经读到的消息 需要删除
    _offlineMsgModel.removemessage(toid, fromid);
}
// 添加好友业务 msgid id friendid
void ChatService::addFriend(const TcpConnectionPtr &conn, json &js, Timestamp time, HttpResponse *resp)
{
    int userid = js["id"].get<int>();
    int friendid = js["friendid"].get<int>();

    // 存储好友信息
    _friendModel.insert(userid, friendid);
}

// 创建群组业务
void ChatService::createGroup(const TcpConnectionPtr &conn, json &js, Timestamp time, HttpResponse *resp)
{
    int creatorId = js["creatorId"].get<int>();
    string groupName = js["groupName"];
    string groupDescription = js["groupDescription"];
    // 手动解析memberIds数组
    vector<int> memberIds;
    if (js.contains("memberIds") && js["memberIds"].is_array())
    {
        for (const auto &id : js["memberIds"])
        {
            if (id.is_number_integer())
            {
                memberIds.push_back(id.get<int>());
            }
        }
    }
    // 存储新创建的群组信息 注意这个id是组id 不是创建者id
    // 在调用bool GroupModel::createGroup(Group &group)的时候会自动赋值
    Group group(-1, groupName, groupDescription);
    if (_groupModel.createGroup(group))
    {
        // 存储群组创建人信息
        _groupModel.addGroup(creatorId, group.getId(), "creator");
        // 存储群组成员信息
        _groupModel.SetMemberRole(memberIds, group.getId(), "normal");

        // for(int & member:memberIds)
        // {
        //     GroupUser memb;
        //     memb.setId(member);
        // }
    }
}

// 查找用户所在的群组id 查找groupuser表
// 返回群组id 群组名
void ChatService::GetGroup(const TcpConnectionPtr &conn, json &js, Timestamp time, HttpResponse *resp)
{
    json jsresp;
    int userid = js["userid"].get<int>();
    vector<string> groupname;
    vector<int> groupid;
    vector<int> cntmember;
    _groupuser.queryIdName(userid, groupname, groupid, cntmember);
    json groupArray = json::array(); // 关键：用JSON数组替代字符串数组
    int n = groupname.size();
    for (int i = 0; i < n; i++)
    {
        json js;
        js["name"] = groupname[i];
        js["id"] = groupid[i];
        js["memberCount"] = cntmember[i];
        groupArray.emplace_back(js);
    }
    LOG_INFO << "用户的群组列表有：" << n << "个";
    jsresp["data"] = groupArray;
    resp->setContentType("application/json");
    resp->setBody(jsresp.dump());
}

void ChatService::getGroupmessagestatus(const TcpConnectionPtr &conn, json &js, Timestamp time, HttpResponse *resp)
{
    int userid = js["userid"].get<int>();
    vector<int> groupids = js["groupids"];
    json jsresp;
    // 初始化一个JSON数组，用于存储好友对象（对象数组）
    json friendsArray = json::array(); // 关键：用JSON数组替代字符串数组
    for (auto &groupid : groupids)
    {
        // 查询该用户的群组信息并返回
        vector<int> userVec = _groupmessageModel.querygroupid(groupid);
        {
            if (!userVec.empty())
            {
                for (int &user : userVec)
                {
                    json js;
                    js["fromid"] = user;
                    js["groupid"] = groupid;
                    friendsArray.push_back(js);
                }
            }
        }
    }
    jsresp["data"] = friendsArray;
    resp->setContentType("application/json");
    LOG_INFO << "根据groupid查询出：" << jsresp.dump();
    resp->setBody(jsresp.dump());
}

/*前端传回来的json格式
groupid: currentSelectedGroup.id,
message: content,
fromid: currentUser.id,
time: formatDateTime(new Date()),
msgid: 16 // 假设msgid 16是发送群组消息
*/
void ChatService::sendGroupmessage(const TcpConnectionPtr &conn, json &js, Timestamp time, HttpResponse *resp)
{
    int groupid = js["groupid"].get<int>();
    int fromid = js["fromid"].get<int>();
    string msg = js["message"];
    _groupmessageModel.insertmessage(groupid, msg, fromid, js["time"]);
}
/*json前端传过来的
groupid: currentSelectedGroup.id,
userid: currentUser.id,
msgid: 15 // 假设msgid 15是获取群组消息
要传回前端的
message
time
name（发送者的名字）
fromid
*/
void ChatService::getGroupmessage(const TcpConnectionPtr &conn, json &js, Timestamp time, HttpResponse *resp)
{
    int groupid = js["groupid"].get<int>();
    vector<vector<string>> vec;
    vec = _groupmessageModel.querymessage(groupid);
    json jsresp;
    json msgarray = json::array();
    if (!vec.empty())
    {
        for (auto &msg : vec)
        {
            json js;
            js["message"] = msg[0];
            js["time"] = msg[1];
            js["senderName"] = msg[2];
            js["fromid"] = msg[3];
            msgarray.push_back(js);
        }
    }
    jsresp["data"] = msgarray;
    resp->setContentType("application/json");
    LOG_INFO << "根据groupid查询出：" << jsresp.dump();
    resp->setBody(jsresp.dump());
    // 为了缓解数据库压力以及前端更好的进行消息渲染，对于已经读取的信息应该删除
    // 但是一对一聊天和群组聊天不一样，一对一聊天的消息可以直接删除，但是群组的消息需要全部人已读再删除
    // 那么就需要额外的逻辑来判断一条消息是否被所有群员全部已读，为了简化开发，这里不做删除
}
// 加入群组业务
void ChatService::addGroup(const TcpConnectionPtr &conn, json &js, Timestamp time)
{
    int userid = js["id"].get<int>();
    int groupid = js["groupid"].get<int>();
    _groupModel.addGroup(userid, groupid, "normal");
}

// 群组聊天业务
void ChatService::groupChat(const TcpConnectionPtr &conn, json &js, Timestamp time)
{
    int userid = js["id"].get<int>();
    int groupid = js["groupid"].get<int>();
    vector<int> useridVec = _groupModel.queryGroupUsers(userid, groupid);

    lock_guard<mutex> lock(_connMutex);
    for (int id : useridVec)
    {
        auto it = _userConnMap.find(id);
        if (it != _userConnMap.end())
        {
            // 转发群消息
            it->second->send(js.dump());
        }
        else
        {
            // 查询toid是否在线
            User user = _userModel.query(id);
            if (user.getState() == "online")
            {
                _redis.publish(id, js.dump());
            }
            else
            {
                // 存储离线群消息
                //_offlineMsgModel.insert(id, js.dump());
            }
        }
    }
}

// 从redis消息队列中获取订阅的消息
void ChatService::handleRedisSubscribeMessage(int userid, string msg)
{
    lock_guard<mutex> lock(_connMutex);
    auto it = _userConnMap.find(userid);
    if (it != _userConnMap.end())
    {
        it->second->send(msg);
        return;
    }

    // 存储该用户的离线消息
    //_offlineMsgModel.insert(userid, msg);
}