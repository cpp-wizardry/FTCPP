#pragma once
#include "stdafx.h"

class FTPObj
{
public:
    FTPObj();
    ~FTPObj();

    bool connect(const std::string& server_name, int port = 21);
    bool login(const std::string& username, const std::string& password);
    bool list_files();
    bool download_file(const std::string& filename);
    void disconnect();

private:
    SOCKET control_sock;

    std::string ftp_command(const std::string& command);
    bool parse_pasv_response(const std::string& response, std::string& ip, int& port);
    bool create_data_connection(const std::string& ip, int port, SOCKET& data_sock);
};