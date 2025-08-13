#include "httpserver.hpp"
#include "util.hpp"
#include"chatservice.hpp"
using namespace muduo;
using namespace muduo::net;
using namespace std;
#include <iostream>

void defaultHttpCallback(const HttpRequest &req, HttpResponse *resp,Timestamp receiveTime,const TcpConnectionPtr &conn)
{
    resp->setStatusCode(HttpResponse::k404NotFound);
    resp->setStatusMessage("Not Found");
    resp->setCloseConnection(true);
}

HttpServer::HttpServer(EventLoop *loop,
                       const InetAddress &listenAddr,
                       const string &name,
                       TcpServer::Option option)
    : server_(loop, listenAddr, name, option),
      httpCallback_(defaultHttpCallback)
{
    server_.setConnectionCallback(
        std::bind(&HttpServer::onConnection, this, _1));
    server_.setMessageCallback(
        std::bind(&HttpServer::onMessage, this, _1, _2, _3));
}

void HttpServer::start()
{
    LOG_WARN << "HttpServer[" << server_.name()
             << "] starts listening on " << server_.ipPort();
    server_.start();
}

void HttpServer::onConnection(const TcpConnectionPtr &conn)
{
    LOG_INFO<<"a onConnection";
    if (conn->connected())
    {
        conn->setContext(HttpContext());
        HttpContext context = boost::any_cast<HttpContext>(conn->getContext());
        //LOG_INFO<<"当前tcp链接的地址:"<<conn.get() <<" 当前http协议版本:"<<context.request().getVersion();
    }
    //关闭客户端链接 
    else
    {
        //LOG_INFO<<"当前关闭tcp链接的地址:"<<conn.get();
        //关闭tcp链接不代表下线
        //ChatService::instance()->clientCloseException(conn);
        conn->shutdown();
    }
}

void HttpServer::onMessage(const TcpConnectionPtr &conn,
                           Buffer *buf,
                           Timestamp receiveTime)
{
    LOG_INFO<<"a onMessage";
    HttpContext *context = boost::any_cast<HttpContext>(conn->getMutableContext());

    if (!context->parseRequest(buf, receiveTime))
    {
        LOG_INFO<<"context parseRequest wrong";
        conn->send("HTTP/1.1 400 Bad Request\r\n\r\n");
        conn->shutdown();
    }

    if (context->gotAll())
    {
        LOG_INFO<<"running onRequest";
        onRequest( context->request(),receiveTime,conn);
        context->reset();
    }
}

void HttpServer::onRequest(const HttpRequest &req,Timestamp receiveTime,const TcpConnectionPtr &conn)
{
    const string &connection = req.getHeader("Connection");
    bool close = connection == "close" ||
                 (req.getVersion() == HttpRequest::kHttp10 && connection != "Keep-Alive");
    LOG_INFO<<"respose will close?"<<close;
    HttpResponse response(close);
    // 达到的目的：完全解耦网络模块的代码和业务模块的代码
    // 不是指名道姓的调用哪个业务 比如登录函数 注册函数等等
    // 而是每一个msgid都调用一个 业务handler onMessage不知道业务handler里面具体是什么
    // 通过js["msgid"] 获取=》业务handler=>conn  js  time
    httpCallback_(req, &response,receiveTime,conn);
    Buffer buf;
    //为什么这里可以直接生成响应并且返回，因为httpCallback_已经触发了回调，在回调中可能会对HttpResponse有操作
    //对于一次http请求，服务器就应该有一次响应，所以在执行完成HandleRequest之后就应该进行response
    response.appendToBuffer(&buf);
    conn->send(&buf);
    if (response.closeConnection())
    {
        conn->shutdown();
    }
}


