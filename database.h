#ifndef DATABASE_H
#define DATABASE_H

#include <string>
#include <vector>
#include "sqlite/sqlite3.h"
#include "contact.h"

class Database {
private:
    sqlite3* db;
    std::string dbName;

    void createTable();
    void prepareStatement(sqlite3_stmt** stmt, const std::string& sql);

public:
    Database(const std::string& dbName = "phonebook.db");
    ~Database();

    bool open();
    void close();

    // Основные операции с контактами
    bool addContact(const Contact& contact);
    bool updateContact(size_t id, const Contact& contact);
    bool deleteContact(size_t id);
    bool deleteAllContacts();

    // Получение контактов
    std::vector<Contact> getAllContacts();
    std::vector<Contact> searchContacts(const std::string& searchTerm);
    Contact getContactById(size_t id);

    // Вспомогательные методы
    size_t getContactsCount();
    bool contactExists(size_t id);

    // Миграция данных
    bool migrateFromFile(const std::string& filename);
};
#endif