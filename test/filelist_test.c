#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <unistd.h>
#include <getopt.h>
#include <linux/limits.h>

#include "sf-api.h"
#include "sf-base.h"
#include <bas/log/uselog.h>

#define BUFFER_SIZE 4096

static void print_usage(const char* program_name) {
    printf("Usage: %s [options] [path]\n", program_name);
    printf("Test SFGetFileList directly\n\n");
    printf("Options:\n");
    printf("  -d, --drive <drive>     Specify drive (default: first available)\n");
    printf("  -p, --partition <n>     Specify partition number (default: 0)\n");
    printf("  -P, --password <pwd>    Specify password\n");
    printf("  -s, --size <size>       Specify buffer size (default: %d)\n", BUFFER_SIZE);
    printf("  -v, --verbose           Increase verbosity\n");
    printf("  -q, --quiet            Decrease verbosity\n");
    printf("  -h, --help             Show this help message\n");
    printf("\nIf no path is specified, \"/\" is used as default.\n");
}

static void dump_buffer_hex(const char* buffer, int size) {
    for (int i = 0; i < size; i += 16) {
        printf("%04x: ", i);
        // Print hex
        for (int j = 0; j < 16 && (i + j) < size; j++) {
            printf("%02x ", (unsigned char)buffer[i + j]);
        }
        // Print ASCII
        printf(" ");
        for (int j = 0; j < 16 && (i + j) < size; j++) {
            char c = buffer[i + j];
            printf("%c", (c >= 32 && c < 127) ? c : '.');
        }
        printf("\n");
    }
}

static void generate_random_printable_chars(char* buf, int size) {
    for (int i = 0; i < size; i++) {
        buf[i] = (char)(rand() % 94) + 32;
    }
    buf[size] = '\0';
}

int32_t SFGetFileList_checked(const char *path, char *buf, uint32_t buf_size) {
    // First call: use small buffer to get required size
    int buf_cap = buf_size + 1;
    char buf_test[buf_cap];

    generate_random_printable_chars(buf_test, buf_cap);
    char buf_copy[buf_cap];
    memcpy(buf_copy, buf_test, buf_cap);

    logdebug_fmt("Calling SFGetFileList with buffer size %d", buf_size);
    int32_t cc = SFGetFileList(path, buf_test, buf_size);
    
    if (cc <= 0) {
        uint32_t error = SFGetLastError();
        logerror_fmt("SFGetFileList failed: returned %d, error code: %d (%s)", 
            cc, error, getErrorName(error));
        return cc;
    }
    
    logdebug_fmt("SFGetFileList returned: %d bytes", cc);
    
    // Null-terminate if buffer was large enough
    if (cc < buf_size) {
        if (buf[cc] != '\0') {
            logerror_fmt("Buffer is not null-terminated at position %d", cc);
            buf[cc] = '\0';
        }
        logdebug_fmt("Buffer fits in initial buffer (%d bytes)", buf_size);
    } else {
        printf("Buffer too large, need %d bytes (initial buffer: %d bytes)\n", 
            cc, buf_size);
    }
    
    if (memcmp(buf_test, buf_copy, buf_size) != 0) {
        int eq_head = 0;
        int eq_tail = 0;
        for (int i = 0; i < buf_size; i++) {
            if (buf_test[i] == buf_copy[i]) {
                eq_head = i;
                break;
            }
        }
        for (int i = buf_size - 1; i >= 0; i--) {
            if (buf_test[i] == buf_copy[i]) {
                eq_tail = i;
                break;
            }
        }
        loginfo_fmt("Buffer was modified: %d bytes at head, %d bytes at tail", 
            eq_head, 
            eq_tail);
    }

    // Dump buffer in hex
    printf("\n=== Raw Buffer Dump ===\n");
    dump_buffer_hex(buf_test, cc < (int)buf_size ? cc : (int)buf_size);
    
    memcpy(buf, buf_test, cc);
    if (cc < buf_size) {
        buf[cc] = '\0';
    }
    return cc;
}

int main(int argc, char *argv[]) {
    char path[256] = "/";
    int opt;
    int option_index = 0;
    uint32_t buffer_size = BUFFER_SIZE;

    // Create config object
    drive_config *config = drive_config_new(NULL, NULL, NULL, 0);
    if (!config) {
        logerror_fmt("Failed to create config");
        exit(EXIT_FAILURE);
    }

    // Command line options
    static struct option long_options[] = {
        {"drive", required_argument, 0, 'd'},
        {"partition", required_argument, 0, 'p'},
        {"password", required_argument, 0, 'P'},
        {"size", required_argument, 0, 's'},
        {"verbose", no_argument, 0, 'v'},
        {"quiet", no_argument, 0, 'q'},
        {"help", no_argument, 0, 'h'},
        {0, 0, 0, 0}
    };

    while ((opt = getopt_long(argc, argv, "d:p:P:s:vqh", long_options, &option_index)) != -1) {
        switch (opt) {
            case 'd':
                drive_config_drive(config, optarg);
                break;
            case 'p':
                drive_config_partition(config, atoi(optarg));
                break;
            case 'P':
                drive_config_password(config, optarg);
                break;
            case 's':
                buffer_size = (uint32_t)atoi(optarg);
                if (buffer_size <= 0) {
                    logerror_fmt("Invalid buffer size: %s (must be > 0)", optarg);
                    drive_config_destroy(config);
                    exit(EXIT_FAILURE);
                }
                break;
            case 'v':
                log_more();
                break;
            case 'q':
                log_less();
                break;
            case 'h':
                print_usage(argv[0]);
                drive_config_destroy(config);
                exit(EXIT_SUCCESS);
            default:
                print_usage(argv[0]);
                drive_config_destroy(config);
                exit(EXIT_FAILURE);
        }
    }

    // Handle non-option arguments (path)
    if (optind < argc) {
        strncpy(path, argv[optind], sizeof(path) - 1);
        path[sizeof(path) - 1] = '\0';
    }

    // Connect to drive
    if (!sfx_start(config)) {
        logerror_fmt("Failed to start SF connection");
        drive_config_destroy(config);
        exit(EXIT_FAILURE);
    }

    // Set file list separators (same as sf-base.c uses)
    sfx_setFileListSeparators(config, "/", ">", "=", "::");
    loginfo_fmt("Set separators: dir=%s, file=%s, head=%s, item=%s",
        config->dir_head, config->file_head, config->head_separator, config->item_separator);

    // Build full path
    char path_buf[PATH_MAX];
    char* full_path = sfx_toRealPath(config, path_buf, sizeof(path_buf), path);
    loginfo_fmt("Getting file list for: %s", full_path);
    
    char buf[buffer_size];
    int cc = SFGetFileList_checked(full_path, buf, buffer_size);

    // First call: use small buffer to get required size
    // If buffer was too small, allocate larger buffer and call again
    char* file_list = NULL;
    if (cc >= (int)sizeof(buf)) {
        printf("\nAllocating larger buffer (%d bytes) and calling again...\n", cc);
        file_list = malloc(cc);
        if (!file_list) {
            logerror_fmt("Failed to allocate %d bytes", cc);
            sfx_stop(config);
            drive_config_destroy(config);
            exit(EXIT_FAILURE);
        }
        
        
        cc = SFGetFileList_checked(full_path, file_list, cc);
        if (cc <= 0) {
            uint32_t error = SFGetLastError();
            logerror_fmt("SFGetFileList failed on second call: returned %d, error code: %d (%s)",
                cc, error, getErrorName(error));
            free(file_list);
            sfx_stop(config);
            drive_config_destroy(config);
            exit(EXIT_FAILURE);
        }
        file_list[cc] = '\0';
    } else {
        file_list = strdup(buf);
    }
    
    // Parse and print file list
    printf("\n=== Parsed File List ===\n");
    if (cc == 0 || (file_list && file_list[0] == '\0')) {
        printf("(empty directory)\n");
    } else {
        const char* pos = file_list;
        int item_count = 0;
        
        while (*pos) {
            item_count++;

            // Check if it's a directory or file
            if (strncmp(pos, config->dir_prefix, config->dir_prefix_len) == 0) {
                printf("[DIR]  %s\n", pos + config->dir_prefix_len);
            } else if (strncmp(pos, config->file_prefix, config->file_prefix_len) == 0) {
                printf("[FILE] %s\n", pos + config->file_prefix_len);
            } else {
                printf("[?]    %s\n", pos);
            }

            // Find next item
            const char* next = strstr(pos, config->item_separator);
            if (next) {
                pos = next + config->item_separator_len;
            } else {
                break;
            }
        }
        printf("\nTotal items: %d\n", item_count);
    }
    

    // Test using sfx_readDir
    loginfo_fmt("Testing sfx_readDir");
    int error_code;
    fileent_list *list = sfx_readDir(config, path, &error_code);
    if (list == NULL) {
        logerror_fmt("sfx_readDir failed with error code: %d", error_code);
        free(file_list);
        sfx_stop(config);
        drive_config_destroy(config);
        exit(EXIT_FAILURE);
    }
    for (size_t i = 0; i < list->count; i++) {
        const fileent* ent = fileent_list_get(list, i);
        if (ent) {
            printf("[%s] %s\n", ent->is_dir ? "DIR" : "FILE", ent->name);
        }
    }
    fileent_list_free(list);

    // Cleanup
    free(file_list);
    sfx_stop(config);
    drive_config_destroy(config);
    
    return 0;
}

