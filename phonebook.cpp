#include "phonebook.h"
#include <fstream>
#include <iostream>
#include <algorithm>
#include <cctype>

PhoneBook::PhoneBook(const std::string& file, bool useDb, bool sync)
    : filename(file), useDatabase(useDb), syncMode(sync) {

    if (useDatabase) {
        database = std::make_unique<Database>("phonebook.db");
    }

    if (useDatabase) {
        loadFromDatabase();
    }
    else {
        loadFromFile();
    }

    if (syncMode && useDatabase) {
        syncStorage();
    }
}

void PhoneBook::setStorageMode(bool useDb, bool sync) {
    useDatabase = useDb;
    syncMode = sync;

    if (useDatabase && !database) {
        database = std::make_unique<Database>("phonebook.db");
        loadFromDatabase();
    }
}

void PhoneBook::migrateToDatabase() {
    if (!database) {
        database = std::make_unique<Database>("phonebook.db");
    }

    // Загружаем из файла
    std::vector<Contact> fileContacts;
    std::ifstream file(filename);
    if (file) {
        std::string line;
        while (std::getline(file, line)) {
            if (!line.empty()) {
                try {
                    fileContacts.push_back(Contact::fromFileString(line));
                }
                catch (const std::exception& e) {
                    std::cerr << "Ошибка загрузки контакта: " << e.what() << "\n";
                }
            }
        }
    }

    // Сохраняем в БД
    for (const auto& contact : fileContacts) {
        database->addContact(contact);
    }

    std::cout << "Миграция завершена. Перенесено " << fileContacts.size() << " контактов.\n";
}

void PhoneBook::syncStorage() {
    if (!database) return;

    // Загружаем из обоих источников
    std::vector<Contact> fileContacts;
    std::ifstream file(filename);
    if (file) {
        std::string line;
        while (std::getline(file, line)) {
            if (!line.empty()) {
                try {
                    fileContacts.push_back(Contact::fromFileString(line));
                }
                catch (const std::exception& e) {
                    std::cerr << "Ошибка загрузки контакта: " << e.what() << "\n";
                }
            }
        }
    }

    std::vector<Contact> dbContacts = database->getAllContacts();

    // Простая логика синхронизации: добавляем в БД то, чего там нет
    for (const auto& fileContact : fileContacts) {
        bool found = false;
        for (const auto& dbContact : dbContacts) {
            if (fileContact.getEmail() == dbContact.getEmail() &&
                fileContact.getFirstName() == dbContact.getFirstName() &&
                fileContact.getLastName() == dbContact.getLastName()) {
                found = true;
                break;
            }
        }

        if (!found) {
            database->addContact(fileContact);
        }
    }
}

void PhoneBook::addContact(const Contact& contact) {
    contacts.push_back(contact);

    // Сохраняем в выбранное хранилище
    if (useDatabase && database) {
        database->addContact(contact);
    }

    if (!useDatabase || syncMode) {
        saveToFile();
    }
}

void PhoneBook::removeContact(size_t index) {
    if (index >= contacts.size()) return;

    // Получаем контакт для удаления из БД
    Contact contactToDelete = contacts[index];

    // Удаляем из памяти
    contacts.erase(contacts.begin() + index);

    // Удаляем из хранилища
    if (useDatabase && database) {
        // Здесь нужна логика для поиска ID контакта в БД
        // Для упрощения ищем по email
        auto dbContacts = database->searchContacts(contactToDelete.getEmail());
        for (const auto& dbContact : dbContacts) {
            // Сравниваем основные поля
            if (dbContact.getEmail() == contactToDelete.getEmail() &&
                dbContact.getFirstName() == contactToDelete.getFirstName() &&
                dbContact.getLastName() == contactToDelete.getLastName()) {
            }
        }
    }

    if (!useDatabase || syncMode) {
        saveToFile();
    }
}

void PhoneBook::editContact(size_t index, const Contact& newContact) {
    if (index < contacts.size()) {
        // Получаем старый контакт для обновления в БД
        Contact oldContact = contacts[index];

        // Обновляем в памяти
        contacts[index] = newContact;

        // Обновляем в выбранном хранилище
        if (useDatabase && database) {
            // Нужно найти и обновить контакт в БД
            // Для упрощения: удаляем старый и добавляем новый
            auto dbContacts = database->searchContacts(oldContact.getEmail());
            for (const auto& dbContact : dbContacts) {
                if (dbContact.getEmail() == oldContact.getEmail() &&
                    dbContact.getFirstName() == oldContact.getFirstName() &&
                    dbContact.getLastName() == oldContact.getLastName()) {

                    // Временное решение: добавляем новый
                    database->addContact(newContact);
                    break;
                }
            }
        }

        if (!useDatabase || syncMode) {
            saveToFile();
        }
    }
}

std::vector<Contact> PhoneBook::searchByName(const std::string& name) const {
    std::vector<Contact> results;

    if (useDatabase && database) {
        // Ищем в базе данных
        results = database->searchContacts(name);
    }
    else {
        // Ищем в памяти (старый способ)
        std::string lowerName = toLower(name);
        for (const auto& contact : contacts) {
            std::string fullName = contact.getLastName() + " " + contact.getFirstName() + " " + contact.getMiddleName();
            if (toLower(fullName).find(lowerName) != std::string::npos) {
                results.push_back(contact);
            }
        }
    }
    return results;
}

void PhoneBook::sortByLastName() {
    // Сортируем в памяти
    std::sort(contacts.begin(), contacts.end(),
        [](const Contact& a, const Contact& b) {
            return a.getLastName() < b.getLastName();
        });

    // Сохраняем отсортированный список
    if (useDatabase && database) {
        // В БД сортировка делается при выборке, так что нам нужно пересохранить
        // Или очистить БД и сохранить заново
        database->deleteAllContacts();
        for (const auto& contact : contacts) {
            database->addContact(contact);
        }
    }

    if (!useDatabase || syncMode) {
        saveToFile();
    }
}

void PhoneBook::displayAll() const {
    for (size_t i = 0; i < contacts.size(); ++i) {
        std::cout << "[" << i << "]\n" << contacts[i].toString() << "\n\n";
    }
}

void PhoneBook::saveToFile() {
    std::ofstream file(filename);
    if (!file) {
        std::cerr << "Ошибка сохранения файла\n";
        return;
    }
    for (const auto& contact : contacts) {
        file << contact.toFileString() << "\n";
    }
}

void PhoneBook::loadFromFile() {
    std::ifstream file(filename);
    if (!file) return;

    contacts.clear();
    std::string line;
    while (std::getline(file, line)) {
        if (!line.empty()) {
            try {
                contacts.push_back(Contact::fromFileString(line));
            }
            catch (const std::exception& e) {
                std::cerr << "Ошибка загрузки контакта: " << e.what() << "\n";
            }
        }
    }
}

void PhoneBook::loadFromDatabase() {
    if (!database) return;

    contacts = database->getAllContacts();
}

std::string PhoneBook::toLower(const std::string& str) const {
    std::string lowerStr = str;
    std::transform(lowerStr.begin(), lowerStr.end(), lowerStr.begin(), ::tolower);
    return lowerStr;
}