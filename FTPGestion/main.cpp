#include "stdafx.h"
#include "FTPObject.h"
#include "User.h"

int main() {
    User user("dlpuser", "rNrKYTX9g7z3RgJRmxWuGHbeu");
    FTPObj ftp;

    if (!ftp.connect("ftp.dlptest.com"))
        return 1;

    if (!ftp.login(user.get_username(), user.get_password()))
        return 1;

    if (!ftp.list_files())
        return 1;

    std::string filename;
    std::cout << "Enter file name to download: ";
    std::cin >> filename;

    if (!ftp.download_file(filename))
        return 1;

    ftp.disconnect();
    return 0;
}