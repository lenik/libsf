#ifndef ARGS_H
#define ARGS_H

#include <stddef.h>
#include "string_list.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Parse a command line string into an array of arguments.
 * Handles single quotes ('), double quotes ("), and escapes.
 * Quotes are removed from the parsed arguments.
 * 
 * @param line The command line string to parse
 * @param argc Output parameter for the number of arguments
 * @param argv Output parameter for the array of argument strings
 * @return 0 on success, -1 on error (e.g., unmatched quotes)
 * 
 * The caller is responsible for freeing the returned argv array and strings
 * using args_free().
 */
int args_parse(const char* line, int* argc, char*** argv);

/**
 * Free the arguments array returned by args_parse().
 * 
 * @param argv The arguments array
 * @param argc The number of arguments
 */
void args_free(char** argv, int argc);

/**
 * Parse a command line string into a string_list.
 * Handles single quotes ('), double quotes ("), and escapes.
 * Quotes are removed from the parsed arguments.
 * 
 * @param line The command line string to parse
 * @return A string_list* containing the parsed arguments, or NULL on error
 * 
 * The caller is responsible for freeing the returned string_list using
 * string_list_free().
 */
string_list* args_parse_to_list(const char* line);

#ifdef __cplusplus
}
#endif

#endif /* ARGS_H */

