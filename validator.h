#ifndef VALIDATOR_H
#define VALIDATOR_H

#include <string>

class Validator {
public:
    static bool validateName(const std::string& name);
    static bool validatePhone(const std::string& phone);
    static bool validateEmail(const std::string& email);
    static bool validateDate(const std::string& date);
    static std::string trim(const std::string& str);
};

#endif