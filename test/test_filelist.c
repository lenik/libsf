#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <unistd.h>
#include <getopt.h>
#include <linux/limits.h>

#include "sf-api.h"
#include "sf-base.h"
#include "logging.h"

#define BUFFER_SIZE 4096

static void print_usage(const char* program_name) {
    printf("Usage: %s [options] [path]\n", program_name);
    printf("Test SFGetFileList directly\n\n");
    printf("Options:\n");
    printf("  -d, --drive <drive>     Specify drive (default: first available)\n");
    printf("  -p, --partition <n>     Specify partition number (default: 0)\n");
    printf("  -P, --password <pwd>    Specify password\n");
    printf("  -v, --verbose           Increase verbosity\n");
    printf("  -q, --quiet            Decrease verbosity\n");
    printf("  -h, --help             Show this help message\n");
    printf("\nIf no path is specified, \"/\" is used as default.\n");
}

static void dump_buffer_hex(const char* buffer, int size) {
    printf("Buffer dump (%d bytes):\n", size);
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

int main(int argc, char *argv[]) {
    char path[256] = "/";
    int opt;
    int option_index = 0;
    
    // Command line options
    static struct option long_options[] = {
        {"drive", required_argument, 0, 'd'},
        {"partition", required_argument, 0, 'p'},
        {"password", required_argument, 0, 'P'},
        {"verbose", no_argument, 0, 'v'},
        {"quiet", no_argument, 0, 'q'},
        {"help", no_argument, 0, 'h'},
        {0, 0, 0, 0}
    };
    
    while ((opt = getopt_long(argc, argv, "d:p:P:vqh", long_options, &option_index)) != -1) {
        switch (opt) {
            case 'd':
                sfx_setDrive(optarg);
                break;
            case 'p':
                sfx_setPartition(atoi(optarg));
                break;
            case 'P':
                sfx_setPassword(optarg);
                break;
            case 'v':
                log_more();
                break;
            case 'q':
                log_less();
                break;
            case 'h':
                print_usage(argv[0]);
                exit(EXIT_SUCCESS);
            default:
                print_usage(argv[0]);
                exit(EXIT_FAILURE);
        }
    }
    
    // Handle non-option arguments (path)
    if (optind < argc) {
        strncpy(path, argv[optind], sizeof(path) - 1);
        path[sizeof(path) - 1] = '\0';
    }
    
    // Connect to drive
    if (!sfx_start()) {
        logerror_fmt("Failed to start SF connection");
        exit(EXIT_FAILURE);
    }
    
    // Set file list separators (same as sf-base.c uses)
    SFSetFileListSeparators(DIR_HEAD, FILE_HEAD, HEAD_SEPARATOR, ITEM_SEPARATOR);
    loginfo_fmt("Set separators: dir=%s, file=%s, head=%s, item=%s", 
        DIR_HEAD, FILE_HEAD, HEAD_SEPARATOR, ITEM_SEPARATOR);
    
    // Build full path
    char path_buf[PATH_MAX];
    char* full_path = toRealPath(path_buf, sizeof(path_buf), path);
    loginfo_fmt("Getting file list for: %s", full_path);
    
    // First call: use small buffer to get required size
    char buf[BUFFER_SIZE];
    int32_t cc = SFGetFileList(full_path, buf, sizeof(buf));
    
    if (cc <= 0) {
        uint32_t error = SFGetLastError();
        logerror_fmt("SFGetFileList failed: returned %d, error code: %d (%s)", 
            cc, error, getErrorName(error));
        sfx_stop();
        exit(EXIT_FAILURE);
    }
    
    printf("SFGetFileList returned: %d bytes\n", cc);
    
    // Null-terminate if buffer was large enough
    if (cc < (int)sizeof(buf)) {
        buf[cc] = '\0';
        printf("Buffer fits in initial buffer (%d bytes)\n", (int)sizeof(buf));
    } else {
        printf("Buffer too large, need %d bytes (initial buffer: %d bytes)\n", 
            cc, (int)sizeof(buf));
    }
    
    // Dump buffer in hex
    printf("\n=== Raw Buffer Dump ===\n");
    dump_buffer_hex(buf, cc < (int)sizeof(buf) ? cc : (int)sizeof(buf));
    
    // If buffer was too small, allocate larger buffer and call again
    char* file_list = NULL;
    if (cc >= (int)sizeof(buf)) {
        printf("\nAllocating larger buffer (%d bytes) and calling again...\n", cc);
        file_list = malloc(cc);
        if (!file_list) {
            logerror_fmt("Failed to allocate %d bytes", cc);
            sfx_stop();
            exit(EXIT_FAILURE);
        }
        
        cc = SFGetFileList(full_path, file_list, cc);
        if (cc <= 0) {
            uint32_t error = SFGetLastError();
            logerror_fmt("SFGetFileList failed on second call: returned %d, error code: %d (%s)", 
                cc, error, getErrorName(error));
            free(file_list);
            sfx_stop();
            exit(EXIT_FAILURE);
        }
        file_list[cc] = '\0';
        
        printf("\n=== Full Buffer Dump ===\n");
        dump_buffer_hex(file_list, cc);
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
            if (strncmp(pos, DIR_PREFIX, DIR_PREFIX_LEN) == 0) {
                printf("[DIR]  %s\n", pos + DIR_PREFIX_LEN);
            } else if (strncmp(pos, FILE_PREFIX, FILE_PREFIX_LEN) == 0) {
                printf("[FILE] %s\n", pos + FILE_PREFIX_LEN);
            } else {
                printf("[?]    %s\n", pos);
            }
            
            // Find next item
            const char* next = strstr(pos, ITEM_SEPARATOR);
            if (next) {
                pos = next + ITEM_SEPARATOR_LEN;
            } else {
                break;
            }
        }
        printf("\nTotal items: %d\n", item_count);
    }
    
    // Cleanup
    free(file_list);
    sfx_stop();
    
    return 0;
}

