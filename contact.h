#ifndef CONTACT_H
#define CONTACT_H

#include <string>
#include <vector>
#include <sstream>

class Contact {
private:
    std::string firstName;
    std::string lastName;
    std::string middleName;
    std::string address;
    std::string birthDate;
    std::string email;
    std::vector<std::string> phoneNumbers;

public:
    Contact() = default;
    Contact(const std::string& fn, const std::string& ln, const std::string& em, const std::string& phone);

    // Сеттеры
    void setFirstName(const std::string& fn);
    void setLastName(const std::string& ln);
    void setMiddleName(const std::string& mn);
    void setEmail(const std::string& em);
    void setBirthDate(const std::string& bd);
    void setAddress(const std::string& addr);
    void addPhoneNumber(const std::string& phone);
    void removePhoneNumber(size_t index);

    // Геттеры
    std::string getFirstName() const;
    std::string getLastName() const;
    std::string getMiddleName() const;
    std::string getAddress() const;
    std::string getBirthDate() const;
    std::string getEmail() const;
    std::vector<std::string> getPhoneNumbers() const;

    // Методы для работы с данными
    std::string toString() const;
    std::string toFileString() const;
    static Contact fromFileString(const std::string& line);
};

#endif