#pragma once
#include "stdafx.h"

class User
{
public:
    User(const std::string& username, const std::string& password);
    ~User();

    const std::string& get_username() const;
    const std::string& get_password() const;

private:
    std::string username;
    std::string password;
};