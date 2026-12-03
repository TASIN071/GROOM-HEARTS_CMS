#ifndef MENUS_H
#define MENUS_H

#include "login_and_signup.h"

void showFAQ();
void clientMenu(const User *client);
void staffMenu(const User *staff);
void adminMenu(const User *admin);

#endif
