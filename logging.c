#include "logging.h"
#include <stdio.h>
#include <stdarg.h>

static int verbose_level = 0;

// Function to increase logging level
void set_verbose(int value) {
    verbose_level = value;
}

int is_verbose() {
    return verbose_level;
}

// Logging functions (without format specifiers)
void logerror(const char* message) {
    fprintf(stderr, "ERROR: %s\n", message);
}

void logwarn(const char* message) {
    if (verbose_level >= 1) {
        fprintf(stderr, "WARN: %s\n", message);
    }
}

void logmesg(const char* message) {
    if (verbose_level >= 1) {
        printf("%s\n", message);
    }
}

void loginfo(const char* message) {
    if (verbose_level >= 2) {
        printf("INFO: %s\n", message);
    }
}

void loglog(const char* message) {
    if (verbose_level >= 3) {
        printf("LOG: %s\n", message);
    }
}

void logdebug(const char* message) {
    if (verbose_level >= 4) {
        printf("DEBUG: %s\n", message);
    }
}

// Format versions (with format specifiers)
void logerror_fmt(const char* format, ...) {
    va_list args;
    va_start(args, format);
    fprintf(stderr, "ERROR: ");
    vfprintf(stderr, format, args);
    va_end(args);
}

void logwarn_fmt(const char* format, ...) {
    if (verbose_level >= 1) {
        va_list args;
        va_start(args, format);
        fprintf(stderr, "WARN: ");
        vfprintf(stderr, format, args);
        va_end(args);
    }
}

void logmesg_fmt(const char* format, ...) {
    if (verbose_level >= 1) {
        va_list args;
        va_start(args, format);
        vprintf(format, args);
        va_end(args);
    }
}

void loginfo_fmt(const char* format, ...) {
    if (verbose_level >= 2) {
        va_list args;
        va_start(args, format);
        printf("INFO: ");
        vprintf(format, args);
        va_end(args);
    }
}

void loglog_fmt(const char* format, ...) {
    if (verbose_level >= 3) {
        va_list args;
        va_start(args, format);
        printf("LOG: ");
        vprintf(format, args);
        va_end(args);
    }
}

void logdebug_fmt(const char* format, ...) {
    if (verbose_level >= 4) {
        va_list args;
        va_start(args, format);
        printf("DEBUG: ");
        vprintf(format, args);
        va_end(args);
    }
}