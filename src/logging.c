#include "logging.h"
#include <stdio.h>
#include <stdarg.h>

static int loglevel_default = 2;
static int loglevel = 2;

// logmore/less/reset:
void log_more() {
    loglevel++;
}

void log_less() {
    loglevel--;
}

void log_reset() {
    loglevel = loglevel_default;
}
// Function to increase logging level
void set_loglevel(int value) {
    loglevel = value;
}

int get_loglevel() {
    return loglevel;
}

// Logging functions (without format specifiers)
void logerror(const char* message) {
    fprintf(stderr, "ERROR: %s\n", message);
}

void logwarn(const char* message) {
    if (loglevel >= 0) {
        fprintf(stderr, "WARN: %s\n", message);
    }
}

void logmesg(const char* message) {
    if (loglevel >= 1) {
        printf("%s\n", message);
    }
}

void loginfo(const char* message) {
    if (loglevel >= 2) {
        printf("INFO: %s\n", message);
    }
}

void loglog(const char* message) {
    if (loglevel >= 3) {
        printf("LOG: %s\n", message);
    }
}

void logdebug(const char* message) {
    if (loglevel >= 4) {
        printf("DEBUG: %s\n", message);
    }
}

// Format versions (with format specifiers)
void logerror_fmt(const char* format, ...) {
    va_list args;
    va_start(args, format);
    fprintf(stderr, "ERROR: ");
    vfprintf(stderr, format, args);
    printf("\n");
    va_end(args);
}

void logwarn_fmt(const char* format, ...) {
    if (loglevel >= 1) {
        va_list args;
        va_start(args, format);
        fprintf(stderr, "WARN: ");
        vfprintf(stderr, format, args);
        printf("\n");
        va_end(args);
    }
}

void logmesg_fmt(const char* format, ...) {
    if (loglevel >= 1) {
        va_list args;
        va_start(args, format);
        vprintf(format, args);
        printf("\n");
        va_end(args);
    }
}

void loginfo_fmt(const char* format, ...) {
    if (loglevel >= 2) {
        va_list args;
        va_start(args, format);
        printf("INFO: ");
        vprintf(format, args);
        printf("\n");
        va_end(args);
    }
}

void loglog_fmt(const char* format, ...) {
    if (loglevel >= 3) {
        va_list args;
        va_start(args, format);
        printf("LOG: ");
        vprintf(format, args);
        printf("\n");
        va_end(args);
    }
}

void logdebug_fmt(const char* format, ...) {
    if (loglevel >= 4) {
        va_list args;
        va_start(args, format);
        printf("DEBUG: ");
        vprintf(format, args);
        printf("\n");
        va_end(args);
    }
}
