#ifndef BUSINESS_LOGIC_H
#define BUSINESS_LOGIC_H

#include "data_access.h"
using namespace std;

class RoleAccess {
    DataAccess* db;
public:
    explicit RoleAccess(DataAccess* d) : db(d) {}
    
    bool isAdministrator(const string& username) const {
        User* u = db->findUser(username);
        return u && u->role == Role::Administrator;
    }
    
    bool isRegularUser(const string& username) const {
        User* u = db->findUser(username);
        return u && u->role == Role::User;
    }
};

class AccessManager {
    DataAccess* db;
public:
    AccessManager(DataAccess* d) : db(d) {}
    
    bool registerUser(string login, string pass, string email, string phone, string fullName) {
        if (pass.length() < 6) return false;
        if (email.find('@') == string::npos) return false;
        
        User u; u.username = login; u.password = pass; 
        u.email = email; u.phone = phone; u.fullName = fullName;
        u.role = Role::User;
        return db->addUser(u);
    }
    
    bool login(string login, string pass, string& username, Role& role) {
        if (auto* u = db->findUser(login)) {
            if (u->password == pass) {
                username = u->username; role = u->role;
                return true;
            }
        }
        return false;
    }
};

class ProfileManager {
    DataAccess* db;
public:
    ProfileManager(DataAccess* d) : db(d) {}
    
    User* getUserProfile(string username) {
        return db->findUser(username);
    }
    
    void editProfile(string username, string email, string phone, string fullName, string photo) {
        db->updateUser(username, email, phone, fullName, photo);
    }
    
    vector<Document> documentsForUser(const string& username) const {
        return db->getUserDocs(username);
    }
};

class FileManager {
    DataAccess* db;
public:
    FileManager(DataAccess* d) : db(d) {}
    
    void uploadFile(string username, string filename) {
        Document d; d.filename = filename; d.ownerUsername = username;
        db->addDocument(d);
    }
    
    vector<Document> getUserDocuments(string username) {
        return db->getUserDocs(username);
    }
    
    bool linkFile(int fileId, int appId, string username) {
        return db->linkDocToApp(fileId, appId, username);
    }
};

class RequestManager {
    DataAccess* db;
    RoleAccess* roles;
public:
    RequestManager(DataAccess* d, RoleAccess* r) : db(d), roles(r) {}
    
    bool submitRequest(string username, string service, string details, 
                      string fullName, string passport, string address, string phone) {
        if (!roles->isRegularUser(username)) return false;
        
        Application a; 
        a.username = username;
        a.fullName = fullName;
        a.serviceType = service;
        a.details = details;
        a.passportData = passport;
        a.address = address;
        a.phone = phone;
        a.status = "подано"; 
        a.cost = db->getPrice(service);
        db->addApplication(a);
        return true;
    }
    
    vector<Application> getUserRequests(string username) {
        return db->getUserApps(username);
    }
    
    vector<Application> getAllRequests(string requester) {
        if (!roles->isAdministrator(requester)) return vector<Application>();
        return db->getAllApps();
    }
    
    bool updateStatus(int id, string status, string admin) {
        if (!roles->isAdministrator(admin)) return false;
        return db->updateAppStatus(id, status, admin);
    }
    
    bool addResult(int id, string result, string admin) {
        if (!roles->isAdministrator(admin)) return false;
        return db->setAppResult(id, result, admin);
    }
    
    vector<string> getServices() { return db->getServices(); }
    double getPrice(string s) { return db->getPrice(s); }
};

class AuditManager {
    DataAccess* db;
    RoleAccess* roles;
public:
    AuditManager(DataAccess* d, RoleAccess* r) : db(d), roles(r) {}
    
    vector<AuditEntry> getUserHistory(string username) {
        return db->getUserAudit(username);
    }
    
    vector<AuditEntry> getAllAudit(string requester) {
        if (!roles->isAdministrator(requester)) return vector<AuditEntry>();
        return db->getAllAudit();
    }
};

struct BusinessLogicChain {
    RoleAccess roles;
    AccessManager access;
    ProfileManager profile;
    FileManager files;
    RequestManager requests;
    AuditManager audit;

    explicit BusinessLogicChain(DataAccess* db)
        : roles(db)
        , access(db)
        , profile(db)
        , files(db)
        , requests(db, &roles)
        , audit(db, &roles) {}
};

class ServiceScenarioChain {
    RequestManager* requests;
    FileManager* files;
    ProfileManager* profile;
    AuditManager* audit;
public:
    ServiceScenarioChain(RequestManager* r, FileManager* f, ProfileManager* p, AuditManager* a)
        : requests(r), files(f), profile(p), audit(a) {}

    bool step_submitApplication(const string& username, const string& service, const string& details,
        const string& fullName, const string& passport, const string& address, const string& phone) {
        return requests->submitRequest(username, service, details, fullName, passport, address, phone);
    }

    bool step_attachDocument(int docId, int appId, const string& username) {
        return files->linkFile(docId, appId, username);
    }

    User* step_profile(const string& username) {
        return profile->getUserProfile(username);
    }

    vector<AuditEntry> step_auditHistory(const string& username) {
        return audit->getUserHistory(username);
    }

    int lastApplicationIdForUser(const string& username) {
        auto apps = requests->getUserRequests(username);
        return apps.empty() ? 0 : apps.back().id;
    }
};

#endif
