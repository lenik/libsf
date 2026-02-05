// Wrapper functions for Vala bindings (since macros can't be bound directly)
// This file is only compiled for the GUI application

#include "logging-sf.h"
#include "logger.h"
#include <stdio.h>
#include <stdarg.h>

// Undefine macros so we can define wrapper functions with the same names
#undef log_more
#undef log_less
#undef loginfo
#undef loginfo_fmt
#undef logwarn
#undef logwarn_fmt
#undef logerror
#undef logerror_fmt
#undef get_loglevel
#undef set_loglevel

// Wrapper functions for Vala bindings
void log_more(void) {
    logger_more(&sf_logger);
}

void log_less(void) {
    logger_less(&sf_logger);
}

void loginfo(const char* message) {
    logger_info(&sf_logger, message);
}

void loginfo_fmt(const char* format, ...) {
    va_list args;
    va_start(args, format);
    if (sf_logger.level >= 2) {
        printf("%s%s INFO: ", sf_logger.color_info, sf_logger.header);
        vprintf(format, args);
        printf("%s\n", sf_logger.color_reset);
    }
    va_end(args);
}

void logwarn(const char* message) {
    logger_warn(&sf_logger, message);
}

void logwarn_fmt(const char* format, ...) {
    va_list args;
    va_start(args, format);
    if (sf_logger.level >= 0) {
        fprintf(stderr, "%s%s WARN: ", sf_logger.color_warn, sf_logger.header);
        vfprintf(stderr, format, args);
        fprintf(stderr, "%s\n", sf_logger.color_reset);
    }
    va_end(args);
}

void logerror(const char* message) {
    logger_error(&sf_logger, message);
}

void logerror_fmt(const char* format, ...) {
    va_list args;
    va_start(args, format);
    fprintf(stderr, "%s%s ERROR: ", sf_logger.color_error, sf_logger.header);
    vfprintf(stderr, format, args);
    fprintf(stderr, "%s\n", sf_logger.color_reset);
    va_end(args);
}

int get_loglevel(void) {
    return logger_get_level(&sf_logger);
}

void set_loglevel(int value) {
    logger_set_level(&sf_logger, value);
}

