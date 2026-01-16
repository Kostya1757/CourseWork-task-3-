#include "contact.h"
#include "validator.h"
#include <stdexcept>
#include <iostream>

// Конструктор с обязательными полями
Contact::Contact(const std::string& fn, const std::string& ln, const std::string& em, const std::string& phone)
    : firstName(Validator::trim(fn)), lastName(Validator::trim(ln)), email(Validator::trim(em)) {
    if (!Validator::validateName(firstName) || !Validator::validateName(lastName)) {
        throw std::invalid_argument("Неверное имя или фамилия.");
    }
    if (!Validator::validateEmail(email)) {
        throw std::invalid_argument("Неверный адрес электронной почты");
    }
    addPhoneNumber(phone);
}

// Сеттеры
void Contact::setFirstName(const std::string& fn) {
    std::string trimmed = Validator::trim(fn);
    if (!Validator::validateName(trimmed)) throw std::invalid_argument("Неверное имя");
    firstName = trimmed;
}

void Contact::setLastName(const std::string& ln) {
    std::string trimmed = Validator::trim(ln);
    if (!Validator::validateName(trimmed)) throw std::invalid_argument("Неверная фамилия");
    lastName = trimmed;
}

void Contact::setMiddleName(const std::string& mn) {
    std::string trimmed = Validator::trim(mn);
    if (!trimmed.empty() && !Validator::validateName(trimmed)) throw std::invalid_argument("Неверное отчество");
    middleName = trimmed;
}

void Contact::setEmail(const std::string& em) {
    std::string trimmed = Validator::trim(em);
    if (!Validator::validateEmail(trimmed)) throw std::invalid_argument("Неверный адрес электронной почты");
    email = trimmed;
}

void Contact::setBirthDate(const std::string& bd) {
    if (!bd.empty() && !Validator::validateDate(bd)) throw std::invalid_argument("Неверная дата рождения");
    birthDate = bd;
}

void Contact::setAddress(const std::string& addr) {
    address = Validator::trim(addr);
}

void Contact::addPhoneNumber(const std::string& phone) {
    std::string trimmed = Validator::trim(phone);
    if (!Validator::validatePhone(trimmed)) throw std::invalid_argument("Неверный номер телефона");
    phoneNumbers.push_back(trimmed);
}

void Contact::removePhoneNumber(size_t index) {
    if (index < phoneNumbers.size()) {
        phoneNumbers.erase(phoneNumbers.begin() + index);
    }
}

// Геттеры
std::string Contact::getFirstName() const { return firstName; }
std::string Contact::getLastName() const { return lastName; }
std::string Contact::getMiddleName() const { return middleName; }
std::string Contact::getAddress() const { return address; }
std::string Contact::getBirthDate() const { return birthDate; }
std::string Contact::getEmail() const { return email; }
std::vector<std::string> Contact::getPhoneNumbers() const { return phoneNumbers; }

// Для отображения
std::string Contact::toString() const {
    std::ostringstream oss;
    oss << "Имя: " << lastName << " " << firstName << " " << middleName << "\n"
        << "Email: " << email << "\n"
        << "Дата рождения: " << (birthDate.empty() ? "N/A" : birthDate) << "\n"
        << "Адресс: " << (address.empty() ? "N/A" : address) << "\n"
        << "Телефон: ";
    for (size_t i = 0; i < phoneNumbers.size(); ++i) {
        oss << phoneNumbers[i];
        if (i != phoneNumbers.size() - 1) oss << ", ";
    }
    return oss.str();
}

// Для сохранения в файл
std::string Contact::toFileString() const {
    std::ostringstream oss;
    oss << lastName << "|" << firstName << "|" << middleName << "|"
        << address << "|" << birthDate << "|" << email << "|";
    for (size_t i = 0; i < phoneNumbers.size(); ++i) {
        oss << phoneNumbers[i];
        if (i != phoneNumbers.size() - 1) oss << ";";
    }
    return oss.str();
}

// Для загрузки из файла
Contact Contact::fromFileString(const std::string& line) {
    std::istringstream iss(line);
    std::string token;
    std::vector<std::string> tokens;

    while (std::getline(iss, token, '|')) {
        tokens.push_back(token);
    }

    if (tokens.size() < 7) throw std::invalid_argument("Неверный формат файла");

    Contact contact;
    contact.setLastName(tokens[0]);
    contact.setFirstName(tokens[1]);
    contact.setMiddleName(tokens[2]);
    contact.setAddress(tokens[3]);
    contact.setBirthDate(tokens[4]);
    contact.setEmail(tokens[5]);

    std::istringstream phones(tokens[6]);
    std::string phone;
    while (std::getline(phones, phone, ';')) {
        contact.addPhoneNumber(phone);
    }

    return contact;
}