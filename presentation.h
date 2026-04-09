#ifndef PRESENTATION_H
#define PRESENTATION_H

#include "business_logic.h"
#include <iostream>
#include <limits>
using namespace std;

class Presentation {
private:
    AccessManager* auth;
    ProfileManager* profile;
    FileManager* files;
    RequestManager* requests;
    AuditManager* audit;
    ServiceScenarioChain* scenario;

    string activeUser;
    Role activeRole;
    bool loggedIn;

    void clearInput() {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }

    bool sessionIsAdministrator() const { return activeRole == Role::Administrator; }
    bool sessionIsRegularUser() const { return activeRole == Role::User; }

public:
    Presentation(
        AccessManager* authManager,
        ProfileManager* profileManager,
        FileManager* fileManager,
        RequestManager* requestManager,
        AuditManager* auditManager,
        ServiceScenarioChain* scenarioChain
    )
        : auth(authManager)
        , profile(profileManager)
        , files(fileManager)
        , requests(requestManager)
        , audit(auditManager)
        , scenario(scenarioChain)
        , activeRole(Role::User)
        , loggedIn(false) {}

    void showMainMenu() {
        int choice;

        do {
            cout << "\n";
            cout << "   БЕЗОПАСНОСТЬ ЭЛЕКТРОННЫХ УСЛУГ\n";
            cout << "\n";
            if (loggedIn) {
                cout << "Пользователь: " << activeUser;
                if (sessionIsAdministrator()) cout << " (Админ)";
                cout << "\n";
            }

            cout << "1. Войти / Зарегистрироваться\n";
            if (loggedIn) {
                cout << "2. Личный кабинет\n";
                cout << "3. Мои документы\n";
                if (sessionIsRegularUser()) {
                    cout << "4. Заявления\n";
                    cout << "5. Журнал действий\n";
                } else {
                    cout << "4. Управление\n";
                }
            }
            cout << "0. Выход\nВыбор: ";
            cin >> choice;
            clearInput();

            if (!loggedIn) {
                if (choice == 1) {
                    cout << "\n1. Вход\n2. Регистрация\nВыбор: ";
                    int sub; cin >> sub; clearInput();
                    if (sub == 1) {
                        string login, pass;
                        cout << "Логин: "; getline(cin, login);
                        cout << "Пароль: "; getline(cin, pass);
                        if (auth->login(login, pass, activeUser, activeRole)) {
                            loggedIn = true;
                            cout << "Добро пожаловать!\n";
                        } else cout << "Ошибка входа\n";
                    } else if (sub == 2) {
                        string l, p, e, ph, f;
                        cout << "Логин: "; getline(cin, l);
                        cout << "Пароль: "; getline(cin, p);
                        cout << "Email: "; getline(cin, e);
                        cout << "Телефон: "; getline(cin, ph);
                        cout << "ФИО: "; getline(cin, f);
                        if (auth->registerUser(l, p, e, ph, f)) cout << "Регистрация успешна\n";
                        else cout << "Ошибка регистрации\n";
                    }
                }
            } else if (sessionIsRegularUser()) {
                if (choice == 2) {
                    User* u = profile->getUserProfile(activeUser);
                    if (u) {
                        cout << "\nЛогин: " << u->username;
                        cout << "\nФИО: " << u->fullName;
                        cout << "\nEmail: " << u->email;
                        cout << "\nТелефон: " << u->phone << "\n";
                        auto profDocs = profile->documentsForUser(activeUser);
                        cout << "Документов в системе (по этой учётной записи): " << profDocs.size() << "\n";
                        if (!profDocs.empty()) {
                            cout << "Файлы: ";
                            for (size_t i = 0; i < profDocs.size() && i < 6; i++) {
                                if (i) cout << ", ";
                                cout << profDocs[i].filename;
                            }
                            if (profDocs.size() > 6) cout << ", ...";
                            cout << "\n";
                        }
                    }
                    cout << "\n1. Редактировать\n2. Выйти из аккаунта\n0. Назад\nВыбор: ";
                    int sub; cin >> sub; clearInput();
                    if (sub == 1) {
                        string e, p, f;
                        cout << "Email: "; getline(cin, e);
                        cout << "Телефон: "; getline(cin, p);
                        cout << "ФИО: "; getline(cin, f);
                        profile->editProfile(activeUser, e, p, f, "");
                        cout << "Обновлено\n";
                    } else if (sub == 2) {
                        loggedIn = false; activeUser = ""; activeRole = Role::User;
                        cout << "Вы вышли из аккаунта\n";
                    }
                } else if (choice == 3) {
                    cout << "\n1. Загрузить\n2. Мои документы\n3. Прикрепить к заявлению\nВыбор: ";
                    int sub; cin >> sub; clearInput();
                    if (sub == 1) {
                        string f; cout << "Имя файла: "; getline(cin, f);
                        files->uploadFile(activeUser, f);
                        cout << "Загружено\n";
                    } else if (sub == 2) {
                        auto docs = files->getUserDocuments(activeUser);
                        cout << "\nМОИ ДОКУМЕНТЫ\n";
                        if (docs.empty()) cout << "Нет документов\n";
                        else for (auto& d : docs) {
                            cout << "ID: " << d.id << " | " << d.filename;
                            if (d.applicationId != 0) cout << " (заявление " << d.applicationId << ")";
                            cout << "\n";
                        }
                    } else if (sub == 3) {
                        int fid, aid;
                        cout << "ID документа: "; cin >> fid;
                        cout << "ID заявления: "; cin >> aid;
                        if (files->linkFile(fid, aid, activeUser)) cout << "Прикреплено\n";
                        else cout << "Ошибка\n";
                    }
                } else if (choice == 4) {
                    cout << "\n1. Подать\n2. Мои заявления\nВыбор: ";
                    int sub; cin >> sub; clearInput();
                    if (sub == 1) {
                        auto services = requests->getServices();
                        for (size_t i = 0; i < services.size(); i++) {
                            cout << i+1 << ". " << services[i] << " - "
                                << requests->getPrice(services[i]) << " руб.\n";
                        }
                        int s; cout << "Выберите услугу: "; cin >> s; clearInput();
                        if (s > 0 && static_cast<size_t>(s) <= services.size()) {
                            string details, fullName, passport, address, phone;
                            cout << "Детали заявления: "; getline(cin, details);
                            cout << "ФИО заявителя: "; getline(cin, fullName);
                            cout << "Паспортные данные: "; getline(cin, passport);
                            cout << "Адрес: "; getline(cin, address);
                            cout << "Контактный телефон: "; getline(cin, phone);

                            if (scenario->step_submitApplication(activeUser, services[s-1], details,
                                fullName, passport, address, phone)) {
                                cout << "Заявление подано\n";
                                int newAppId = scenario->lastApplicationIdForUser(activeUser);
                                cout << "Хотите прикрепить документ? (1-да/0-нет): ";
                                int docChoice; cin >> docChoice; clearInput();
                                if (docChoice == 1) {
                                    auto docs = files->getUserDocuments(activeUser);
                                    if (docs.empty()) {
                                        cout << "Сначала загрузите документ\n";
                                    } else {
                                        cout << "Ваши документы:\n";
                                        for (auto& d : docs) {
                                            cout << "ID: " << d.id << " | " << d.filename << "\n";
                                        }
                                        cout << "ID документа: ";
                                        int fid; cin >> fid; clearInput();
                                        if (scenario->step_attachDocument(fid, newAppId, activeUser)) {
                                            cout << "Документ прикреплен\n";
                                        }
                                    }
                                }
                                if (User* pu = scenario->step_profile(activeUser)) {
                                    cout << "\n[Цепочка сценария] Профиль: " << pu->fullName << "\n";
                                }
                                auto tail = scenario->step_auditHistory(activeUser);
                                if (!tail.empty()) {
                                    cout << "[Цепочка сценария] Последняя запись журнала: ";
                                    cout << "[" << tail.back().timestamp << "] " << tail.back().action << "\n";
                                }
                            }
                        }
                    } else if (sub == 2) {
                        auto apps = requests->getUserRequests(activeUser);
                        cout << "\nМОИ ЗАЯВЛЕНИЯ\n";
                        if (apps.empty()) cout << "Нет заявлений\n";
                        else for (auto& a : apps) {
                            cout << "\nID: " << a.id << " | " << a.serviceType;
                            cout << " | Статус: " << a.status << " | " << a.cost << " руб.";
                            cout << "\n   ФИО: " << a.fullName;
                            cout << "\n   Паспорт: " << a.passportData;
                            cout << "\n   Адрес: " << a.address;
                            cout << "\n   Телефон: " << a.phone;
                            cout << "\n   Детали: " << a.details;
                            if (!a.result.empty()) cout << "\n   Результат: " << a.result;

                            auto docs = files->getUserDocuments(activeUser);
                            bool hasDocs = false;
                            for (auto& d : docs) {
                                if (d.applicationId == a.id) {
                                    if (!hasDocs) cout << "\n   Прикрепленные документы:";
                                    cout << "\n      " << d.filename;
                                    hasDocs = true;
                                }
                            }
                            cout << "\n";
                        }
                    }
                } else if (choice == 5) {
                    auto entries = audit->getUserHistory(activeUser);
                    cout << "\nИСТОРИЯ\n";
                    if (entries.empty()) cout << "Нет записей\n";
                    else for (auto& e : entries) {
                        cout << "[" << e.timestamp << "] " << e.action << " | " << e.details << "\n";
                    }
                }
            } else {
                if (choice == 2) {
                    User* u = profile->getUserProfile(activeUser);
                    if (u) {
                        cout << "\nЛогин: " << u->username;
                        cout << "\nФИО: " << u->fullName;
                        cout << "\nEmail: " << u->email;
                        cout << "\nТелефон: " << u->phone << "\n";
                        auto profDocs = profile->documentsForUser(activeUser);
                        cout << "Документов в системе (по этой учётной записи): " << profDocs.size() << "\n";
                        if (!profDocs.empty()) {
                            cout << "Файлы: ";
                            for (size_t i = 0; i < profDocs.size() && i < 6; i++) {
                                if (i) cout << ", ";
                                cout << profDocs[i].filename;
                            }
                            if (profDocs.size() > 6) cout << ", ...";
                            cout << "\n";
                        }
                    }
                    cout << "\n1. Редактировать\n2. Выйти из аккаунта\n0. Назад\nВыбор: ";
                    int sub; cin >> sub; clearInput();
                    if (sub == 1) {
                        string e, p, f;
                        cout << "Email: "; getline(cin, e);
                        cout << "Телефон: "; getline(cin, p);
                        cout << "ФИО: "; getline(cin, f);
                        profile->editProfile(activeUser, e, p, f, "");
                        cout << "Обновлено\n";
                    } else if (sub == 2) {
                        loggedIn = false; activeUser = ""; activeRole = Role::User;
                        cout << "Вы вышли из аккаунта\n";
                    }
                } else if (choice == 3) {
                    cout << "\n1. Загрузить\n2. Мои документы\nВыбор: ";
                    int sub; cin >> sub; clearInput();
                    if (sub == 1) {
                        string f; cout << "Имя файла: "; getline(cin, f);
                        files->uploadFile(activeUser, f);
                        cout << "Загружено\n";
                    } else if (sub == 2) {
                        auto docs = files->getUserDocuments(activeUser);
                        cout << "\nМОИ ДОКУМЕНТЫ\n";
                        if (docs.empty()) cout << "Нет документов\n";
                        else for (auto& d : docs) {
                            cout << "ID: " << d.id << " | " << d.filename;
                            if (d.applicationId != 0) cout << " (заявление " << d.applicationId << ")";
                            cout << "\n";
                        }
                    }
                } else if (choice == 4) {
                    cout << "\n1. Все заявления\n2. Изменить статус\n3. Полный журнал\nВыбор: ";
                    int sub; cin >> sub; clearInput();
                    if (sub == 1) {
                        auto apps = requests->getAllRequests(activeUser);
                        cout << "\nВСЕ ЗАЯВЛЕНИЯ\n";
                        for (auto& a : apps) {
                            cout << "\nID: " << a.id << " | " << a.username;
                            cout << " | " << a.serviceType << " | " << a.status;
                            cout << "\n   ФИО: " << a.fullName;
                            cout << "\n   Паспорт: " << a.passportData;
                            cout << "\n   Адрес: " << a.address;
                            cout << "\n   Телефон: " << a.phone << "\n";
                        }
                    } else if (sub == 2) {
                        int id; string status;
                        cout << "ID заявления: "; cin >> id; clearInput();
                        cout << "Новый статус: "; getline(cin, status);
                        if (requests->updateStatus(id, status, activeUser)) {
                            cout << "Статус обновлен\n";
                        } else cout << "Ошибка\n";
                    } else if (sub == 3) {
                        auto entries = audit->getAllAudit(activeUser);
                        cout << "\nПОЛНЫЙ ЖУРНАЛ\n";
                        if (entries.empty()) cout << "Нет записей\n";
                        else for (auto& e : entries) {
                            cout << "[" << e.timestamp << "] " << e.username;
                            cout << " | " << e.action << " | " << e.details << "\n";
                        }
                    }
                }
            }
        } while (choice != 0);
    }
};

#endif
