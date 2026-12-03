#ifndef COMPLAINTS_H
#define COMPLAINTS_H

#include "login_and_signup.h"

#define COMPLAINTS_FILE "complaints.csv"
#define MAX_COMPLAINTS 200

typedef struct {
    int id;
    char clientEmail[60];
    char clientName[50];
    char category[40];
    char description[200];
    char status[20];        // Pending, Assigned, In Progress, Solved
    char assignedStaff[60]; // Unassigned অথবা স্টাফের ইমেইল
    char reply[200];
    char feedback[150];
} Complaint;

void initComplaintFile();
void submitComplaint(const User *client);
void viewClientComplaints(const char *clientEmail);
void giveClientFeedback(const char *clientEmail);
void trackComplaintById();

void viewStaffComplaints(const char *staffEmail);
void updateComplaintByStaff(const char *staffEmail);

void viewAllComplaints();
void assignComplaintToStaff();
void updateComplaintByAdmin();
void deleteComplaint();
void showComplaintReport();

#endif
