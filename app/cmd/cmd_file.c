#include "../sf-cmd.h"
#include "sf-base.h"
#include <bas/cli/opt_parser.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <magic.h>

static magic_t magic_cookie = NULL;
static int current_mime_flag = -1;

static int init_magic(int mime_type) {
    int flags = mime_type ? MAGIC_MIME_TYPE : MAGIC_NONE;
    
    // Reinitialize if flags changed
    if (magic_cookie != NULL && current_mime_flag != mime_type) {
        magic_close(magic_cookie);
        magic_cookie = NULL;
        current_mime_flag = -1;
    }
    
    if (magic_cookie == NULL) {
        magic_cookie = magic_open(flags);
        if (magic_cookie == NULL) {
            return -1;
        }
        
        if (magic_load(magic_cookie, NULL) != 0) {
            magic_close(magic_cookie);
            magic_cookie = NULL;
            current_mime_flag = -1;
            return -1;
        }
        current_mime_flag = mime_type;
    }
    return 0;
}

static void cleanup_magic(void) {
    if (magic_cookie != NULL) {
        magic_close(magic_cookie);
        magic_cookie = NULL;
        current_mime_flag = -1;
    }
}

static const char* get_file_type(const char* path, int mime_type) {
    drive_config *config = require_config();

    uint32_t attr = sfx_getAttrEx(config, path);
    if (attr == FILE_ATTR_INVALID) {
        return "cannot open";
    }
    
    if ((attr & FILE_ATTR_DIR) == FILE_ATTR_DIR) {
        return "directory";
    }
    
    // Initialize libmagic if not already done
    if (init_magic(mime_type) != 0) {
        // Fallback to simple detection if libmagic fails
        return "regular file";
    }
    
    // Read file content for magic detection
    int fd = sfx_openReadOnly(config, path);
    if (!is_valid_fd( fd)) {
        return "regular file";
    }
    
    // Read enough bytes for magic detection (libmagic typically needs first few KB)
    uint8_t buffer[8192];
    uint32_t bytes_read = sfx_read(config, fd, buffer, sizeof(buffer));
    sfx_close(config, fd);
    
    if (bytes_read == 0) {
        return "empty";
    }
    
    // Use libmagic to detect file type from buffer
    const char* result = magic_buffer(magic_cookie, buffer, bytes_read);
    if (result != NULL && strlen(result) > 0) {
        // Copy result to a static buffer (magic_buffer result may be invalidated)
        static char result_buffer[256];
        strncpy(result_buffer, result, sizeof(result_buffer) - 1);
        result_buffer[sizeof(result_buffer) - 1] = '\0';
        return result_buffer;
    }
    
    // Fallback if libmagic returns NULL or empty
    return "data";
}

int cmd_file(int argc, char** argv) {
    int mime_type = 0;  // -i flag
    
    static struct option long_options[] = {
        {"mime-type", no_argument, 0, 'i'},
        {"help", no_argument, 0, 'h'},
        {0, 0, 0, 0}
    };
    
    opt_parser_t parser;
    opt_parser_init(&parser);
    
    int opt;
    int show_help_flag = 0;
    // Parse options - opt_parse_long stops at first non-option argument
    // This means all file arguments must come after any options
    while ((opt = opt_parse_long(&parser, argc, argv, "ih", long_options, NULL)) != -1) {
        switch (opt) {
            case 'i':
                mime_type = 1;
                break;
            case 'h':
                show_help_flag = 1;
                break;
            default:
                break;
        }
    }
    
    if (show_help_flag) {
        printf("Usage: file [OPTION]... FILE...\n");
        printf("Determine file type.\n\n");
        printf("Options:\n");
        printf("  -i, --mime-type     output MIME type strings\n");
        printf("  -h, --help         display this help and exit\n");
        return 0;
    }
    
    if (parser.optind >= argc) {
        printf("Usage: file [OPTION]... FILE...\n");
        printf("Try 'file --help' for more information.\n");
        return -1;
    }
    
    // Initialize libmagic
    if (init_magic(mime_type) != 0) {
        logwarn_fmt("file: failed to initialize libmagic, using fallback detection");
    }
    
    int error_count = 0;
    // Process all remaining arguments as files
    // Start from parser.optind (first non-option argument) to argc (end of arguments)
    for (int i = parser.optind; i < argc; i++) {
        // Skip arguments that look like options (start with '-') unless they're actually files
        // But in practice, file paths shouldn't start with '-', so we process all
        if (argv[i] && strlen(argv[i]) > 0) {
            char full_path[MAX_PATH];
            build_full_path(full_path, sizeof(full_path), argv[i]);
            
            const char* file_type = get_file_type(full_path, mime_type);
            printf("%s: %s\n", argv[i], file_type);
        }
    }
    
    // Cleanup libmagic
    cleanup_magic();
    
    return (error_count > 0) ? -1 : 0;
}

static const char* file_aliases[] = { NULL };

const CommandDescriptor cmd_file_desc = {
    .name = "file",
    .aliases = file_aliases,
    .min_prefix_len = 2,
    .description = "Determine file type",
    .usage = "file [OPTION]... FILE...",
    .help_text = "Determines the type of files.\n  Example: file document.txt",
    .execute = cmd_file
};

