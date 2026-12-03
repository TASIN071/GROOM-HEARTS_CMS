#ifndef LOGIN_AND_SIGNUP_H
#define LOGIN_AND_SIGNUP_H

#define USERS_FILE "users.csv"
#define USERS_EXCEL_FILE "users_excel.xls"
#define MAX_USERS 200

typedef struct {
    char email[60];
    char name[50];
    char phone[25];
    char role[20];               // Admin, Staff, Client
    char encryptedPassword[100]; // Hex Encrypted Password
    char password[50];           // Plain Password
} User;

void initUserFile();
int loginUser(User *loggedInUser);
void registerClient();
void registerStaff();
void listAllStaff();
int isStaffEmail(const char *email);

#endif
