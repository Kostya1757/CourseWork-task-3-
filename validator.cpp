#include "validator.h"
#include <regex>
#include <ctime>
#include <algorithm>
#include <iostream>

bool Validator::validateName(const std::string& name) {
    std::string trimmed = trim(name);

    if (trimmed.empty()) {
        std::cout << "DEBUG: Имя пустое после тримминга\n";
        return false;
    }

    // Проверяем, что есть хотя бы одна буква
    bool hasLetter = false;
    for (unsigned char c : trimmed) {
        if (std::isalpha(c)) {
            hasLetter = true;
            break;
        }
    }

    if (!hasLetter) {
        std::cout << "DEBUG: Нет букв в имени: '" << trimmed << "'\n";
    }

    return hasLetter;
}

bool Validator::validatePhone(const std::string& phone) {
    // Варианты телефонов: +78121234567, 88121234567, +7(812)1234567, 8(812)1234567, +7(812)123-45-67, 8(812)123-45-67
    std::regex pattern("^(\\+7|8)[0-9]{10}$|"
        "^(\\+7|8)\\([0-9]{3}\\)[0-9]{7}$|"
        "^(\\+7|8)\\([0-9]{3}\\)[0-9]{3}-[0-9]{2}-[0-9]{2}$");
    return std::regex_match(trim(phone), pattern);
}

bool Validator::validateEmail(const std::string& email) {
    // Email: латинские буквы, цифры, @, домен
    std::regex pattern("^[A-Za-z0-9._%+-]+@[A-Za-z0-9.-]+\\.[A-Za-z]{2,}$");
    return std::regex_match(trim(email), pattern);
}

bool Validator::validateDate(const std::string& date) {
    // Дата в формате ДД.ММ.ГГГГ
    std::regex pattern("^(0[1-9]|[12][0-9]|3[01])\\.(0[1-9]|1[0-2])\\.(\\d{4})$");
    if (!std::regex_match(date, pattern)) return false;

    // Проверка корректности даты
    int day = std::stoi(date.substr(0, 2));
    int month = std::stoi(date.substr(3, 2));
    int year = std::stoi(date.substr(6, 4));

    if (month < 1 || month > 12) return false;
    if (day < 1 || day > 31) return false;

    // Проверка високосного года
    bool isLeap = (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
    int daysInMonth[] = { 31, isLeap ? 29 : 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    if (day > daysInMonth[month - 1]) return false;

    // Дата должна быть меньше текущей
    std::time_t t = std::time(nullptr);

#ifdef _WIN32
    struct tm now;
    localtime_s(&now, &t);
    int currentYear = now.tm_year + 1900;
    int currentMonth = now.tm_mon + 1;
    int currentDay = now.tm_mday;
#else
    struct tm* now = localtime(&t);
    int currentYear = now->tm_year + 1900;
    int currentMonth = now->tm_mon + 1;
    int currentDay = now->tm_mday;
#endif

    if (year > currentYear) return false;
    if (year == currentYear && month > currentMonth) return false;
    if (year == currentYear && month == currentMonth && day > currentDay) return false;

    return true;
}

std::string Validator::trim(const std::string& str) {
    size_t start = str.find_first_not_of(" \t\n\r");
    size_t end = str.find_last_not_of(" \t\n\r");
    return (start == std::string::npos) ? "" : str.substr(start, end - start + 1);
}