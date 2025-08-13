#ifndef HTTPSERVER_H
#define HTTPSERVER_H

#include <muduo/net/EventLoop.h>
#include<muduo/net/http/HttpContext.h>
#include<muduo/net/http/HttpRequest.h>
#include<muduo/net/http/HttpResponse.h>
#include<muduo/net/InetAddress.h>
#include<muduo/net/TcpServer.h>
#include<muduo/base/Logging.h>
using namespace muduo;
using namespace muduo::net;

class HttpServer
{
public:
    typedef std::function<void(const HttpRequest &,
                               HttpResponse *,Timestamp,const TcpConnectionPtr &)>
        HttpCallback;

    HttpServer(EventLoop *loop,
               const InetAddress &listenAddr,
               const string &name,
               TcpServer::Option option = TcpServer::kNoReusePort);

    EventLoop *getLoop() const { return server_.getLoop(); }

    /// Not thread safe, callback be registered before calling start().
    void setHttpCallback(const HttpCallback &cb)
    {
        httpCallback_ = cb;
    }

    void setThreadNum(int numThreads)
    {
        server_.setThreadNum(numThreads);
    }
    void start();
private:
    void onConnection(const TcpConnectionPtr &conn);
    void onMessage(const TcpConnectionPtr &conn,
                   Buffer *buf,
                   Timestamp receiveTime);
    void onRequest(const HttpRequest &req,Timestamp receiveTime,const TcpConnectionPtr &conn);
    
    TcpServer server_;
    HttpCallback httpCallback_;
};

#endif