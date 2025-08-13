#ifndef UTIL_H
#define UTIL_H
#include <fstream>
#include <sstream>
#include <string>
#include <system_error> // 用于获取详细的错误信息
#include<iostream>
#include"httpserver.hpp"
using namespace std;
void HandleRequest(const HttpRequest &req, HttpResponse *resp,Timestamp receiveTime,const TcpConnectionPtr &conn);
void sample(const HttpRequest &req, HttpResponse *resp);
std::string readFile(const std::string& path);

#endif