#ifndef LOGGING_H
#define LOGGING_H

#include <stdio.h>
#include <stdarg.h>

#ifdef __cplusplus
extern "C" {
#endif

// Function to increase logging level
void set_loglevel(int value);
int get_loglevel();

void log_more();
void log_less();
void log_reset();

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

#ifdef __cplusplus
}
#endif

#endif // LOGGING_H