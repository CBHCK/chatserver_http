#include "util.hpp"
#include "json.hpp"
#include "chatservice.hpp"
#include <muduo/net/http/HttpResponse.h>
#include <muduo/net/http/HttpRequest.h>
#include <muduo/base/Logging.h>
#include "public.hpp"
#include "friendmodel.hpp"
// 读取文件的辅助函数
std::string readFile(const std::string &path)
{
    // 1. 创建文件输入流对象
    std::ifstream file;

    // 2. 使用异常处理模式（可选但推荐）
    file.exceptions(std::ifstream::failbit | std::ifstream::badbit);

    try
    {
        // 3. 打开文件（二进制模式，保留所有字符）
        file.open(path, std::ios::binary);

        // 4. 检查文件是否成功打开
        if (!file.is_open())
        {
            throw std::runtime_error("无法打开文件: " + path);
        }

        // 5. 获取文件大小（优化内存分配）
        file.seekg(0, std::ios::end);
        const std::streamsize size = file.tellg();
        file.seekg(0, std::ios::beg);

        // 6. 检查文件是否为空
        if (size <= 0)
        {
            return "";
        }

        // 7. 预分配内存的字符串（提高性能）
        std::string content;
        content.resize(static_cast<size_t>(size));

        // 8. 一次性读取整个文件（最高效的方式）
        file.read(&content[0], size);

        // 9. 检查是否读取了全部内容
        if (file.gcount() != size)
        {
            throw std::runtime_error("读取文件不完整: " + path);
        }

        return content;
    }
    // 10. 异常处理
    catch (const std::exception &e)
    {
// 记录详细的错误信息
#if defined(_WIN32)
        // Windows 特有的错误处理
        DWORD error = GetLastError();
        std::cerr << "文件读取错误 [" << path << "]: "
                  << e.what() << " (Windows error: " << error << ")" << std::endl;
#else
        // Linux/macOS 错误处理
        std::error_code ec(errno, std::generic_category());
        std::cerr << "文件读取错误 [" << path << "]: "
                  << e.what() << " (" << ec.message() << ")" << std::endl;
#endif

        return ""; // 返回空字符串表示读取失败
    }
}

void sample(const HttpRequest &req, HttpResponse *resp)
{
    // httpCallback_真正执行的东西
    bool benchmark = false;
    std::cout << "Headers " << req.methodString() << " " << req.path() << std::endl;
    if (!benchmark)
    {
        const std::map<string, string> &headers = req.headers();
        for (const auto &header : headers)
        {
            std::cout << header.first << ": " << header.second << std::endl;
        }
    }

    if (req.path() == "/")
    {
        resp->setStatusCode(HttpResponse::k200Ok);
        resp->setStatusMessage("OK");
        resp->setContentType("text/html");
        resp->addHeader("Server", "Muduo");
        string now = Timestamp::now().toFormattedString();
        resp->setBody("<html><head><title>This is title</title></head>"
                      "<body><h1>Hello</h1>Now is " +
                      now +
                      "</body></html>");
    }

    else if (req.path() == "/hello")
    {
        resp->setStatusCode(HttpResponse::k200Ok);
        resp->setStatusMessage("OK");
        resp->setContentType("text/plain");
        resp->addHeader("Server", "Muduo");
        resp->setBody("hello, world!\n");
    }
    else
    {
        resp->setStatusCode(HttpResponse::k404NotFound);
        resp->setStatusMessage("Not Found");
        resp->setCloseConnection(true);
    }
}

void HandleRequest(const HttpRequest &req, HttpResponse *resp, Timestamp receiveTime, const TcpConnectionPtr &conn)
{
    if (req.path() == "/login.html")
    {
        LOG_INFO << "get:login.html";
        resp->setStatusCode(HttpResponse::k200Ok);
        resp->setStatusMessage("OK");
        resp->setContentType("text/html");
        resp->addHeader("Server", "Muduo");
        string filePath = "/home/wen/桌面/chatserver-master/src/server/resource/login.html";
        resp->setBody(readFile(filePath));
        if (req.method() == HttpRequest::kPost)
        {
            // post之后主动关闭链接
            resp->setCloseConnection(true);
            LOG_INFO << "post:login.html";
            cout << req.query() << endl;
            json js = json::parse(req.query());
            auto msgHandler = ChatService::instance()->getHandler(js["msgid"].get<int>());
            // 回调消息绑定好的事件处理器，来执行相应的业务处理
            msgHandler(conn, js, receiveTime, resp);
        }
    }
    else if (req.path() == "/register.html")
    {
        LOG_INFO << "get:register.html";
        resp->setStatusCode(HttpResponse::k200Ok);
        resp->setStatusMessage("OK");
        resp->setContentType("text/html");
        resp->addHeader("Server", "Muduo");
        string filePath = "/home/wen/桌面/chatserver-master/src/server/resource/register.html";
        resp->setBody(readFile(filePath));

        if (req.method() == HttpRequest::kPost)
        {
            // post之后主动关闭链接
            resp->setCloseConnection(true);
            LOG_INFO << "post:register.html";
            cout << req.query() << endl;
            json js = json::parse(req.query());
            auto msgHandler = ChatService::instance()->getHandler(js["msgid"].get<int>());
            // 回调消息绑定好的事件处理器，来执行相应的业务处理
            msgHandler(conn, js, receiveTime, resp);
        }
    }
    else if (req.path() == "/chatmain.html")
    {
        LOG_INFO << "get:chatmain.html";
        if (req.query().size() == 0)
        {
            resp->setStatusCode(HttpResponse::k400BadRequest);
            resp->setCloseConnection(true);
            resp->setContentType("text/html; charset=utf-8");
            resp->addHeader("Server", "Muduo");
            resp->setStatusMessage("请从login登录界面进入聊天主页面");
            string filePath = "/home/wen/桌面/chatserver-master/src/server/resource/chatmainrequesterror.html";
            resp->setBody(readFile(filePath));
        }
        else
        {
            resp->setStatusCode(HttpResponse::k200Ok);
            resp->setCloseConnection(true);
            resp->setContentType("text/html; charset=utf-8");
            resp->addHeader("Server", "Muduo");
            resp->setStatusMessage("登录成功");
            string filePath = "/home/wen/桌面/chatserver-master/src/server/resource/chatmain.html";
            resp->setBody(readFile(filePath));
        }
    }
    else if (req.path() == "/api/logout")
    {
        LOG_INFO << "post:/api/logout";
        resp->setStatusCode(HttpResponse::k200Ok);
        resp->setStatusMessage("OK");
        resp->setContentType("text/html");
        resp->addHeader("Server", "Muduo");
        // post之后主动关闭链接
        resp->setCloseConnection(true);
        json js = json::parse(req.query());
        auto msgHandler = ChatService::instance()->getHandler(js["msgid"].get<int>());
        // 回调消息绑定好的事件处理器，来执行相应的业务处理
        msgHandler(conn, js, receiveTime, resp);
    }
    // 在chatmain中渲染当前登录用户的好友
    else if (req.path() == "/api/getfriends")
    {
        LOG_INFO << "post:/api/getfriends";
        resp->setStatusCode(HttpResponse::k200Ok);
        resp->setStatusMessage("OK");
        resp->setContentType("application/json");
        resp->addHeader("Server", "Muduo");
        resp->setCloseConnection(true);
        json jsreq = json::parse(req.query());
        FriendModel _friendModel;
        // 查询该用户的好友信息并返回
        vector<User> userVec = _friendModel.query(jsreq["id"].get<int>());
        json jsresp;
        // 初始化一个JSON数组，用于存储好友对象（对象数组）
        json friendsArray = json::array(); // 关键：用JSON数组替代字符串数组
        if (!userVec.empty())
        {
            for (User &user : userVec)
            {
                json js;
                js["id"] = user.getId();
                js["name"] = user.getName();
                js["online"] = user.getState() == "online";
                friendsArray.push_back(js);
            }
            jsresp["data"] = friendsArray;
        }
        resp->setBody(jsresp.dump());
    }
    // 实现一对一聊天的业务
    else if (req.path() == "/api/onechat")
    {
        LOG_INFO << "post:/api/onechat";
        // post之后主动关闭链接
        resp->setStatusCode(HttpResponse::k200Ok);
        resp->setStatusMessage("OK");
        resp->addHeader("Server", "Muduo");
        resp->setCloseConnection(true);
        cout << req.query() << endl;
        json js = json::parse(req.query());
        auto msgHandler = ChatService::instance()->getHandler(js["msgid"].get<int>());
        // 回调消息绑定好的事件处理器，来执行相应的业务处理
        msgHandler(conn, js, receiveTime, resp);
    }
    else if (req.path() == "/api/getmessagestatus")
    {
        LOG_INFO << "post:/api/getmessagestatus";
        // post之后主动关闭链接
        resp->setStatusCode(HttpResponse::k200Ok);
        resp->setCloseConnection(true);

        cout << req.query() << endl;
        json js = json::parse(req.query());
        auto msgHandler = ChatService::instance()->getHandler(js["msgid"].get<int>());
        // 回调消息绑定好的事件处理器，来执行相应的业务处理
        msgHandler(conn, js, receiveTime, resp);
    }
    else if (req.path() == "/api/getmessage")
    {
        LOG_INFO << "post:/api/getmessage";
        // post之后主动关闭链接
        resp->setStatusCode(HttpResponse::k200Ok);
        resp->setCloseConnection(true);

        cout << req.query() << endl;
        json js = json::parse(req.query());
        auto msgHandler = ChatService::instance()->getHandler(js["msgid"].get<int>());
        // 回调消息绑定好的事件处理器，来执行相应的业务处理
        msgHandler(conn, js, receiveTime, resp);
    }
    else if (req.path() == "/api/addfriend")
    {
        LOG_INFO << "post:/api/addfriend";
        // post之后主动关闭链接
        resp->setStatusCode(HttpResponse::k200Ok);
        resp->setCloseConnection(true);

        cout << req.query() << endl;
        json js = json::parse(req.query());
        auto msgHandler = ChatService::instance()->getHandler(js["msgid"].get<int>());
        // 回调消息绑定好的事件处理器，来执行相应的业务处理
        msgHandler(conn, js, receiveTime, resp);
    }
    else if (req.path() == "/api/creategroup")
    {
        LOG_INFO << "post:/api/creategroup";
        // post之后主动关闭链接
        resp->setStatusCode(HttpResponse::k200Ok);
        resp->setCloseConnection(true);

        cout << req.query() << endl;
        json js = json::parse(req.query());
        auto msgHandler = ChatService::instance()->getHandler(js["msgid"].get<int>());
        // 回调消息绑定好的事件处理器，来执行相应的业务处理
        msgHandler(conn, js, receiveTime, resp);
    }
    else if(req.path() == "/api/getgroup")
    {
        LOG_INFO << "post:/api/getgroup";
        // post之后主动关闭链接
        resp->setStatusCode(HttpResponse::k200Ok);
        resp->setCloseConnection(true);

        cout << req.query() << endl;
        json js = json::parse(req.query());
        auto msgHandler = ChatService::instance()->getHandler(js["msgid"].get<int>());
        // 回调消息绑定好的事件处理器，来执行相应的业务处理
        msgHandler(conn, js, receiveTime, resp);
    }
    else if(req.path() == "/api/getgroupmessagestatus")
    {
        LOG_INFO << "post:/api/getmessagestatus";
        // post之后主动关闭链接
        resp->setStatusCode(HttpResponse::k200Ok);
        resp->setCloseConnection(true);

        cout << req.query() << endl;
        json js = json::parse(req.query());
        auto msgHandler = ChatService::instance()->getHandler(js["msgid"].get<int>());
        // 回调消息绑定好的事件处理器，来执行相应的业务处理
        msgHandler(conn, js, receiveTime, resp);
    }
    else if(req.path() == "/api/sendgroupmessage") 
    {
        LOG_INFO << "post:/api/sendgroupmessage";
        // post之后主动关闭链接
        resp->setStatusCode(HttpResponse::k200Ok);
        resp->setCloseConnection(true);

        cout << req.query() << endl;
        json js = json::parse(req.query());
        auto msgHandler = ChatService::instance()->getHandler(js["msgid"].get<int>());
        // 回调消息绑定好的事件处理器，来执行相应的业务处理
        msgHandler(conn, js, receiveTime, resp);
    }
    else if(req.path() == "/api/getgroupmessage") 
    {
        LOG_INFO << "post:/api/getgroupmessage";
        // post之后主动关闭链接
        resp->setStatusCode(HttpResponse::k200Ok);
        resp->setCloseConnection(true);

        cout << req.query() << endl;
        json js = json::parse(req.query());
        auto msgHandler = ChatService::instance()->getHandler(js["msgid"].get<int>());
        // 回调消息绑定好的事件处理器，来执行相应的业务处理
        msgHandler(conn, js, receiveTime, resp);
    }
}