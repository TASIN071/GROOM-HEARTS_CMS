#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "screen_and_password.h"
#include "login_and_signup.h"
#include "complaints.h"
#include "menus.h"

int main() {
    initUserFile();
    initComplaintFile();

    int choice;
    User currentUser;

    while (1) {
        clearScreen();
        printf("============================================================\n");
        printf("                  G R O O M   H E A R T S\n");
        printf("     The Art of Elegance | Complaint Management System\n");
        printf("============================================================\n");
        printf("  1. Login (Client / Support Staff / Admin)\n");
        printf("  2. New Client Registration\n");
        printf("  3. Track Complaint Status (Guest)\n");
        printf("  4. FAQ & Helpline (Guest)\n");
        printf("  5. Exit\n");
        printf("------------------------------------------------------------\n");
        printf("Enter your choice (1-5): ");

        if (scanf("%d", &choice) != 1) {
            clearBuffer();
            printf("\nInvalid input! Please enter a number.\n");
            pauseScreen();
            continue;
        }
        clearBuffer();

        switch (choice) {
            case 1:
                if (loginUser(&currentUser)) {
                    pauseScreen();
                    if (strcmp(currentUser.role, "Admin") == 0) {
                        adminMenu(&currentUser);
                    } else if (strcmp(currentUser.role, "Staff") == 0) {
                        staffMenu(&currentUser);
                    } else {
                        clientMenu(&currentUser);
                    }
                } else {
                    pauseScreen();
                }
                break;
            case 2:
                registerClient();
                pauseScreen();
                break;
            case 3:
                trackComplaintById();
                pauseScreen();
                break;
            case 4:
                showFAQ();
                pauseScreen();
                break;
            case 5:
                printf("\nThank you for using GROOM HEARTS System.\n");
                exit(0);
            default:
                printf("\nInvalid choice! Please select 1 to 5.\n");
                pauseScreen();
        }
    }
    return 0;
}
