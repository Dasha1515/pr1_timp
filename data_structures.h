#ifndef DATA_STRUCTURES_H
#define DATA_STRUCTURES_H

#include <string>
#include <vector>
using namespace std;

enum class Role { User, Administrator };

struct User {
    int id;
    string username;
    string password;
    Role role;
    string email;
    string phone;
    string fullName;
    string profilePhoto;
    
    User() : id(0), role(Role::User) {}
};

struct Document {
    int id;
    string filename;
    string uploadDate;
    string ownerUsername;
    int applicationId;
    
    Document() : id(0), applicationId(0) {}
};

struct Application {
    int id;
    string username;
    string fullName;
    string serviceType;
    string status;
    string submissionDate;
    string details;
    string passportData;
    string address;
    string phone;
    vector<int> documentIds;
    string result;
    double cost;
    
    Application() : id(0), cost(0.0) {}
};

struct AuditEntry {
    string timestamp;
    string action;
    string username;
    string details;
};

#endif
