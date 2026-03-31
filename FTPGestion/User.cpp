#include "stdafx.h"
#include "User.h"

User::User(const std::string& username, const std::string& password)
    : username(username), password(password) {
}

User::~User() {}

const std::string& User::get_username() const { return username; }
const std::string& User::get_password() const { return password; }