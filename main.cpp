#include <iostream>
#include "phonebook.h"
#include <windows.h>

void displayMainMenu() {
    std::cout << "\n=== ТЕЛЕФОННАЯ КНИГА ===\n";
    std::cout << "1. Работа с контактами\n";
    std::cout << "2. Настройки хранилища\n";
    std::cout << "3. Выход\n";
    std::cout << "Выбор: ";
}

void displayContactsMenu() {
    std::cout << "\n=== РАБОТА С КОНТАКТАМИ ===\n";
    std::cout << "1. Добавить контакт\n";
    std::cout << "2. Посмотреть все контакты\n";
    std::cout << "3. Поиск контакта\n";
    std::cout << "4. Удалить контакт\n";
    std::cout << "5. Сортировать по фамилии\n";
    std::cout << "6. Назад\n";
    std::cout << "Выбор: ";
}

void displayStorageMenu() {
    std::cout << "\n=== НАСТРОЙКИ ХРАНИЛИЩА ===\n";
    std::cout << "1. Использовать файл (phonebook.txt)\n";
    std::cout << "2. Использовать базу данных (phonebook.db)\n";
    std::cout << "3. Использовать оба хранилища (синхронизация)\n";
    std::cout << "4. Мигрировать данные из файла в БД\n";
    std::cout << "5. Назад\n";
    std::cout << "Выбор: ";
}

void addContactMenu(PhoneBook& phoneBook) {
    std::string fn, ln, em, phone;
    std::cout << "Введите имя: ";
    std::getline(std::cin, fn);
    std::cout << "Введите фамилию: ";
    std::getline(std::cin, ln);
    std::cout << "Введите Email: ";
    std::getline(std::cin, em);
    std::cout << "Введите телефон: ";
    std::getline(std::cin, phone);

    try {
        Contact contact(fn, ln, em, phone);

        std::string middle, address, birth;
        std::cout << "Введите отчество (необязательно): ";
        std::getline(std::cin, middle);
        if (!middle.empty()) contact.setMiddleName(middle);

        std::cout << "Введите адрес (необязательно): ";
        std::getline(std::cin, address);
        contact.setAddress(address);

        std::cout << "Введите дату рождения (ДД.ММ.ГГГГ, необязательно): ";
        std::getline(std::cin, birth);
        if (!birth.empty()) contact.setBirthDate(birth);

        phoneBook.addContact(contact);
        std::cout << "Контакт успешно добавлен.\n";
    }
    catch (const std::exception& e) {
        std::cerr << "Ошибка: " << e.what() << "\n";
    }
}

int main() {
    SetConsoleCP(1251);
    SetConsoleOutputCP(1251);
    setlocale(LC_ALL, "Russian");

    // Создаем телефонную книгу с использованием БД по умолчанию
    PhoneBook phoneBook("phonebook.txt", true, false);

    int mainChoice = 0;

    while (true) {
        displayMainMenu();
        std::cin >> mainChoice;
        std::cin.ignore();

        switch (mainChoice) {
        case 1: { // Работа с контактами
            int contactChoice = 0;
            while (true) {
                displayContactsMenu();
                std::cin >> contactChoice;
                std::cin.ignore();

                switch (contactChoice) {
                case 1: // Добавить контакт
                    addContactMenu(phoneBook);
                    break;
                case 2: // Посмотреть все
                    phoneBook.displayAll();
                    break;
                case 3: { // Поиск
                    std::string name;
                    std::cout << "Введите имя для поиска: ";
                    std::getline(std::cin, name);
                    auto results = phoneBook.searchByName(name);
                    if (results.empty()) {
                        std::cout << "Контакты не найдены.\n";
                    }
                    else {
                        for (const auto& contact : results) {
                            std::cout << contact.toString() << "\n\n";
                        }
                    }
                    break;
                }
                case 4: { // Удалить
                    phoneBook.displayAll();
                    std::cout << "Введите индекс для удаления: ";
                    size_t index;
                    std::cin >> index;
                    phoneBook.removeContact(index);
                    std::cout << "Контакт удален.\n";
                    break;
                }
                case 5: // Сортировать
                    phoneBook.sortByLastName();
                    std::cout << "Отсортировано по фамилии.\n";
                    break;
                case 6: // Назад
                    goto back_to_main;
                default:
                    std::cout << "Неверный вариант.\n";
                }
            }
        back_to_main:
            break;
        }
        case 2: { // Настройки хранилища
            int storageChoice = 0;
            while (true) {
                displayStorageMenu();
                std::cin >> storageChoice;
                std::cin.ignore();

                switch (storageChoice) {
                case 1: // Использовать файл
                    phoneBook.setStorageMode(false, false);
                    std::cout << "Режим хранения: только файл\n";
                    break;
                case 2: // Использовать БД
                    phoneBook.setStorageMode(true, false);
                    std::cout << "Режим хранения: только база данных\n";
                    break;
                case 3: // Использовать оба
                    phoneBook.setStorageMode(true, true);
                    std::cout << "Режим хранения: файл + БД (синхронизация)\n";
                    break;
                case 4: // Мигрировать
                    phoneBook.migrateToDatabase();
                    break;
                case 5: // Назад
                    goto back_to_main2;
                default:
                    std::cout << "Неверный вариант.\n";
                }
            }
        back_to_main2:
            break;
        }
        case 3: // Выход
            std::cout << "До свидания!\n";
            return 0;
        default:
            std::cout << "Неверный вариант.\n";
        }
    }

    return 0;
}