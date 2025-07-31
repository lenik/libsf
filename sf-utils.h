#ifndef SF_UTILS_H
#define SF_UTILS_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sf-api.h"

#define MAX_DRIVES 256
#define MAX_PATH 512
#define BUFFER_SIZE 4096

// Common global variables
extern char password[256];
extern int use_password;
extern char drive_name[256];
extern int use_specific_drive;

// Common utility functions
int get_first_drive(char* drive, int drive_len);
void read_default_password();
int open_drive(const char* drive);

#endif // SF_UTILS_H