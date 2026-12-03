#include <stdio.h>
#include "menus.h"
#include "screen_and_password.h"
#include "login_and_signup.h"
#include "complaints.h"

// গেস্টদের জন্য FAQ ও হেল্পলাইন
void showFAQ() {
    clearScreen();
    printf("============================================================\n");
    printf("            GROOM HEARTS | FAQ & CLIENT HELPLINE\n");
    printf("============================================================\n");
    printf("Q1: How long does complaint resolution take?\n");
    printf(" A: Fitting & delivery issues are addressed within 24 hours.\n\n");
    printf("Q2: Can I check my ticket status without logging in?\n");
    printf(" A: Yes! Choose 'Track Complaint Status (Guest)' from the\n");
    printf("    Main Menu and enter your Ticket ID.\n\n");
    printf("Q3: How do I request urgent suit alteration?\n");
    printf(" A: Submit a complaint under 'Suit Fitting Issue' or call us.\n\n");
    printf("------------------------------------------------------------\n");
    printf(" 24/7 Concierge Helpline : +880-1700-000001\n");
    printf(" Flagship Lounge         : Gulshan-2, Dhaka\n");
    printf("============================================================\n");
}

// কাস্টমার ড্যাশবোর্ড
void clientMenu(const User *client) {
    int choice;
    while (1) {
        clearScreen();
        printf("============================================================\n");
        printf("            CLIENT PORTAL | Welcome, %s\n", client->name);
        printf("============================================================\n");
        printf("  1. Submit a New Complaint\n");
        printf("  2. View My Complaints & Replies\n");
        printf("  3. Give Feedback on Solved Complaint\n");
        printf("  4. Logout\n");
        printf("------------------------------------------------------------\n");
        printf("Enter your choice (1-4): ");

        if (scanf("%d", &choice) != 1) {
            clearBuffer();
            printf("\nInvalid input! Please enter a number.\n");
            pauseScreen();
            continue;
        }
        clearBuffer();

        switch (choice) {
            case 1:
                submitComplaint(client);
                pauseScreen();
                break;
            case 2:
                viewClientComplaints(client->email);
                pauseScreen();
                break;
            case 3:
                giveClientFeedback(client->email);
                pauseScreen();
                break;
            case 4:
                printf("\nLogging out...\n");
                return;
            default:
                printf("\nInvalid choice! Select 1 to 4.\n");
                pauseScreen();
        }
    }
}

// সাপোর্ট স্টাফ ড্যাশবোর্ড
void staffMenu(const User *staff) {
    int choice;
    while (1) {
        clearScreen();
        printf("============================================================\n");
        printf("         SUPPORT STAFF PORTAL | Agent: %s\n", staff->name);
        printf("============================================================\n");
        printf("  1. View My Assigned Complaints\n");
        printf("  2. Update Status & Reply to Client\n");
        printf("  3. Logout\n");
        printf("------------------------------------------------------------\n");
        printf("Enter your choice (1-3): ");

        if (scanf("%d", &choice) != 1) {
            clearBuffer();
            printf("\nInvalid input! Please enter a number.\n");
            pauseScreen();
            continue;
        }
        clearBuffer();

        switch (choice) {
            case 1:
                viewStaffComplaints(staff->email);
                pauseScreen();
                break;
            case 2:
                updateComplaintByStaff(staff->email);
                pauseScreen();
                break;
            case 3:
                printf("\nLogging out...\n");
                return;
            default:
                printf("\nInvalid choice! Select 1 to 3.\n");
                pauseScreen();
        }
    }
}

// অ্যাডমিন ড্যাশবোর্ড
void adminMenu(const User *admin) {
    int choice;
    while (1) {
        clearScreen();
        printf("============================================================\n");
        printf("             ADMIN PORTAL | %s\n", admin->name);
        printf("============================================================\n");
        printf("  1. View All Complaints\n");
        printf("  2. Assign Complaint to Support Staff\n");
        printf("  3. Update / Reply Complaint Directly\n");
        printf("  4. Delete a Complaint Record\n");
        printf("  5. Add New Support Staff Account\n");
        printf("  6. View All Support Staff\n");
        printf("  7. View Complaint Analytics Report\n");
        printf("  8. Logout\n");
        printf("------------------------------------------------------------\n");
        printf("Enter your choice (1-8): ");

        if (scanf("%d", &choice) != 1) {
            clearBuffer();
            printf("\nInvalid input! Please enter a number.\n");
            pauseScreen();
            continue;
        }
        clearBuffer();

        switch (choice) {
            case 1:
                viewAllComplaints();
                pauseScreen();
                break;
            case 2:
                assignComplaintToStaff();
                pauseScreen();
                break;
            case 3:
                updateComplaintByAdmin();
                pauseScreen();
                break;
            case 4:
                deleteComplaint();
                pauseScreen();
                break;
            case 5:
                registerStaff();
                pauseScreen();
                break;
            case 6:
                clearScreen();
                listAllStaff();
                pauseScreen();
                break;
            case 7:
                showComplaintReport();
                pauseScreen();
                break;
            case 8:
                printf("\nLogging out...\n");
                return;
            default:
                printf("\nInvalid choice! Select 1 to 8.\n");
                pauseScreen();
        }
    }
}
