#ifndef SF_UTILS_H
#define SF_UTILS_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sf-api.h"

#define MAX_DRIVES 256
#define MAX_PATH 512
#define BUFFER_SIZE 4096

// Function declarations for global variable manipulation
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