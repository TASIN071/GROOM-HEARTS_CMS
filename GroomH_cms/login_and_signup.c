#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#ifdef _WIN32
#include <conio.h>
#endif
#include "login_and_signup.h"
#include "screen_and_password.h"

static User userList[MAX_USERS];

// পাসওয়ার্ডকে Hex ফরম্যাটে এনক্রিপ্ট করার ফাংশন
static void encodePasswordHex(const char *plain, char *encrypted) {
    const char *key = "GROOMHEARTS";
    int keyLen = (int)strlen(key);
    int i;

    for (i = 0; plain[i] != '\0' && i < 45; i++) {
        unsigned char enc = (unsigned char)plain[i] ^ (unsigned char)key[i % keyLen];
        sprintf(encrypted + (i * 2), "%02X", enc);
    }
    encrypted[i * 2] = '\0';
}

// পাসওয়ার্ড ইনপুট ফাংশন: Tab চাপলে আসল পাসওয়ার্ড Show এবং স্টার (*) দিয়ে Hide হবে
static void readPasswordWithToggle(const char *prompt, char *password, int maxLen) {
#ifdef _WIN32
    int i = 0;
    int show = 0; // 0 = স্টার (*) দিয়ে হাইড থাকবে, 1 = আসল পাসওয়ার্ড দেখাবে
    int ch;

    printf("%s", prompt);
    while (1) {
        ch = _getch();
        if (ch == 13 || ch == 10) { // Enter চাপলে ইনপুট শেষ
            break;
        } else if (ch == 9) { // Tab চাপলে Show / Hide পরিবর্তন হবে
            show = !show;
            printf("\r%s", prompt);
            for (int j = 0; j < i; j++) {
                printf("%c", show ? password[j] : '*');
            }
        } else if (ch == 8) { // Backspace চাপলে এক অক্ষর মুছবে
            if (i > 0) {
                i--;
                printf("\b \b");
            }
        } else if (ch == 0 || ch == 224) { // Arrow বা Function key স্কিপ করবে
            _getch();
        } else if (i < maxLen - 1 && isprint((unsigned char)ch)) {
            password[i++] = (char)ch;
            printf("%c", show ? (char)ch : '*');
        }
    }
    password[i] = '\0';
    printf("\n");
#else
    printf("%s", prompt);
    fgets(password, maxLen, stdin);
#endif
    sanitizeCSV(password);
}

// ভ্যালিড ইমেইল যাচাই করার ফাংশন (ভ্যালিড হলে 1, না হলে 0)
static int isValidEmail(const char *email) {
    int len = (int)strlen(email);
    if (len < 6) return 0; // ন্যূনতম ৬ অক্ষর (যেমন: a@b.co)

    int atCount = 0;
    int atPos = -1;
    int lastDotPos = -1;

    for (int i = 0; i < len; i++) {
        unsigned char ch = (unsigned char)email[i];

        if (!(isalnum(ch) || ch == '@' || ch == '.' || ch == '_' || ch == '-' || ch == '+')) {
            return 0;
        }
        if (ch == '.' && i > 0 && email[i - 1] == '.') {
            return 0;
        }
        if (ch == '@') {
            atCount++;
            atPos = i;
        } else if (ch == '.') {
            lastDotPos = i;
        }
    }

    if (atCount != 1 || atPos < 1 || atPos >= len - 4) return 0;

    if (email[0] == '.' || email[atPos - 1] == '.' ||
        email[atPos + 1] == '.' || email[atPos + 1] == '-') {
        return 0;
    }

    if (lastDotPos <= atPos + 1 || (len - lastDotPos - 1) < 2) return 0;

    for (int i = lastDotPos + 1; i < len; i++) {
        if (!isalpha((unsigned char)email[i])) return 0;
    }

    return 1;
}

// ফোন নম্বর যাচাই করার হেল্পার (কমপক্ষে ৭টি সংখ্যা থাকতে হবে)
static int isValidPhone(const char *phone) {
    int digits = 0;
    for (int i = 0; phone[i] != '\0'; i++) {
        unsigned char ch = (unsigned char)phone[i];
        if (isdigit(ch)) {
            digits++;
        } else if (ch != '+' && ch != '-' && ch != ' ') {
            return 0;
        }
    }
    return (digits >= 7 && digits <= 15);
}

// স্ট্রং পাসওয়ার্ড যাচাই করার ফাংশন (৮+ অক্ষর, বড়/ছোট হাতের অক্ষর, সংখ্যা ও বিশেষ চিহ্ন)
static int isStrongPassword(const char *pass) {
    int len = (int)strlen(pass);
    if (len < 8) return 0;

    int hasUpper = 0, hasLower = 0, hasDigit = 0, hasSpecial = 0;
    for (int i = 0; i < len; i++) {
        unsigned char ch = (unsigned char)pass[i];
        if (isupper(ch)) hasUpper = 1;
        else if (islower(ch)) hasLower = 1;
        else if (isdigit(ch)) hasDigit = 1;
        else if (ispunct(ch)) hasSpecial = 1;
    }

    return (hasUpper && hasLower && hasDigit && hasSpecial);
}

// XML-এর বিশেষ অক্ষর নিরাপদভাবে লেখার হেল্পার
static void writeUserXmlEscaped(FILE *fp, const char *str) {
    for (int i = 0; str[i] != '\0'; i++) {
        switch (str[i]) {
            case '&':  fputs("&amp;", fp);  break;
            case '<':  fputs("&lt;", fp);   break;
            case '>':  fputs("&gt;", fp);   break;
            case '"':  fputs("&quot;", fp); break;
            case '\'': fputs("&apos;", fp); break;
            default:   fputc(str[i], fp);   break;
        }
    }
}

// ৬-কলামসহ অটো-সাইজ users_excel.xls ফাইল তৈরি করা
static void exportUsersExcel(User list[], int count) {
    FILE *fp = fopen(USERS_EXCEL_FILE, "w");
    if (fp == NULL) {
        return; // Excel ফাইল খোলা থাকলে প্রোগ্রাম ক্র্যাশ করবে না
    }

    const char *headers[6] = {
        "Email", "Name", "Phone", "Role", "EncryptedPassword", "Password"
    };
    int maxLen[6] = { 18, 14, 13, 8, 22, 12 };

    for (int i = 0; i < count; i++) {
        int lens[6] = {
            (int)strlen(list[i].email),
            (int)strlen(list[i].name),
            (int)strlen(list[i].phone),
            (int)strlen(list[i].role),
            (int)strlen(list[i].encryptedPassword),
            (int)strlen(list[i].password)
        };
        for (int j = 0; j < 6; j++) {
            if (lens[j] > maxLen[j]) maxLen[j] = lens[j];
        }
    }

    int colWidth[6];
    for (int j = 0; j < 6; j++) {
        colWidth[j] = maxLen[j] * 7 + 24;
        if (colWidth[j] < 75) colWidth[j] = 75;
        if (colWidth[j] > 260) colWidth[j] = 260;
    }

    fprintf(fp, "<?xml version=\"1.0\"?>\n");
    fprintf(fp, "<?mso-application progid=\"Excel.Sheet\"?>\n");
    fprintf(fp, "<Workbook xmlns=\"urn:schemas-microsoft-com:office:spreadsheet\"\n");
    fprintf(fp, " xmlns:o=\"urn:schemas-microsoft-com:office:office\"\n");
    fprintf(fp, " xmlns:x=\"urn:schemas-microsoft-com:office:excel\"\n");
    fprintf(fp, " xmlns:ss=\"urn:schemas-microsoft-com:office:spreadsheet\">\n");
    fprintf(fp, " <Styles>\n");
    fprintf(fp, "  <Style ss:ID=\"Header\">\n");
    fprintf(fp, "   <Font ss:Bold=\"1\" ss:Color=\"#FFFFFF\" ss:Size=\"11\"/>\n");
    fprintf(fp, "   <Interior ss:Color=\"#1F4E78\" ss:Pattern=\"Solid\"/>\n");
    fprintf(fp, "   <Alignment ss:Horizontal=\"Center\" ss:Vertical=\"Center\" ss:WrapText=\"1\"/>\n");
    fprintf(fp, "   <Borders>\n");
    fprintf(fp, "    <Border ss:Position=\"Bottom\" ss:LineStyle=\"Continuous\" ss:Weight=\"1\"/>\n");
    fprintf(fp, "    <Border ss:Position=\"Left\" ss:LineStyle=\"Continuous\" ss:Weight=\"1\"/>\n");
    fprintf(fp, "    <Border ss:Position=\"Right\" ss:LineStyle=\"Continuous\" ss:Weight=\"1\"/>\n");
    fprintf(fp, "    <Border ss:Position=\"Top\" ss:LineStyle=\"Continuous\" ss:Weight=\"1\"/>\n");
    fprintf(fp, "   </Borders>\n");
    fprintf(fp, "  </Style>\n");
    fprintf(fp, "  <Style ss:ID=\"Cell\">\n");
    fprintf(fp, "   <Alignment ss:Vertical=\"Center\" ss:WrapText=\"1\"/>\n");
    fprintf(fp, "   <Borders>\n");
    fprintf(fp, "    <Border ss:Position=\"Bottom\" ss:LineStyle=\"Continuous\" ss:Weight=\"1\"/>\n");
    fprintf(fp, "    <Border ss:Position=\"Left\" ss:LineStyle=\"Continuous\" ss:Weight=\"1\"/>\n");
    fprintf(fp, "    <Border ss:Position=\"Right\" ss:LineStyle=\"Continuous\" ss:Weight=\"1\"/>\n");
    fprintf(fp, "    <Border ss:Position=\"Top\" ss:LineStyle=\"Continuous\" ss:Weight=\"1\"/>\n");
    fprintf(fp, "   </Borders>\n");
    fprintf(fp, "  </Style>\n");
    fprintf(fp, " </Styles>\n");
    fprintf(fp, " <Worksheet ss:Name=\"Users\">\n");
    fprintf(fp, "  <Table>\n");

    for (int j = 0; j < 6; j++) {
        fprintf(fp, "   <Column ss:Width=\"%d\"/>\n", colWidth[j]);
    }

    fprintf(fp, "   <Row ss:Height=\"24\">\n");
    for (int j = 0; j < 6; j++) {
        fprintf(fp, "    <Cell ss:StyleID=\"Header\"><Data ss:Type=\"String\">%s</Data></Cell>\n", headers[j]);
    }
    fprintf(fp, "   </Row>\n");

    for (int i = 0; i < count; i++) {
        const char *fields[6] = {
            list[i].email, list[i].name, list[i].phone,
            list[i].role, list[i].encryptedPassword, list[i].password
        };
        fprintf(fp, "   <Row ss:Height=\"20\">\n");
        for (int j = 0; j < 6; j++) {
            fprintf(fp, "    <Cell ss:StyleID=\"Cell\"><Data ss:Type=\"String\">");
            writeUserXmlEscaped(fp, fields[j]);
            fprintf(fp, "</Data></Cell>\n");
        }
        fprintf(fp, "   </Row>\n");
    }

    fprintf(fp, "  </Table>\n");
    fprintf(fp, " </Worksheet>\n");
    fprintf(fp, "</Workbook>\n");
    fclose(fp);
}

static int loadUsers(User list[], int maxCount) {
    FILE *fp = fopen(USERS_FILE, "r");
    if (fp == NULL) return 0;

    char line[512];
    fgets(line, sizeof(line), fp); // Header স্কিপ

    int count = 0;
    while (count < maxCount && fgets(line, sizeof(line), fp)) {
        line[strcspn(line, "\r\n")] = 0;
        User *u = &list[count];
        if (sscanf(line, "%59[^,],%49[^,],%24[^,],%19[^,],%99[^,],%49[^\r\n]",
                   u->email, u->name, u->phone, u->role,
                   u->encryptedPassword, u->password) == 6) {
            count++;
        }
    }
    fclose(fp);
    return count;
}

static void syncUsersExcel() {
    int count = loadUsers(userList, MAX_USERS);
    exportUsersExcel(userList, count);
}

static int emailExists(const char *email) {
    int count = loadUsers(userList, MAX_USERS);
    for (int i = 0; i < count; i++) {
        if (strcmp(userList[i].email, email) == 0) {
            return 1;
        }
    }
    return 0;
}

// প্রোগ্রাম চালু হলে users.csv না থাকলে ডিফল্ট Admin ও Staff অ্যাকাউন্ট তৈরি করা
void initUserFile() {
    FILE *fp = fopen(USERS_FILE, "r");
    if (fp == NULL) {
        fp = fopen(USERS_FILE, "w");
        if (fp != NULL) {
            char encAdmin[100], encStaff1[100], encStaff2[100];
            encodePasswordHex("adminME111@", encAdmin);
            encodePasswordHex("Staff111@", encStaff1);
            encodePasswordHex("Staff222@", encStaff2);

            fprintf(fp, "Email,Name,Phone,Role,EncryptedPassword,Password\n");
            fprintf(fp, "groomadmin@gmail.com,Groom Hearts Admin,01570228788,Admin,%s,adminME111@\n", encAdmin);
            fprintf(fp, "staff1@groomhearts.com,Nusrat Support,01700000001,Staff,%s,Staff111@\n", encStaff1);
            fprintf(fp, "staff2@groomhearts.com,Tanvir Support,01700000002,Staff,%s,Staff222@\n", encStaff2);
            fclose(fp);
        }
    } else {
        fclose(fp);
    }
    syncUsersExcel();
}

// লগইন ফাংশন (Client / Staff / Admin) - ভ্যালিড ইমেইল চেক ও ডেমোসহ
int loginUser(User *loggedInUser) {
    char email[60], password[50];

    clearScreen();
    printf("============================================================\n");
    printf("                 GROOM HEARTS | USER LOGIN\n");
    printf("============================================================\n");

    while (1) {
        printf("Enter Email (e.g., example@gmail.com) : ");
        fgets(email, sizeof(email), stdin);
        sanitizeCSV(email);

        if (strcmp(email, "0") == 0) {
            printf("\nLogin cancelled.\n");
            return 0;
        }
        if (!isValidEmail(email)) {
            printf("[ERROR] Invalid email format! Please enter a valid email (e.g., example@gmail.com).\n\n");
            continue;
        }
        break;
    }

    readPasswordWithToggle("Enter Password [Tab: Show/Hide]       : ", password, sizeof(password));

    int count = loadUsers(userList, MAX_USERS);
    for (int i = 0; i < count; i++) {
        if (strcmp(userList[i].email, email) == 0 &&
            strcmp(userList[i].password, password) == 0) {
            *loggedInUser = userList[i];
            printf("\n[SUCCESS] Login successful! Welcome, %s (%s).\n",
                   loggedInUser->name, loggedInUser->role);
            return 1;
        }
    }

    printf("\n[ERROR] Invalid email or password!\n");
    return 0;
}

// নতুন ক্লায়েন্ট রেজিস্ট্রেশন (Phone + EncryptedPassword + Password সহ)
void registerClient() {
    char name[50], email[60], phone[25], password[50], encPass[100];

    clearScreen();
    printf("============================================================\n");
    printf("             GROOM HEARTS | CLIENT REGISTRATION\n");
    printf("============================================================\n");

    printf("Enter Full Name                  : ");
    fgets(name, sizeof(name), stdin);
    sanitizeCSV(name);
    if (strlen(name) == 0) {
        printf("\n[ERROR] Name cannot be empty!\n");
        return;
    }

    printf("\n[Valid Email Format Demo : example@gmail.com / user.name@yahoo.com]\n");
    while (1) {
        printf("Enter Valid Email (0 to cancel)  : ");
        fgets(email, sizeof(email), stdin);
        sanitizeCSV(email);

        if (strcmp(email, "0") == 0) {
            printf("\nRegistration cancelled.\n");
            return;
        }
        if (!isValidEmail(email)) {
            printf("[ERROR] Invalid email format! Follow the demo (e.g., example@gmail.com).\n");
            continue;
        }
        if (emailExists(email)) {
            printf("[ERROR] This email is already registered! Try another.\n");
            continue;
        }
        break;
    }

    while (1) {
        printf("Enter Phone Number               : ");
        fgets(phone, sizeof(phone), stdin);
        sanitizeCSV(phone);

        if (!isValidPhone(phone)) {
            printf("[ERROR] Invalid phone number! Enter 7 to 15 digits (e.g., 01712345678).\n");
            continue;
        }
        break;
    }

    printf("\n--- Strong Password Suggestions (8+ chars, A-Z, a-z, 0-9, @#$!) ---\n");
    while (1) {
        readPasswordWithToggle("Create Password [Tab: Show/Hide] : ", password, sizeof(password));

        if (!isStrongPassword(password)) {
            printf("[WEAK PASSWORD] Must be 8+ chars with Uppercase, Lowercase, Number & Symbol (@#$!).\n");
            continue;
        }
        break;
    }

    encodePasswordHex(password, encPass);

    FILE *fp = fopen(USERS_FILE, "a");
    if (fp == NULL) {
        printf("\n[ERROR] Could not open %s!\n", USERS_FILE);
        return;
    }

    fprintf(fp, "%s,%s,%s,Client,%s,%s\n", email, name, phone, encPass, password);
    fclose(fp);
    syncUsersExcel();

    printf("\n[SUCCESS] Client account registered successfully! You can now login.\n");
}

// অ্যাডমিন কর্তৃক নতুন সাপোর্ট স্টাফ যোগ করা (Phone + EncryptedPassword + Password সহ)
void registerStaff() {
    char name[50], email[60], phone[25], password[50], encPass[100];

    clearScreen();
    printf("============================================================\n");
    printf("            GROOM HEARTS | ADD SUPPORT STAFF\n");
    printf("============================================================\n");

    printf("Enter Staff Full Name            : ");
    fgets(name, sizeof(name), stdin);
    sanitizeCSV(name);
    if (strlen(name) == 0) {
        printf("\n[ERROR] Name cannot be empty!\n");
        return;
    }

    printf("\n[Valid Email Format Demo : staff@groomhearts.com / agent.name@gmail.com]\n");
    while (1) {
        printf("Enter Staff Email (0 to cancel)  : ");
        fgets(email, sizeof(email), stdin);
        sanitizeCSV(email);

        if (strcmp(email, "0") == 0) {
            printf("\nStaff creation cancelled.\n");
            return;
        }
        if (!isValidEmail(email)) {
            printf("[ERROR] Invalid email format! Follow the demo (e.g., staff@groomhearts.com).\n");
            continue;
        }
        if (emailExists(email)) {
            printf("[ERROR] This email is already registered! Try another.\n");
            continue;
        }
        break;
    }

    while (1) {
        printf("Enter Staff Phone Number         : ");
        fgets(phone, sizeof(phone), stdin);
        sanitizeCSV(phone);

        if (!isValidPhone(phone)) {
            printf("[ERROR] Invalid phone number! Enter 7 to 15 digits (e.g., 01712345678).\n");
            continue;
        }
        break;
    }

    printf("\n--- Strong Password Suggestions (8+ chars, A-Z, a-z, 0-9, @#$!) ---\n");
    while (1) {
        readPasswordWithToggle("Set Password [Tab: Show/Hide]    : ", password, sizeof(password));

        if (!isStrongPassword(password)) {
            printf("[WEAK PASSWORD] Must be 8+ chars with Uppercase, Lowercase, Number & Symbol (@#$!).\n");
            continue;
        }
        break;
    }

    encodePasswordHex(password, encPass);

    FILE *fp = fopen(USERS_FILE, "a");
    if (fp == NULL) {
        printf("\n[ERROR] Could not open %s!\n", USERS_FILE);
        return;
    }

    fprintf(fp, "%s,%s,%s,Staff,%s,%s\n", email, name, phone, encPass, password);
    fclose(fp);
    syncUsersExcel();

    printf("\n[SUCCESS] Support Staff '%s' added successfully!\n", name);
}

// সব সাপোর্ট স্টাফের তালিকা দেখানো
void listAllStaff() {
    int count = loadUsers(userList, MAX_USERS);
    int found = 0;

    printf("\n--- Registered Support Staff ---\n");
    for (int i = 0; i < count; i++) {
        if (strcmp(userList[i].role, "Staff") == 0) {
            found++;
            printf("  %d. %s | %s | %s\n", found, userList[i].name, userList[i].email, userList[i].phone);
        }
    }
    if (found == 0) {
        printf("  No support staff found. Add one from Admin Menu.\n");
    }
    printf("--------------------------------\n");
}

// ইমেইলটি বৈধ Support Staff-এর কি না তা যাচাই করা
int isStaffEmail(const char *email) {
    int count = loadUsers(userList, MAX_USERS);
    for (int i = 0; i < count; i++) {
        if (strcmp(userList[i].email, email) == 0 &&
            strcmp(userList[i].role, "Staff") == 0) {
            return 1;
        }
    }
    return 0;
}
