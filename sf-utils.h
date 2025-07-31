#ifndef SF_UTILS_H
#define SF_UTILS_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>
#include "sf-api.h"

#define MAX_DRIVES 32

// Function declarations
void set_password_value(const char *pwd);
void set_drive_name(const char *drive);
const char* get_password();
int get_use_password();
const char* get_drive_name();
int get_use_specific_drive();
void read_default_password();
int get_first_drive(char* drive, size_t drive_size);
int open_drive(const char* drive);

#endif // SF_UTILS_H