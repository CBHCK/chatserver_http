#include "chatserver.hpp"
#include "chatservice.hpp"
#include "httpserver.hpp"
#include "util.hpp"
#include <iostream>
#include <map>
#include <signal.h>
#include<muduo/base/Logging.h>
#include<usermodel.hpp>
using namespace std;

using namespace muduo;
using namespace muduo::net;

// ctrl +c 信号处理函数
void sigint_handler(int sig)
{
    LOG_INFO<<"ctrl+c强制下线";
    UserModel::resetState();
    exit(sig);
}
int main(int argc, char *argv[])
{
    int numThreads = 4;
    if (argc > 1)
    {
        numThreads = atoi(argv[1]);
    }
    signal(SIGINT, sigint_handler);
    EventLoop loop;
    HttpServer server(&loop, InetAddress(8000), "dummy");
    server.setHttpCallback(HandleRequest);
    server.setThreadNum(numThreads);
    server.start();
    loop.loop();
    LOG_INFO << "running main";
}
