#ifndef PHONEBOOK_H
#define PHONEBOOK_H

#include "contact.h"
#include "database.h"
#include <vector>
#include <string>
#include <memory>

class PhoneBook {
private:
    std::vector<Contact> contacts;
    std::string filename;
    std::unique_ptr<Database> database;

    // Флаги для выбора хранилища
    bool useDatabase;
    bool syncMode; // Режим синхронизации между файлом и БД

    void saveToFile();
    void loadFromFile();
    void saveToDatabase();
    void loadFromDatabase();
    std::string toLower(const std::string& str) const;

public:
    PhoneBook(const std::string& file = "phonebook.txt",
        bool useDb = true,
        bool sync = false);

    void setStorageMode(bool useDb, bool sync = false);
    void migrateToDatabase();
    void syncStorage();

    void addContact(const Contact& contact);
    void removeContact(size_t index);
    void editContact(size_t index, const Contact& newContact);
    std::vector<Contact> searchByName(const std::string& name) const;
    void sortByLastName();
    void displayAll() const;
};

#endif