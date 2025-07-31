#ifndef SF_UTILS_Hstatic char password[256];
static int use_password = 0;
static char drive_name[256];
static int use_specific_drive = 0;
static int set_password = 0;

void set_password_flag(int value) {
    set_password = value;
}

int get_password_flag() {
    return set_password;
}

void set_password_value(const char* passwd) {
    if (passwd) {
        strncpy(password, passwd, sizeof(password) - 1);
        password[sizeof(password) - 1] = '\0';
    } else {
        password[0] = '\0';
    }
}

void set_drive_name(const char* drive) {
    if (drive) {
        strncpy(drive_name, drive, sizeof(drive_name) - 1);
        drive_name[sizeof(drive_name) - 1] = '\0';
    } else {
        drive_name[0] = '\0';
    }
}

void set_use_specific_drive(int value) {
    use_specific_drive = value;
}

int get_use_specific_drive() {
    return use_specific_drive;
}

char* get_password() {
    return password;
}

int get_use_password() {
    return use_password;
}

char* get_drive_name() {
    return drive_name;
}
#define SF_UTILS_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sf-api.h"

#define MAX_DRIVES 256
#define MAX_PATH 512
#define BUFFER_SIZE 4096

// Function to get/set global variables
void set_password_flag(int value);
int get_password_flag();
void set_password_value(const char* passwd);
void set_drive_name(const char* drive);
void set_use_specific_drive(int value);
int get_use_specific_drive();
char* get_password();
int get_use_password();
char* get_drive_name();

// Common utility functions
int get_first_drive(char* drive, int drive_len);
void read_default_password();
int open_drive(const char* drive);

#endif // SF_UTILS_H