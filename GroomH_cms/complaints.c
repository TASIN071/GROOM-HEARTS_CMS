#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "complaints.h"
#include "screen_and_password.h"
#include "login_and_signup.h"

#define EXCEL_REPORT_FILE "complaints_excel.xls"

static Complaint complaintList[MAX_COMPLAINTS];

// XML-এর বিশেষ অক্ষর নিরাপদভাবে লেখার হেল্পার
static void writeXmlEscaped(FILE *fp, const char *str) {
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

// অটো-সাইজ কলাম ও Wrap Text সহ সাজানো Excel ফাইল তৈরি করা
static void exportExcelFromList(Complaint list[], int count) {
    FILE *fp = fopen(EXCEL_REPORT_FILE, "w");
    if (fp == NULL) {
        return; // Excel ফাইলটি খোলা থাকলে প্রোগ্রাম ক্র্যাশ করবে না
    }

    const char *headers[9] = {
        "ID", "ClientEmail", "ClientName", "Category",
        "Description", "Status", "AssignedStaff", "Reply", "Feedback"
    };

    // প্রতিটি কলামের সর্বোচ্চ লেখার দৈর্ঘ্য হিসাব করা
    int maxLen[9] = { 4, 12, 12, 10, 14, 8, 14, 10, 10 };
    for (int i = 0; i < count; i++) {
        int lens[9] = {
            6,
            (int)strlen(list[i].clientEmail),
            (int)strlen(list[i].clientName),
            (int)strlen(list[i].category),
            (int)strlen(list[i].description),
            (int)strlen(list[i].status),
            (int)strlen(list[i].assignedStaff),
            (int)strlen(list[i].reply),
            (int)strlen(list[i].feedback)
        };
        for (int j = 0; j < 9; j++) {
            if (lens[j] > maxLen[j]) maxLen[j] = lens[j];
        }
    }

    // লেখার দৈর্ঘ্য অনুযায়ী কলামের প্রস্থ (Width) ঠিক করা
    int colWidth[9];
    for (int j = 0; j < 9; j++) {
        colWidth[j] = maxLen[j] * 7 + 22;
        if (colWidth[j] < 65) colWidth[j] = 65;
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
    fprintf(fp, "   <Alignment ss:Vertical=\"Top\" ss:WrapText=\"1\"/>\n");
    fprintf(fp, "   <Borders>\n");
    fprintf(fp, "    <Border ss:Position=\"Bottom\" ss:LineStyle=\"Continuous\" ss:Weight=\"1\"/>\n");
    fprintf(fp, "    <Border ss:Position=\"Left\" ss:LineStyle=\"Continuous\" ss:Weight=\"1\"/>\n");
    fprintf(fp, "    <Border ss:Position=\"Right\" ss:LineStyle=\"Continuous\" ss:Weight=\"1\"/>\n");
    fprintf(fp, "    <Border ss:Position=\"Top\" ss:LineStyle=\"Continuous\" ss:Weight=\"1\"/>\n");
    fprintf(fp, "   </Borders>\n");
    fprintf(fp, "  </Style>\n");
    fprintf(fp, " </Styles>\n");
    fprintf(fp, " <Worksheet ss:Name=\"Complaints\">\n");
    fprintf(fp, "  <Table>\n");

    for (int j = 0; j < 9; j++) {
        fprintf(fp, "   <Column ss:Width=\"%d\"/>\n", colWidth[j]);
    }

    // হেডার সারি
    fprintf(fp, "   <Row ss:Height=\"24\">\n");
    for (int j = 0; j < 9; j++) {
        fprintf(fp, "    <Cell ss:StyleID=\"Header\"><Data ss:Type=\"String\">%s</Data></Cell>\n", headers[j]);
    }
    fprintf(fp, "   </Row>\n");

    // ডেটা সারি (লম্বা লেখা হলে অটোমেটিক উচ্চতা বাড়বে)
    for (int i = 0; i < count; i++) {
        const char *fields[9] = {
            "", list[i].clientEmail, list[i].clientName, list[i].category,
            list[i].description, list[i].status, list[i].assignedStaff,
            list[i].reply, list[i].feedback
        };

        int maxLines = 1;
        for (int j = 1; j < 9; j++) {
            int charsPerLine = (colWidth[j] - 14) / 6;
            if (charsPerLine < 8) charsPerLine = 8;
            int len = (int)strlen(fields[j]);
            int lines = (len / charsPerLine) + 1;
            if (lines > maxLines) maxLines = lines;
        }
        int rowHeight = maxLines * 16 + 8;

        fprintf(fp, "   <Row ss:Height=\"%d\">\n", rowHeight);
        fprintf(fp, "    <Cell ss:StyleID=\"Cell\"><Data ss:Type=\"Number\">%d</Data></Cell>\n", list[i].id);
        for (int j = 1; j < 9; j++) {
            fprintf(fp, "    <Cell ss:StyleID=\"Cell\"><Data ss:Type=\"String\">");
            writeXmlEscaped(fp, fields[j]);
            fprintf(fp, "</Data></Cell>\n");
        }
        fprintf(fp, "   </Row>\n");
    }

    fprintf(fp, "  </Table>\n");
    fprintf(fp, " </Worksheet>\n");
    fprintf(fp, "</Workbook>\n");
    fclose(fp);
}

static int loadComplaints(Complaint list[], int maxCount) {
    FILE *fp = fopen(COMPLAINTS_FILE, "r");
    if (fp == NULL) return 0;

    char line[1024];
    fgets(line, sizeof(line), fp); // Header স্কিপ

    int count = 0;
    while (count < maxCount && fgets(line, sizeof(line), fp)) {
        line[strcspn(line, "\r\n")] = 0;
        Complaint *c = &list[count];
        if (sscanf(line, "%d,%59[^,],%49[^,],%39[^,],%199[^,],%19[^,],%59[^,],%199[^,],%149[^\r\n]",
                   &c->id, c->clientEmail, c->clientName, c->category,
                   c->description, c->status, c->assignedStaff,
                   c->reply, c->feedback) == 9) {
            count++;
        }
    }
    fclose(fp);
    return count;
}

static void syncExcelReport() {
    int count = loadComplaints(complaintList, MAX_COMPLAINTS);
    exportExcelFromList(complaintList, count);
}

void initComplaintFile() {
    FILE *fp = fopen(COMPLAINTS_FILE, "r");
    if (fp == NULL) {
        fp = fopen(COMPLAINTS_FILE, "w");
        if (fp != NULL) {
            fprintf(fp, "ID,ClientEmail,ClientName,Category,Description,Status,AssignedStaff,Reply,Feedback\n");
            fclose(fp);
        }
    } else {
        fclose(fp);
    }
    syncExcelReport(); // চালু হওয়ার সাথে সাথেই Excel ফাইল আপডেট হবে
}

static void saveAllComplaints(Complaint list[], int count) {
    FILE *fp = fopen(COMPLAINTS_FILE, "w");
    if (fp == NULL) {
        printf("\nError: Could not save to %s!\n", COMPLAINTS_FILE);
        return;
    }
    fprintf(fp, "ID,ClientEmail,ClientName,Category,Description,Status,AssignedStaff,Reply,Feedback\n");
    for (int i = 0; i < count; i++) {
        fprintf(fp, "%d,%s,%s,%s,%s,%s,%s,%s,%s\n",
                list[i].id, list[i].clientEmail, list[i].clientName,
                list[i].category, list[i].description, list[i].status,
                list[i].assignedStaff, list[i].reply, list[i].feedback);
    }
    fclose(fp);
    exportExcelFromList(list, count); // অটোমেটিক Excel ফাইল আপডেট
}

static int getNextTicketId() {
    int count = loadComplaints(complaintList, MAX_COMPLAINTS);
    int maxId = 1000;
    for (int i = 0; i < count; i++) {
        if (complaintList[i].id > maxId) {
            maxId = complaintList[i].id;
        }
    }
    return maxId + 1;
}

static void printComplaintCard(const Complaint *c) {
    printf("------------------------------------------------------------\n");
    printf(" Ticket ID     : #%d\n", c->id);
    printf(" Client        : %s (%s)\n", c->clientName, c->clientEmail);
    printf(" Category      : %s\n", c->category);
    printf(" Issue Details : %s\n", c->description);
    printf(" Status        : [%s]\n", c->status);
    printf(" Assigned To   : %s\n", c->assignedStaff);
    printf(" Official Reply: %s\n", c->reply);
    printf(" Client Review : %s\n", c->feedback);
}

// ১. কাস্টমারের নতুন কমপ্লেইন জমা দেওয়া
void submitComplaint(const User *client) {
    int catChoice;
    char category[40], desc[200];

    clearScreen();
    printf("============================================================\n");
    printf("            GROOM HEARTS | SUBMIT NEW COMPLAINT\n");
    printf("============================================================\n");
    printf("Select Complaint Category:\n");
    printf("  1. Bespoke Suit Fitting Issue\n");
    printf("  2. Delivery Delay\n");
    printf("  3. Fabric or Stitching Quality\n");
    printf("  4. Billing / Payment Issue\n");
    printf("  5. Other Service Issue\n");
    printf("Choose category (1-5): ");

    if (scanf("%d", &catChoice) != 1) {
        clearBuffer();
        printf("\nInvalid input!\n");
        return;
    }
    clearBuffer();

    switch (catChoice) {
        case 1: strcpy(category, "Suit Fitting Issue"); break;
        case 2: strcpy(category, "Delivery Delay"); break;
        case 3: strcpy(category, "Fabric/Stitching Quality"); break;
        case 4: strcpy(category, "Billing/Payment Issue"); break;
        default: strcpy(category, "Other Service Issue"); break;
    }

    printf("\nDescribe your issue (max 190 chars): ");
    fgets(desc, sizeof(desc), stdin);
    sanitizeCSV(desc);

    if (strlen(desc) == 0) {
        printf("\nError: Complaint description cannot be empty!\n");
        return;
    }

    int ticketId = getNextTicketId();
    FILE *fp = fopen(COMPLAINTS_FILE, "a");
    if (fp == NULL) {
        printf("\nError: Could not open %s!\n", COMPLAINTS_FILE);
        return;
    }

    fprintf(fp, "%d,%s,%s,%s,%s,Pending,Unassigned,No reply yet,No feedback yet\n",
            ticketId, client->email, client->name, category, desc);
    fclose(fp);
    syncExcelReport(); // নতুন কমপ্লেইন যোগ হওয়ার সাথে সাথেই Excel আপডেট

    printf("\n[SUCCESS] Complaint submitted successfully!\n");
    printf("--> Your Tracking Ticket ID is: #%d\n", ticketId);
    printf("--> Keep this ID safe to track status anytime (even as Guest).\n");
}

// ২. কাস্টমার নিজের সব কমপ্লেইন দেখা
void viewClientComplaints(const char *clientEmail) {
    int count = loadComplaints(complaintList, MAX_COMPLAINTS);
    int found = 0;

    clearScreen();
    printf("============================================================\n");
    printf("                MY SUBMITTED COMPLAINTS\n");
    printf("============================================================\n");

    for (int i = 0; i < count; i++) {
        if (strcmp(complaintList[i].clientEmail, clientEmail) == 0) {
            printComplaintCard(&complaintList[i]);
            found = 1;
        }
    }
    if (!found) {
        printf("\nYou have not submitted any complaints yet.\n");
    } else {
        printf("------------------------------------------------------------\n");
    }
}

// ৩. সমাধান হওয়া কমপ্লেইনে কাস্টমারের ফিডব্যাক দেওয়া
void giveClientFeedback(const char *clientEmail) {
    int count = loadComplaints(complaintList, MAX_COMPLAINTS);
    int targetId, foundIdx = -1;

    viewClientComplaints(clientEmail);
    printf("\nEnter Ticket ID to give feedback (0 to cancel): ");
    if (scanf("%d", &targetId) != 1 || targetId == 0) {
        clearBuffer();
        return;
    }
    clearBuffer();

    for (int i = 0; i < count; i++) {
        if (complaintList[i].id == targetId && strcmp(complaintList[i].clientEmail, clientEmail) == 0) {
            foundIdx = i;
            break;
        }
    }

    if (foundIdx == -1) {
        printf("\nError: Ticket #%d not found under your account.\n", targetId);
        return;
    }

    if (strcmp(complaintList[foundIdx].status, "Solved") != 0) {
        printf("\nNotice: Feedback can only be added once status is 'Solved'. (Current: %s)\n",
               complaintList[foundIdx].status);
        return;
    }

    char fb[150];
    printf("Enter your feedback/rating (e.g., 5/5 Very satisfied): ");
    fgets(fb, sizeof(fb), stdin);
    sanitizeCSV(fb);

    if (strlen(fb) == 0) {
        printf("\nFeedback cannot be empty!\n");
        return;
    }

    strcpy(complaintList[foundIdx].feedback, fb);
    saveAllComplaints(complaintList, count);
    printf("\n[SUCCESS] Thank you! Your feedback has been recorded.\n");
}

// ৪. গেস্ট বা যেকোনো ইউজারের জন্য Ticket ID দিয়ে স্ট্যাটাস ট্র্যাকিং
void trackComplaintById() {
    int targetId;
    clearScreen();
    printf("============================================================\n");
    printf("          GROOM HEARTS | GUEST TICKET TRACKING\n");
    printf("============================================================\n");
    printf("Enter Ticket ID (e.g., 1001): ");
    if (scanf("%d", &targetId) != 1) {
        clearBuffer();
        printf("\nInvalid Ticket ID!\n");
        return;
    }
    clearBuffer();

    int count = loadComplaints(complaintList, MAX_COMPLAINTS);
    for (int i = 0; i < count; i++) {
        if (complaintList[i].id == targetId) {
            printf("\n[TICKET FOUND]\n");
            printf("------------------------------------------------------------\n");
            printf(" Ticket ID     : #%d\n", complaintList[i].id);
            printf(" Category      : %s\n", complaintList[i].category);
            printf(" Current Status: [%s]\n", complaintList[i].status);
            printf(" Handled By    : %s\n", complaintList[i].assignedStaff);
            printf(" Latest Reply  : %s\n", complaintList[i].reply);
            printf("------------------------------------------------------------\n");
            return;
        }
    }
    printf("\nNo complaint found with Ticket ID #%d.\n", targetId);
}

// ৫. স্টাফের নিজের ভাগে পড়া (Assigned) কমপ্লেইন দেখা
void viewStaffComplaints(const char *staffEmail) {
    int count = loadComplaints(complaintList, MAX_COMPLAINTS);
    int found = 0;

    clearScreen();
    printf("============================================================\n");
    printf("           ASSIGNED COMPLAINTS (%s)\n", staffEmail);
    printf("============================================================\n");

    for (int i = 0; i < count; i++) {
        if (strcmp(complaintList[i].assignedStaff, staffEmail) == 0) {
            printComplaintCard(&complaintList[i]);
            found = 1;
        }
    }
    if (!found) {
        printf("\nNo complaints are currently assigned to you.\n");
    } else {
        printf("------------------------------------------------------------\n");
    }
}

// ৬. স্টাফের স্ট্যাটাস আপডেট ও রিপ্লাই দেওয়া
void updateComplaintByStaff(const char *staffEmail) {
    int count = loadComplaints(complaintList, MAX_COMPLAINTS);
    int targetId, foundIdx = -1;

    viewStaffComplaints(staffEmail);
    printf("\nEnter Ticket ID to update (0 to cancel): ");
    if (scanf("%d", &targetId) != 1 || targetId == 0) {
        clearBuffer();
        return;
    }
    clearBuffer();

    for (int i = 0; i < count; i++) {
        if (complaintList[i].id == targetId && strcmp(complaintList[i].assignedStaff, staffEmail) == 0) {
            foundIdx = i;
            break;
        }
    }

    if (foundIdx == -1) {
        printf("\nError: Ticket #%d is not assigned to you!\n", targetId);
        return;
    }

    int stChoice;
    printf("\nSelect New Status:\n");
    printf("  1. In Progress\n");
    printf("  2. Solved\n");
    printf("Choice (1-2): ");
    if (scanf("%d", &stChoice) != 1) {
        clearBuffer();
        printf("\nInvalid choice!\n");
        return;
    }
    clearBuffer();

    if (stChoice == 1) strcpy(complaintList[foundIdx].status, "In Progress");
    else if (stChoice == 2) strcpy(complaintList[foundIdx].status, "Solved");
    else {
        printf("\nInvalid status choice!\n");
        return;
    }

    char replyText[200];
    printf("Enter Official Reply to Client: ");
    fgets(replyText, sizeof(replyText), stdin);
    sanitizeCSV(replyText);

    if (strlen(replyText) > 0) {
        strcpy(complaintList[foundIdx].reply, replyText);
    }

    saveAllComplaints(complaintList, count);
    printf("\n[SUCCESS] Ticket #%d updated to '%s'!\n", targetId, complaintList[foundIdx].status);
}

// ৭. অ্যাডমিনের সব কমপ্লেইন দেখা
void viewAllComplaints() {
    int count = loadComplaints(complaintList, MAX_COMPLAINTS);

    clearScreen();
    printf("============================================================\n");
    printf("             ALL SYSTEM COMPLAINTS (TOTAL: %d)\n", count);
    printf("============================================================\n");

    if (count == 0) {
        printf("\nNo complaints recorded in the system yet.\n");
        return;
    }

    for (int i = 0; i < count; i++) {
        printComplaintCard(&complaintList[i]);
    }
    printf("------------------------------------------------------------\n");
}

// ৮. অ্যাডমিনের কমপ্লেইন স্টাফকে Assign করা
void assignComplaintToStaff() {
    int count = loadComplaints(complaintList, MAX_COMPLAINTS);
    if (count == 0) {
        printf("\nNo complaints available to assign.\n");
        return;
    }

    viewAllComplaints();
    int targetId, foundIdx = -1;
    printf("\nEnter Ticket ID to assign (0 to cancel): ");
    if (scanf("%d", &targetId) != 1 || targetId == 0) {
        clearBuffer();
        return;
    }
    clearBuffer();

    for (int i = 0; i < count; i++) {
        if (complaintList[i].id == targetId) {
            foundIdx = i;
            break;
        }
    }
    if (foundIdx == -1) {
        printf("\nError: Ticket #%d not found!\n", targetId);
        return;
    }

    listAllStaff();
    char staffEmail[60];
    printf("Enter Staff Email to assign Ticket #%d: ", targetId);
    fgets(staffEmail, sizeof(staffEmail), stdin);
    sanitizeCSV(staffEmail);

    if (!isStaffEmail(staffEmail)) {
        printf("\nError: '%s' is not a valid Support Staff email!\n", staffEmail);
        return;
    }

    strcpy(complaintList[foundIdx].assignedStaff, staffEmail);
    if (strcmp(complaintList[foundIdx].status, "Pending") == 0) {
        strcpy(complaintList[foundIdx].status, "Assigned");
    }

    saveAllComplaints(complaintList, count);
    printf("\n[SUCCESS] Ticket #%d assigned to '%s'!\n", targetId, staffEmail);
}

// ৯. অ্যাডমিন সরাসরি কোনো কমপ্লেইন আপডেট বা সমাধান করা
void updateComplaintByAdmin() {
    int count = loadComplaints(complaintList, MAX_COMPLAINTS);
    if (count == 0) {
        printf("\nNo complaints available.\n");
        return;
    }

    viewAllComplaints();
    int targetId, foundIdx = -1;
    printf("\nEnter Ticket ID to update directly (0 to cancel): ");
    if (scanf("%d", &targetId) != 1 || targetId == 0) {
        clearBuffer();
        return;
    }
    clearBuffer();

    for (int i = 0; i < count; i++) {
        if (complaintList[i].id == targetId) {
            foundIdx = i;
            break;
        }
    }
    if (foundIdx == -1) {
        printf("\nError: Ticket #%d not found!\n", targetId);
        return;
    }

    int stChoice;
    printf("\nSelect New Status:\n");
    printf("  1. Pending\n  2. In Progress\n  3. Solved\n");
    printf("Choice (1-3): ");
    if (scanf("%d", &stChoice) != 1) {
        clearBuffer();
        printf("\nInvalid input!\n");
        return;
    }
    clearBuffer();

    if (stChoice == 1) strcpy(complaintList[foundIdx].status, "Pending");
    else if (stChoice == 2) strcpy(complaintList[foundIdx].status, "In Progress");
    else if (stChoice == 3) strcpy(complaintList[foundIdx].status, "Solved");
    else {
        printf("\nInvalid choice!\n");
        return;
    }

    char replyText[200];
    printf("Enter Admin Reply (press Enter to keep existing): ");
    fgets(replyText, sizeof(replyText), stdin);
    sanitizeCSV(replyText);

    if (strlen(replyText) > 0) {
        strcpy(complaintList[foundIdx].reply, replyText);
    }

    saveAllComplaints(complaintList, count);
    printf("\n[SUCCESS] Ticket #%d updated by Admin!\n", targetId);
}

// ১০. অ্যাডমিন কর্তৃক কমপ্লেইন ডিলিট করা
void deleteComplaint() {
    int count = loadComplaints(complaintList, MAX_COMPLAINTS);
    if (count == 0) {
        printf("\nNo complaints to delete.\n");
        return;
    }

    viewAllComplaints();
    int targetId, foundIdx = -1;
    printf("\nEnter Ticket ID to DELETE (0 to cancel): ");
    if (scanf("%d", &targetId) != 1 || targetId == 0) {
        clearBuffer();
        return;
    }
    clearBuffer();

    for (int i = 0; i < count; i++) {
        if (complaintList[i].id == targetId) {
            foundIdx = i;
            break;
        }
    }
    if (foundIdx == -1) {
        printf("\nError: Ticket #%d not found!\n", targetId);
        return;
    }

    char confirm;
    printf("Are you sure you want to delete Ticket #%d? (y/n): ", targetId);
    scanf(" %c", &confirm);
    clearBuffer();

    if (confirm == 'y' || confirm == 'Y') {
        for (int i = foundIdx; i < count - 1; i++) {
            complaintList[i] = complaintList[i + 1];
        }
        saveAllComplaints(complaintList, count - 1);
        printf("\n[SUCCESS] Ticket #%d deleted permanently.\n", targetId);
    } else {
        printf("\nDeletion cancelled.\n");
    }
}

// ১১. অ্যাডমিন সামারি রিপোর্ট
void showComplaintReport() {
    int count = loadComplaints(complaintList, MAX_COMPLAINTS);
    int pending = 0, assigned = 0, inProgress = 0, solved = 0;

    for (int i = 0; i < count; i++) {
        if (strcmp(complaintList[i].status, "Pending") == 0) pending++;
        else if (strcmp(complaintList[i].status, "Assigned") == 0) assigned++;
        else if (strcmp(complaintList[i].status, "In Progress") == 0) inProgress++;
        else if (strcmp(complaintList[i].status, "Solved") == 0) solved++;
    }

    clearScreen();
    printf("============================================================\n");
    printf("          GROOM HEARTS | COMPLAINT ANALYTICS REPORT\n");
    printf("============================================================\n");
    printf("  Total Complaints  : %d\n", count);
    printf("  ----------------------------------------------------------\n");
    printf("  Pending           : %d\n", pending);
    printf("  Assigned to Staff : %d\n", assigned);
    printf("  In Progress       : %d\n", inProgress);
    printf("  Solved            : %d\n", solved);
    printf("============================================================\n");

    if (count > 0) {
        double rate = ((double)solved / count) * 100.0;
        printf("  Resolution Rate   : %.1f%%\n", rate);
        printf("============================================================\n");
    }
}
