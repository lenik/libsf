#ifndef LOGGING_H
#define LOGGING_H

#include <stdio.h>
#include <stdarg.h>

// Function to increase logging level
void set_verbose(int value);
int is_verbose();

// Logging functions (without format specifiers)
void logerror(const char* message);
void logwarn(const char* message);
void logmesg(const char* message);
void loginfo(const char* message);
void loglog(const char* message);
void logdebug(const char* message);

// Format versions (with format specifiers)
void logerror_fmt(const char* format, ...);
void logwarn_fmt(const char* format, ...);
void logmesg_fmt(const char* format, ...);
void loginfo_fmt(const char* format, ...);
void loglog_fmt(const char* format, ...);
void logdebug_fmt(const char* format, ...);

#endif // LOGGING_H