#ifndef DATA_ACCESS_H
#define DATA_ACCESS_H

#include "data_structures.h"
#include <vector>
#include <algorithm>
#include <ctime>
#include <string>
using namespace std;

class DataAccess {
private:
    vector<User> users;
    vector<Application> applications;
    vector<Document> documents;
    vector<AuditEntry> auditLog;

    string getTime() const {
        time_t now = time(nullptr);
        char buf[20];
        strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M", localtime(&now));
        return string(buf);
    }

    int nextUserId() const {
        int maxId = 0;
        for (const auto& u : users) maxId = max(maxId, u.id);
        return maxId + 1;
    }

    int nextApplicationId() const {
        int maxId = 100;
        for (const auto& a : applications) maxId = max(maxId, a.id);
        return maxId + 1;
    }

    int nextDocumentId() const {
        int maxId = 0;
        for (const auto& d : documents) maxId = max(maxId, d.id);
        return maxId + 1;
    }

public:
    DataAccess() {
        User admin;
        admin.id = 1;
        admin.username = "admin";
        admin.password = "admin123";
        admin.role = Role::Administrator;
        admin.email = "admin@system.com";
        admin.phone = "+70000000000";
        admin.fullName = "Администратор Системы";
        users.push_back(admin);

        User user;
        user.id = 2;
        user.username = "user";
        user.password = "user123";
        user.role = Role::User;
        user.email = "user@mail.com";
        user.phone = "+71111111111";
        user.fullName = "Иванов Иван Иванович";
        users.push_back(user);

        Application a1;
        a1.id = 101;
        a1.username = "user";
        a1.fullName = "Иванов Иван Иванович";
        a1.serviceType = "Справка";
        a1.status = "подано";
        a1.submissionDate = "2024-12-01";
        a1.details = "С места работы";
        a1.passportData = "4510 123456";
        a1.address = "г. Москва, ул. Ленина, д.1";
        a1.phone = "+71111111111";
        a1.cost = 200;
        applications.push_back(a1);

        Application a2;
        a2.id = 102;
        a2.username = "user";
        a2.fullName = "Иванов Иван Иванович";
        a2.serviceType = "Загранпаспорт";
        a2.status = "в обработке";
        a2.submissionDate = "2024-12-02";
        a2.details = "Новый загранпаспорт";
        a2.passportData = "4510 123456";
        a2.address = "г. Москва, ул. Ленина, д.1";
        a2.phone = "+71111111111";
        a2.cost = 5000;
        applications.push_back(a2);

        Document d1;
        d1.id = 1;
        d1.filename = "pasport.pdf";
        d1.uploadDate = "2024-12-01 10:30";
        d1.ownerUsername = "user";
        d1.applicationId = 101;
        documents.push_back(d1);

        Document d2;
        d2.id = 2;
        d2.filename = "photo.jpg";
        d2.uploadDate = "2024-12-02 14:15";
        d2.ownerUsername = "user";
        d2.applicationId = 0;
        documents.push_back(d2);
    }

    void addAuditEntry(const string& username, const string& action, const string& details) {
        AuditEntry entry;
        entry.timestamp = getTime();
        entry.action = action;
        entry.username = username;
        entry.details = details;
        auditLog.push_back(entry);
    }
    
    User* findUser(const string& username) {
        for (auto& u : users) if (u.username == username) return &u;
        return nullptr;
    }
    
    bool addUser(const User& u) {
        if (findUser(u.username)) return false;

        User nu = u;
        nu.id = nextUserId();

        users.push_back(nu);
        addAuditEntry(u.username, "REGISTER", "Новый пользователь: " + u.fullName);
        return true;
    }
    
    void updateUser(const string& username, const string& email, const string& phone, const string& fullName, const string& photo) {
        if (auto* u = findUser(username)) {
            if (!email.empty()) u->email = email;
            if (!phone.empty()) u->phone = phone;
            if (!fullName.empty()) u->fullName = fullName;
            if (!photo.empty()) u->profilePhoto = photo;

            addAuditEntry(username, "PROFILE_UPDATE", "Профиль обновлен");
        }
    }
    
    void addApplication(const Application& a) {
        Application na = a;
        na.id = nextApplicationId();
        na.submissionDate = getTime();

        applications.push_back(na);
        addAuditEntry(na.username, "APPLICATION_SUBMIT", "Услуга: " + na.serviceType + ", ФИО: " + na.fullName);
    }
    
    vector<Application> getUserApps(const string& username) {
        vector<Application> res;
        for (auto& a : applications) if (a.username == username) res.push_back(a);
        return res;
    }
    
    vector<Application> getAllApps() { return applications; }
    
    Application* findApp(int id) {
        for (auto& a : applications) if (a.id == id) return &a;
        return nullptr;
    }
    
    bool updateAppStatus(int id, const string& status, const string& admin) {
        if (auto* a = findApp(id)) {
            a->status = status;
            addAuditEntry(admin, "STATUS_CHANGE", "Заявление " + to_string(id) + " -> " + status);
            return true;
        }
        return false;
    }
    
    bool setAppResult(int id, const string& result, const string& admin) {
        if (auto* a = findApp(id)) {
            a->result = result;
            a->status = "выполнено";
            addAuditEntry(admin, "APPLICATION_COMPLETE", "Заявление " + to_string(id));
            return true;
        }
        return false;
    }
    
    void addDocument(const Document& d) {
        Document nd = d;
        nd.id = nextDocumentId();
        nd.uploadDate = getTime();

        documents.push_back(nd);
    }
    
    vector<Document> getUserDocs(const string& username) {
        vector<Document> res;
        for (auto& d : documents) if (d.ownerUsername == username) res.push_back(d);
        return res;
    }
    
    bool linkDocToApp(int docId, int appId, const string& username) {
        for (auto& d : documents) {
            if (d.id == docId && d.ownerUsername == username) {
                d.applicationId = appId;
                addAuditEntry(username, "DOCUMENT_LINK", "Документ " + to_string(docId) + " к заявлению " + to_string(appId));
                return true;
            }
        }
        return false;
    }
    
    vector<AuditEntry> getUserAudit(const string& username) {
        vector<AuditEntry> res;
        for (auto& e : auditLog) if (e.username == username) res.push_back(e);
        return res;
    }
    
    vector<AuditEntry> getAllAudit() { return auditLog; }
    
    vector<string> getServices() {
        return {"Справка", "Выписка", "Загранпаспорт", "Смена паспорта", 
                "Регистрация", "Налоговый вычет"};
    }
    
    double getPrice(const string& s) {
        if (s == "Справка") return 200;
        if (s == "Выписка") return 350;
        if (s == "Загранпаспорт") return 5000;
        if (s == "Смена паспорта") return 3500;
        if (s == "Регистрация") return 1000;
        return 0;
    }
};

#endif
