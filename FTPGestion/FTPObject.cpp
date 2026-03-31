#include "stdafx.h"
#include "FTPObject.h"

FTPObj::FTPObj() : control_sock(INVALID_SOCKET) {
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0)
        std::cerr << "WSAStartup failed\n";
}

FTPObj::~FTPObj() {
    disconnect();
    WSACleanup();
}

bool FTPObj::connect(const std::string& server_name, int port) {
    addrinfo hints = {};
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_protocol = IPPROTO_TCP;

    addrinfo* result = nullptr;
    if (getaddrinfo(server_name.c_str(), std::to_string(port).c_str(), &hints, &result) != 0) {
        std::cerr << "Failed to resolve host: " << WSAGetLastError() << "\n";
        return false;
    }

    control_sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (control_sock == INVALID_SOCKET) {
        std::cerr << "Socket creation failed: " << WSAGetLastError() << "\n";
        freeaddrinfo(result);
        return false;
    }

    if (::connect(control_sock, result->ai_addr, static_cast<int>(result->ai_addrlen)) == SOCKET_ERROR) {
        std::cerr << "Connection failed: " << WSAGetLastError() << "\n";
        closesocket(control_sock);
        control_sock = INVALID_SOCKET;
        freeaddrinfo(result);
        return false;
    }

    freeaddrinfo(result);

    std::string response = ftp_command("");
    std::cout << response << "\n";
    return true;
}

bool FTPObj::login(const std::string& username, const std::string& password) {
    std::string response = ftp_command("USER " + username + "\r\n");
    std::cout << response << "\n";

    response = ftp_command("PASS " + password + "\r\n");
    std::cout << response << "\n";

    return response.find("230") != std::string::npos;
}

bool FTPObj::list_files() {
    std::string ip;
    int port;
    std::string response = ftp_command("PASV\r\n");
    std::cout << response << "\n";

    if (!parse_pasv_response(response, ip, port)) {
        std::cerr << "Failed to parse PASV response\n";
        return false;
    }

    SOCKET data_sock;
    if (!create_data_connection(ip, port, data_sock))
        return false;

    response = ftp_command("LIST\r\n");
    if (response.find("150") == std::string::npos) {
        std::cerr << "LIST command failed: " << response << "\n";
        closesocket(data_sock);
        return false;
    }

    char buffer[BUFFER_SIZE];
    int bytes_received;
    while ((bytes_received = recv(data_sock, buffer, BUFFER_SIZE - 1, 0)) > 0) {
        buffer[bytes_received] = '\0';
        std::cout << buffer;
    }
    std::cout << "\nFile listing complete.\n";
    closesocket(data_sock);
    return true;
}

bool FTPObj::download_file(const std::string& filename) {
    std::string ip;
    int port;
    std::string response = ftp_command("PASV\r\n");
    std::cout << response << "\n";

    if (!parse_pasv_response(response, ip, port)) {
        std::cerr << "Failed to parse PASV response\n";
        return false;
    }

    SOCKET data_sock;
    if (!create_data_connection(ip, port, data_sock))
        return false;

    response = ftp_command("RETR " + filename + "\r\n");
    if (response.find("150") == std::string::npos) {
        std::cerr << "RETR command failed: " << response << "\n";
        closesocket(data_sock);
        return false;
    }

    std::ofstream file(filename, std::ios::binary);
    if (!file.is_open()) {
        std::cerr << "Failed to open file for writing\n";
        closesocket(data_sock);
        return false;
    }

    char buffer[BUFFER_SIZE];
    int bytes_received;
    while ((bytes_received = recv(data_sock, buffer, BUFFER_SIZE, 0)) > 0)
        file.write(buffer, bytes_received);

    file.close();
    closesocket(data_sock);
    return true;
}

void FTPObj::disconnect() {
    if (control_sock != INVALID_SOCKET) {
        std::string response = ftp_command("QUIT\r\n");
        std::cout << response << "\n";
        closesocket(control_sock);
        control_sock = INVALID_SOCKET;
    }
}

std::string FTPObj::ftp_command(const std::string& command) {
    if (!command.empty())
        send(control_sock, command.c_str(), static_cast<int>(command.length()), 0);

    std::string response;
    char buffer[BUFFER_SIZE] = { 0 };
    while (true) {
        int bytesReceived = recv(control_sock, buffer, BUFFER_SIZE - 1, 0);
        if (bytesReceived <= 0) break;
        buffer[bytesReceived] = '\0';
        response += buffer;
        if (bytesReceived < BUFFER_SIZE - 1) break;
    }
    return response;
}

bool FTPObj::parse_pasv_response(const std::string& response, std::string& ip, int& port) {
    std::regex pasv_regex(R"(227 Entering Passive Mode \((\d+),(\d+),(\d+),(\d+),(\d+),(\d+)\))");
    std::smatch matches;
    if (std::regex_search(response, matches, pasv_regex)) {
        ip = matches[1].str() + "." + matches[2].str() + "." + matches[3].str() + "." + matches[4].str();
        port = std::stoi(matches[5].str()) * 256 + std::stoi(matches[6].str());
        return true;
    }
    return false;
}

bool FTPObj::create_data_connection(const std::string& ip, int port, SOCKET& data_sock) {
    data_sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (data_sock == INVALID_SOCKET) {
        std::cerr << "Data socket creation failed: " << WSAGetLastError() << "\n";
        return false;
    }

    sockaddr_in data_addr = {};
    data_addr.sin_family = AF_INET;
    data_addr.sin_port = htons(port);
    inet_pton(AF_INET, ip.c_str(), &data_addr.sin_addr);

    if (::connect(data_sock, (sockaddr*)&data_addr, sizeof(data_addr)) == SOCKET_ERROR) {
        std::cerr << "Data connection failed: " << WSAGetLastError() << "\n";
        closesocket(data_sock);
        return false;
    }
    return true;
}