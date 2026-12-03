#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <conio.h>
#include "screen_and_password.h"

void clearScreen() {
    system("cls");
}

void pauseScreen() {
    printf("\nPress any key to continue...");
    getch();
}

void clearBuffer() {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

// ইউজার যদি কোনো লেখায় কমা (,) দেয়, তা সেমিকোলন (;) করে দেবে যাতে CSV ফাইল না ভাঙে
void sanitizeCSV(char *str) {
    str[strcspn(str, "\r\n")] = 0;
    for (int i = 0; str[i] != '\0'; i++) {
        if (str[i] == ',') {
            str[i] = ';';
        }
    }
}

// TAB চাপলে পাসওয়ার্ড (*) দিয়ে লুকানো ও দেখানো যাবে
void getPassword(const char *prompt, char *password, int maxLen) {
    int i = 0;
    int isHidden = 1;

    printf("%s (TAB=Show/Hide) [HIDDEN]: ", prompt);

    while (1) {
        int ch = getch();

        if (ch == 0 || ch == 224) {
            getch();
            continue;
        }
        if (ch == 13 || ch == 10) { // Enter key
            password[i] = '\0';
            printf("\n");
            break;
        }
        if (ch == 9) { // TAB key
            isHidden = !isHidden;
            printf("\r%-78s\r", "");
            printf("%s (TAB=Show/Hide) [%s]: ", prompt, isHidden ? "HIDDEN" : "SHOWN");
            for (int j = 0; j < i; j++) {
                putchar(isHidden ? '*' : password[j]);
            }
            continue;
        }
        if (ch == 8 || ch == 127) { // Backspace key
            if (i > 0) {
                i--;
                printf("\b \b");
            }
            continue;
        }
        if (ch >= 32 && ch <= 126 && i < maxLen - 1) {
            password[i++] = (char)ch;
            putchar(isHidden ? '*' : ch);
        }
    }
}

// পাসওয়ার্ডকে গোপন কোডে রূপান্তর করা (XOR + Hex Encryption)
void encryptPassword(const char *plain, char *encrypted) {
    const char *key = SECRET_KEY;
    int keyLen = (int)strlen(key);
    int len = (int)strlen(plain);

    for (int i = 0; i < len; i++) {
        unsigned char encByte = (unsigned char)plain[i] ^ (unsigned char)key[i % keyLen] ^ (unsigned char)(i + 7);
        sprintf(encrypted + (i * 2), "%02X", encByte);
    }
    encrypted[len * 2] = '\0';
}
