#include "database.h"
#include <fstream>
#include <string>
#include <iostream>
#include <cstring>
#include <sstream>

Database::Database(const std::string& dbName) : db(nullptr), dbName(dbName) {
    open();
}

Database::~Database() {
    close();
}

bool Database::open() {
    int rc = sqlite3_open(dbName.c_str(), &db);
    if (rc) {
        std::cerr << "Ошибка открытия базы данных: " << sqlite3_errmsg(db) << std::endl;
        return false;
    }
    createTable();
    return true;
}

void Database::close() {
    if (db) {
        sqlite3_close(db);
        db = nullptr;
    }
}

void Database::createTable() {
    const char* sql = R"(
        CREATE TABLE IF NOT EXISTS contacts (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            first_name TEXT NOT NULL,
            last_name TEXT NOT NULL,
            middle_name TEXT,
            email TEXT NOT NULL,
            birth_date TEXT,
            address TEXT,
            created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
        );
        
        CREATE TABLE IF NOT EXISTS phone_numbers (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            contact_id INTEGER NOT NULL,
            phone_number TEXT NOT NULL,
            FOREIGN KEY (contact_id) REFERENCES contacts(id) ON DELETE CASCADE
        );
        
        CREATE INDEX IF NOT EXISTS idx_contacts_name ON contacts(last_name, first_name);
        CREATE INDEX IF NOT EXISTS idx_contacts_email ON contacts(email);
    )";

    char* errMsg = nullptr;
    int rc = sqlite3_exec(db, sql, nullptr, nullptr, &errMsg);
    if (rc != SQLITE_OK) {
        std::cerr << "Ошибка создания таблиц: " << errMsg << std::endl;
        sqlite3_free(errMsg);
    }
}

void Database::prepareStatement(sqlite3_stmt** stmt, const std::string& sql) {
    int rc = sqlite3_prepare_v2(db, sql.c_str(), -1, stmt, nullptr);
    if (rc != SQLITE_OK) {
        std::cerr << "Ошибка подготовки запроса: " << sqlite3_errmsg(db) << std::endl;
    }
}

bool Database::addContact(const Contact& contact) {
    // Начинаем транзакцию
    sqlite3_exec(db, "BEGIN TRANSACTION", nullptr, nullptr, nullptr);

    // Вставляем основной контакт
    sqlite3_stmt* stmt;
    const char* sql = "INSERT INTO contacts (first_name, last_name, middle_name, email, birth_date, address) VALUES (?, ?, ?, ?, ?, ?)";

    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
    if (rc != SQLITE_OK) {
        std::cerr << "Ошибка подготовки запроса: " << sqlite3_errmsg(db) << std::endl;
        sqlite3_exec(db, "ROLLBACK", nullptr, nullptr, nullptr);
        return false;
    }

    sqlite3_bind_text(stmt, 1, contact.getFirstName().c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, contact.getLastName().c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, contact.getMiddleName().c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 4, contact.getEmail().c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 5, contact.getBirthDate().c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 6, contact.getAddress().c_str(), -1, SQLITE_TRANSIENT);

    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) {
        std::cerr << "Ошибка вставки контакта: " << sqlite3_errmsg(db) << std::endl;
        sqlite3_exec(db, "ROLLBACK", nullptr, nullptr, nullptr);
        return false;
    }

    // Получаем ID вставленного контакта
    sqlite3_int64 contactId = sqlite3_last_insert_rowid(db);

    // Вставляем номера телефонов
    for (const auto& phone : contact.getPhoneNumbers()) {
        const char* phoneSql = "INSERT INTO phone_numbers (contact_id, phone_number) VALUES (?, ?)";
        rc = sqlite3_prepare_v2(db, phoneSql, -1, &stmt, nullptr);

        if (rc == SQLITE_OK) {
            sqlite3_bind_int64(stmt, 1, contactId);
            sqlite3_bind_text(stmt, 2, phone.c_str(), -1, SQLITE_TRANSIENT);

            rc = sqlite3_step(stmt);
            sqlite3_finalize(stmt);

            if (rc != SQLITE_DONE) {
                std::cerr << "Ошибка вставки телефона: " << sqlite3_errmsg(db) << std::endl;
                sqlite3_exec(db, "ROLLBACK", nullptr, nullptr, nullptr);
                return false;
            }
        }
    }

    sqlite3_exec(db, "COMMIT", nullptr, nullptr, nullptr);
    return true;
}

std::vector<Contact> Database::getAllContacts() {
    std::vector<Contact> contacts;

    const char* sql = R"(
        SELECT c.id, c.first_name, c.last_name, c.middle_name, c.email, 
               c.birth_date, c.address, GROUP_CONCAT(pn.phone_number, ';') as phones
        FROM contacts c
        LEFT JOIN phone_numbers pn ON c.id = pn.contact_id
        GROUP BY c.id
        ORDER BY c.last_name, c.first_name
    )";

    sqlite3_stmt* stmt;
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);

    if (rc != SQLITE_OK) {
        std::cerr << "Ошибка подготовки запроса: " << sqlite3_errmsg(db) << std::endl;
        return contacts;
    }

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        Contact contact;

        contact.setFirstName(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1)));
        contact.setLastName(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2)));

        const char* middleName = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
        if (middleName) contact.setMiddleName(middleName);

        contact.setEmail(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 4)));

        const char* birthDate = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 5));
        if (birthDate) contact.setBirthDate(birthDate);

        const char* address = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 6));
        if (address) contact.setAddress(address);

        const char* phones = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 7));
        if (phones) {
            std::istringstream phoneStream(phones);
            std::string phone;
            while (std::getline(phoneStream, phone, ';')) {
                if (!phone.empty()) {
                    contact.addPhoneNumber(phone);
                }
            }
        }

        contacts.push_back(contact);
    }

    sqlite3_finalize(stmt);
    return contacts;
}

bool Database::deleteContact(size_t id) {
    const char* sql = "DELETE FROM contacts WHERE id = ?";
    sqlite3_stmt* stmt;

    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
    if (rc != SQLITE_OK) {
        std::cerr << "Ошибка подготовки запроса: " << sqlite3_errmsg(db) << std::endl;
        return false;
    }

    sqlite3_bind_int64(stmt, 1, id);
    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    return rc == SQLITE_DONE;
}

std::vector<Contact> Database::searchContacts(const std::string& searchTerm) {
    std::vector<Contact> results;

    const char* sql = R"(
        SELECT c.id, c.first_name, c.last_name, c.middle_name, c.email, 
               c.birth_date, c.address, GROUP_CONCAT(pn.phone_number, ';') as phones
        FROM contacts c
        LEFT JOIN phone_numbers pn ON c.id = pn.contact_id
        WHERE c.first_name LIKE ? OR c.last_name LIKE ? OR c.middle_name LIKE ? OR c.email LIKE ?
        GROUP BY c.id
        ORDER BY c.last_name, c.first_name
    )";

    sqlite3_stmt* stmt;
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);

    if (rc != SQLITE_OK) {
        std::cerr << "Ошибка подготовки запроса: " << sqlite3_errmsg(db) << std::endl;
        return results;
    }

    std::string searchPattern = "%" + searchTerm + "%";
    for (int i = 1; i <= 4; i++) {
        sqlite3_bind_text(stmt, i, searchPattern.c_str(), -1, SQLITE_TRANSIENT);
    }

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        Contact contact;

        contact.setFirstName(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1)));
        contact.setLastName(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2)));

        const char* middleName = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
        if (middleName) contact.setMiddleName(middleName);

        contact.setEmail(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 4)));

        const char* birthDate = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 5));
        if (birthDate) contact.setBirthDate(birthDate);

        const char* address = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 6));
        if (address) contact.setAddress(address);

        const char* phones = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 7));
        if (phones) {
            std::istringstream phoneStream(phones);
            std::string phone;
            while (std::getline(phoneStream, phone, ';')) {
                if (!phone.empty()) {
                    contact.addPhoneNumber(phone);
                }
            }
        }

        results.push_back(contact);
    }

    sqlite3_finalize(stmt);
    return results;
}

bool Database::migrateFromFile(const std::string& filename) {
    std::ifstream file(filename);
    if (!file) {
        return false;
    }

    std::string line;
    while (std::getline(file, line)) {
        if (!line.empty()) {
            try {
                Contact contact = Contact::fromFileString(line);
                addContact(contact);
            }
            catch (const std::exception& e) {
                std::cerr << "Ошибка миграции контакта: " << e.what() << std::endl;
            }
        }
    }

    return true;
}

bool Database::deleteAllContacts() {
    const char* sqlContacts = "DELETE FROM contacts";
    const char* sqlPhones = "DELETE FROM phone_numbers";

    char* errMsg = nullptr;

    sqlite3_exec(db, sqlPhones, nullptr, nullptr, nullptr);

    // Удаляем контакты
    int rc = sqlite3_exec(db, sqlContacts, nullptr, nullptr, &errMsg);
    if (rc != SQLITE_OK) {
        std::cerr << "Ошибка удаления всех контактов: " << errMsg << std::endl;
        sqlite3_free(errMsg);
        return false;
    }

    std::cout << "Все контакты удалены из базы данных." << std::endl;
    return true;
}