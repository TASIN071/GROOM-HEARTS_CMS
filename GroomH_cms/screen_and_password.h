#ifndef SCREEN_AND_PASSWORD_H
#define SCREEN_AND_PASSWORD_H

#define SECRET_KEY "GROOM_HEARTS_2026"

void clearScreen();
void pauseScreen();
void clearBuffer();
void sanitizeCSV(char *str);
void getPassword(const char *prompt, char *password, int maxLen);
void encryptPassword(const char *plain, char *encrypted);

#endif
