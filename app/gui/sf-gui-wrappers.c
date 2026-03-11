// Wrapper functions for Vala bindings (since macros can't be bound directly)
// This file is only compiled for the GUI application

// #undef LOGGER_NAME
// #define LOGGER_NAME "sf"
#include <bas/log/uselog.h>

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
    logger_more(&LOGGER);
}

void log_less(void) {
    logger_less(&LOGGER);
}

void loginfo(const char* message) {
    logger_info(&LOGGER, message);
}

void loginfo_fmt(const char* format, ...) {
    va_list args;
    va_start(args, format);
    if (LOGGER.level >= 2) {
        printf("%s%s INFO: ", LOGGER.color_info, LOGGER.header);
        vprintf(format, args);
        printf("%s\n", LOGGER.color_reset);
    }
    va_end(args);
}

void logwarn(const char* message) {
    logger_warn(&LOGGER, message);
}

void logwarn_fmt(const char* format, ...) {
    va_list args;
    va_start(args, format);
    if (LOGGER.level >= 0) {
        fprintf(stderr, "%s%s WARN: ", LOGGER.color_warn, LOGGER.header);
        vfprintf(stderr, format, args);
        fprintf(stderr, "%s\n", LOGGER.color_reset);
    }
    va_end(args);
}

void logerror(const char* message) {
    logger_error(&LOGGER, message);
}

void logerror_fmt(const char* format, ...) {
    va_list args;
    va_start(args, format);
    fprintf(stderr, "%s%s ERROR: ", LOGGER.color_error, LOGGER.header);
    vfprintf(stderr, format, args);
    fprintf(stderr, "%s\n", LOGGER.color_reset);
    va_end(args);
}

int get_loglevel(void) {
    return logger_get_level(&LOGGER);
}

void set_loglevel(int value) {
    logger_set_level(&LOGGER, value);
}

