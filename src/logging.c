#include "logging.h"
#include <stdio.h>
#include <stdarg.h>

static int loglevel_default = 1;
static int loglevel = 1;

// ANSI color codes
#define COLOR_RESET   "\033[0m"
#define COLOR_ERROR   "\033[1;31m"  // Bright red
#define COLOR_WARN    "\033[1;33m"  // Bright yellow
#define COLOR_MESG    "\033[0m"     // Default/white
#define COLOR_INFO    "\033[1;32m"  // Bright green
#define COLOR_LOG     "\033[1;37m"  // Gray
#define COLOR_DEBUG   "\033[1;90m"  // Light gray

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
    fprintf(stderr, COLOR_ERROR "[sdk] ERROR: %s" COLOR_RESET "\n", message);
}

void logwarn(const char* message) {
    if (loglevel >= 0) {
        fprintf(stderr, COLOR_WARN "[sdk] WARN: %s" COLOR_RESET "\n", message);
    }
}

void logmesg(const char* message) {
    if (loglevel >= 1) {
        printf(COLOR_MESG "[sdk] %s" COLOR_RESET "\n", message);
    }
}

void loginfo(const char* message) {
    if (loglevel >= 2) {
        printf(COLOR_INFO "[sdk] INFO: %s" COLOR_RESET "\n", message);
    }
}

void loglog(const char* message) {
    if (loglevel >= 3) {
        printf(COLOR_LOG "[sdk] LOG: %s" COLOR_RESET "\n", message);
    }
}

void logdebug(const char* message) {
    if (loglevel >= 4) {
        printf(COLOR_DEBUG "[sdk] DEBUG: %s" COLOR_RESET "\n", message);
    }
}

// Format versions (with format specifiers)
void logerror_fmt(const char* format, ...) {
    va_list args;
    va_start(args, format);
    fprintf(stderr, COLOR_ERROR "[sdk] ERROR: ");
    vfprintf(stderr, format, args);
    fprintf(stderr, COLOR_RESET "\n");
    va_end(args);
}

void logwarn_fmt(const char* format, ...) {
    if (loglevel >= 0) {
        va_list args;
        va_start(args, format);
        fprintf(stderr, COLOR_WARN "[sdk] WARN: ");
        vfprintf(stderr, format, args);
        fprintf(stderr, COLOR_RESET "\n");
        va_end(args);
    }
}

void logmesg_fmt(const char* format, ...) {
    if (loglevel >= 1) {
        va_list args;
        va_start(args, format);
        printf(COLOR_MESG "[sdk] ");
        vprintf(format, args);
        printf(COLOR_RESET "\n");
        va_end(args);
    }
}

void loginfo_fmt(const char* format, ...) {
    if (loglevel >= 2) {
        va_list args;
        va_start(args, format);
        printf(COLOR_INFO "[sdk] INFO: ");
        vprintf(format, args);
        printf(COLOR_RESET "\n");
        va_end(args);
    }
}

void loglog_fmt(const char* format, ...) {
    if (loglevel >= 3) {
        va_list args;
        va_start(args, format);
        printf(COLOR_LOG "[sdk] LOG: ");
        vprintf(format, args);
        printf(COLOR_RESET "\n");
        va_end(args);
    }
}

void logdebug_fmt(const char* format, ...) {
    if (loglevel >= 4) {
        va_list args;
        va_start(args, format);
        printf(COLOR_DEBUG "[sdk] DEBUG: ");
        vprintf(format, args);
        printf(COLOR_RESET "\n");
        va_end(args);
    }
}
