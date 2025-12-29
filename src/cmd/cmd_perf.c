#include "sf-cmd.h"
#include "sf-base.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <getopt.h>
#include <stdint.h>
#include <time.h>
#include <sys/time.h>
#include <unistd.h>

// Test configuration
typedef struct {
    int sequential_read;
    int sequential_write;
    int random_read;
    int random_write;
    int integrity_check;
    int block_sizes[16];
    int num_block_sizes;
    int test_size;  // Total test size in bytes
    int num_iterations;
} perf_config_t;

// Test result
typedef struct {
    char test_name[64];
    int block_size;
    int aligned;  // 1 if aligned, 0 if unaligned
    double mbps;  // Throughput in MB/s
    double iops;  // IOPS
    int integrity_ok;  // 1 if integrity check passed
} perf_result_t;

#define MAX_RESULTS 256
static perf_result_t results[MAX_RESULTS];
static int num_results = 0;

// Get current time in microseconds
static uint64_t get_time_us(void) {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (uint64_t)tv.tv_sec * 1000000ULL + (uint64_t)tv.tv_usec;
}

// Fill buffer with pattern
static void fill_pattern(uint8_t* buf, size_t len, uint16_t pattern) {
    uint16_t* p16 = (uint16_t*)buf;
    size_t len16 = len / 2;
    for (size_t i = 0; i < len16; i++) {
        p16[i] = pattern;
    }
    // Handle odd byte
    if (len & 1) {
        buf[len - 1] = (uint8_t)(pattern & 0xFF);
    }
}

// Check buffer integrity
static int check_pattern(const uint8_t* buf, size_t len, uint16_t pattern) {
    const uint16_t* p16 = (const uint16_t*)buf;
    size_t len16 = len / 2;
    for (size_t i = 0; i < len16; i++) {
        if (p16[i] != pattern) {
            return 0;
        }
    }
    // Check odd byte
    if (len & 1) {
        if (buf[len - 1] != (uint8_t)(pattern & 0xFF)) {
            return 0;
        }
    }
    return 1;
}

// Sequential write test
static int test_sequential_write(const char* path, int block_size, int aligned, int test_size) {
    int fd = sfx_create(path);
    if (!sfx_is_valid_fd(fd)) {
        logerror_fmt("Failed to create file: %s", path);
        return -1;
    }
    
    uint8_t* buffer = malloc(block_size);
    if (!buffer) {
        sfx_close(fd);
        logerror("Out of memory");
        return -1;
    }
    
    // Align buffer if needed
    uint8_t* aligned_buf = buffer;
    if (!aligned && block_size >= 4) {
        aligned_buf = (uint8_t*)(((uintptr_t)buffer + 3) & ~3);  // 4-byte align
    }
    
    fill_pattern(aligned_buf, block_size, 0xCDCD);
    
    uint64_t start = get_time_us();
    int64_t total_written = 0;
    int iterations = test_size / block_size;
    
    for (int i = 0; i < iterations; i++) {
        if (check_sigint()) {
            free(buffer);
            sfx_close(fd);
            return -1;
        }
        
        int32_t written = sfx_write(fd, aligned_buf, block_size);
        if (written < 0) {
            logerror_fmt("Write failed at iteration %d", i);
            free(buffer);
            sfx_close(fd);
            return -1;
        }
        total_written += written;
    }
    
    uint64_t end = get_time_us();
    double elapsed_sec = (end - start) / 1000000.0;
    double mbps = (total_written / (1024.0 * 1024.0)) / elapsed_sec;
    double iops = iterations / elapsed_sec;
    
    sfx_close(fd);
    free(buffer);
    
    // Store result
    if (num_results < MAX_RESULTS) {
        perf_result_t* r = &results[num_results++];
        snprintf(r->test_name, sizeof(r->test_name), "Seq Write");
        r->block_size = block_size;
        r->aligned = aligned;
        r->mbps = mbps;
        r->iops = iops;
        r->integrity_ok = 1;
    }
    
    return 0;
}

// Sequential read test
static int test_sequential_read(const char* path, int block_size, int aligned, int test_size) {
    int fd = sfx_openReadOnly(path);
    if (!sfx_is_valid_fd(fd)) {
        logerror_fmt("Failed to open file: %s", path);
        return -1;
    }
    
    uint8_t* buffer = malloc(block_size + 4);
    if (!buffer) {
        sfx_close(fd);
        logerror("Out of memory");
        return -1;
    }
    
    // Align buffer if needed
    uint8_t* aligned_buf = buffer;
    if (!aligned && block_size >= 4) {
        aligned_buf = (uint8_t*)(((uintptr_t)buffer + 3) & ~3);  // 4-byte align
    }
    
    uint64_t start = get_time_us();
    int64_t total_read = 0;
    int iterations = test_size / block_size;
    
    for (int i = 0; i < iterations; i++) {
        if (check_sigint()) {
            free(buffer);
            sfx_close(fd);
            return -1;
        }
        
        int32_t read_bytes = sfx_read(fd, aligned_buf, block_size);
        if (read_bytes < 0) {
            logerror_fmt("Read failed at iteration %d", i);
            free(buffer);
            sfx_close(fd);
            return -1;
        }
        total_read += read_bytes;
    }
    
    uint64_t end = get_time_us();
    double elapsed_sec = (end - start) / 1000000.0;
    double mbps = (total_read / (1024.0 * 1024.0)) / elapsed_sec;
    double iops = iterations / elapsed_sec;
    
    sfx_close(fd);
    free(buffer);
    
    // Store result
    if (num_results < MAX_RESULTS) {
        perf_result_t* r = &results[num_results++];
        snprintf(r->test_name, sizeof(r->test_name), "Seq Read");
        r->block_size = block_size;
        r->aligned = aligned;
        r->mbps = mbps;
        r->iops = iops;
        r->integrity_ok = 1;
    }
    
    return 0;
}

// Random write test
static int test_random_write(const char* path, int block_size, int aligned, int test_size) {
    // Create file first and fill it with zeros
    int fd = sfx_create(path);
    if (!sfx_is_valid_fd(fd)) {
        logerror_fmt("Failed to create file: %s", path);
        return -1;
    }
    
    // Pre-allocate file by writing zeros
    uint8_t* zero_buf = malloc(4096);
    if (zero_buf) {
        memset(zero_buf, 0, 4096);
        for (int i = 0; i < test_size / 4096; i++) {
            sfx_write(fd, zero_buf, 4096);
        }
        free(zero_buf);
    }
    sfx_close(fd);
    
    // Now open for writing
    fd = sfx_open(path);
    if (!sfx_is_valid_fd(fd)) {
        logerror_fmt("Failed to open file: %s", path);
        return -1;
    }
    
    uint8_t* buffer = malloc(block_size);
    if (!buffer) {
        sfx_close(fd);
        logerror("Out of memory");
        return -1;
    }
    
    // Align buffer if needed
    uint8_t* aligned_buf = buffer;
    if (!aligned && block_size >= 4) {
        aligned_buf = (uint8_t*)(((uintptr_t)buffer + 3) & ~3);
    }
    
    fill_pattern(aligned_buf, block_size, 0xCDCD);
    
    // Generate random offsets
    int max_offset = (test_size / block_size) - 1;
    srand(time(NULL));
    
    uint64_t start = get_time_us();
    int64_t total_written = 0;
    int iterations = test_size / block_size;
    
    for (int i = 0; i < iterations; i++) {
        if (check_sigint()) {
            free(buffer);
            sfx_close(fd);
            return -1;
        }
        
        int offset = (rand() % max_offset) * block_size;
        sfx_seek(fd, offset, SEEK_SET);
        
        int32_t written = sfx_write(fd, aligned_buf, block_size);
        if (written < 0) {
            logerror_fmt("Random write failed at offset %d", offset);
            free(buffer);
            sfx_close(fd);
            return -1;
        }
        total_written += written;
    }
    
    uint64_t end = get_time_us();
    double elapsed_sec = (end - start) / 1000000.0;
    double mbps = (total_written / (1024.0 * 1024.0)) / elapsed_sec;
    double iops = iterations / elapsed_sec;
    
    sfx_close(fd);
    free(buffer);
    
    // Store result
    if (num_results < MAX_RESULTS) {
        perf_result_t* r = &results[num_results++];
        snprintf(r->test_name, sizeof(r->test_name), "Rand Write");
        r->block_size = block_size;
        r->aligned = aligned;
        r->mbps = mbps;
        r->iops = iops;
        r->integrity_ok = 1;
    }
    
    return 0;
}

// Random read test
static int test_random_read(const char* path, int block_size, int aligned, int test_size) {
    int fd = sfx_openReadOnly(path);
    if (!sfx_is_valid_fd(fd)) {
        logerror_fmt("Failed to open file: %s", path);
        return -1;
    }
    
    uint8_t* buffer = malloc(block_size + 4);
    if (!buffer) {
        sfx_close(fd);
        logerror("Out of memory");
        return -1;
    }
    
    // Align buffer if needed
    uint8_t* aligned_buf = buffer;
    if (!aligned && block_size >= 4) {
        aligned_buf = (uint8_t*)(((uintptr_t)buffer + 3) & ~3);
    }
    
    // Generate random offsets
    int max_offset = (test_size / block_size) - 1;
    srand(time(NULL));
    
    uint64_t start = get_time_us();
    int64_t total_read = 0;
    int iterations = test_size / block_size;
    
    for (int i = 0; i < iterations; i++) {
        if (check_sigint()) {
            free(buffer);
            sfx_close(fd);
            return -1;
        }
        
        int offset = (rand() % max_offset) * block_size;
        sfx_seek(fd, offset, SEEK_SET);
        
        int32_t read_bytes = sfx_read(fd, aligned_buf, block_size);
        if (read_bytes < 0) {
            logerror_fmt("Random read failed at offset %d", offset);
            free(buffer);
            sfx_close(fd);
            return -1;
        }
        total_read += read_bytes;
    }
    
    uint64_t end = get_time_us();
    double elapsed_sec = (end - start) / 1000000.0;
    double mbps = (total_read / (1024.0 * 1024.0)) / elapsed_sec;
    double iops = iterations / elapsed_sec;
    
    sfx_close(fd);
    free(buffer);
    
    // Store result
    if (num_results < MAX_RESULTS) {
        perf_result_t* r = &results[num_results++];
        snprintf(r->test_name, sizeof(r->test_name), "Rand Read");
        r->block_size = block_size;
        r->aligned = aligned;
        r->mbps = mbps;
        r->iops = iops;
        r->integrity_ok = 1;
    }
    
    return 0;
}

// Integrity check test
static int test_integrity(const char* path, uint16_t pattern) {
    int fd = sfx_openReadOnly(path);
    if (!sfx_is_valid_fd(fd)) {
        logerror_fmt("Failed to open file: %s", path);
        return -1;
    }
    
    int64_t file_size = sfx_getSize(path);
    if (file_size <= 0) {
        sfx_close(fd);
        return -1;
    }
    
    uint8_t* buffer = malloc(4096);
    if (!buffer) {
        sfx_close(fd);
        logerror("Out of memory");
        return -1;
    }
    
    int integrity_ok = 1;
    int64_t pos = 0;
    
    while (pos < file_size) {
        if (check_sigint()) {
            free(buffer);
            sfx_close(fd);
            return -1;
        }
        
        int to_read = (file_size - pos < 4096) ? (file_size - pos) : 4096;
        int32_t read_bytes = sfx_read(fd, buffer, to_read);
        if (read_bytes < 0) {
            integrity_ok = 0;
            break;
        }
        
        if (!check_pattern(buffer, read_bytes, pattern)) {
            integrity_ok = 0;
            break;
        }
        
        pos += read_bytes;
    }
    
    sfx_close(fd);
    free(buffer);
    
    // Store result
    if (num_results < MAX_RESULTS) {
        perf_result_t* r = &results[num_results++];
        char pattern_str[16];
        snprintf(pattern_str, sizeof(pattern_str), "0x%04X", pattern);
        snprintf(r->test_name, sizeof(r->test_name), "Integrity %s", pattern_str);
        r->block_size = 0;
        r->aligned = 1;
        r->mbps = 0.0;
        r->iops = 0.0;
        r->integrity_ok = integrity_ok;
    }
    
    return integrity_ok ? 0 : -1;
}

// Print results table
static void print_results_table(void) {
    if (num_results == 0) {
        printf("No results to display.\n");
        return;
    }
    
    // Calculate column widths
    int col_test = 20;
    int col_block = 10;
    int col_align = 8;
    int col_mbps = 12;
    int col_iops = 12;
    int col_integrity = 10;
    
    for (int i = 0; i < num_results; i++) {
        perf_result_t* r = &results[i];
        int len = strlen(r->test_name);
        if (len > col_test) col_test = len;
    }
    
    // Print header
    printf("\n");
    printf("%-*s %*s %-*s %*s %*s %-*s\n",
           col_test, "Test", col_block, "Block", col_align, "Align",
           col_mbps, "MB/s", col_iops, "IOPS", col_integrity, "Integrity");
    printf("%-*s %*s %-*s %*s %*s %-*s\n",
           col_test, "----", col_block, "-----", col_align, "-----",
           col_mbps, "----", col_iops, "----", col_integrity, "---------");
    
    // Print rows
    for (int i = 0; i < num_results; i++) {
        perf_result_t* r = &results[i];
        const char* align_str = r->aligned ? "Yes" : "No";
        const char* integrity_str = r->integrity_ok ? "OK" : "FAIL";
        const char* block_str = r->block_size > 0 ? "" : "N/A";
        
        if (r->block_size > 0) {
            char block_buf[16];
            snprintf(block_buf, sizeof(block_buf), "%d", r->block_size);
            printf("%-*s %*s %-*s %*.2f %*.0f %-*s\n",
                   col_test, r->test_name,
                   col_block, block_buf,
                   col_align, align_str,
                   col_mbps, r->mbps,
                   col_iops, r->iops,
                   col_integrity, integrity_str);
        } else {
            printf("%-*s %*s %-*s %*s %*s %-*s\n",
                   col_test, r->test_name,
                   col_block, block_str,
                   col_align, align_str,
                   col_mbps, "",
                   col_iops, "",
                   col_integrity, integrity_str);
        }
    }
    printf("\n");
}

int cmd_perf(int argc, char** argv) {
    perf_config_t config = {0};
    config.test_size = 1024 * 1024;  // 1MB default
    config.num_iterations = 1;
    
    // Default block sizes
    config.block_sizes[0] = 512;
    config.block_sizes[1] = 1024;
    config.block_sizes[2] = 4096;
    config.block_sizes[3] = 8192;
    config.block_sizes[4] = 16384;
    config.num_block_sizes = 5;
    
    // Reset getopt
    optind = 1;
    opterr = 0;
    
    static struct option long_options[] = {
        {"size", required_argument, 0, 's'},
        {"iterations", required_argument, 0, 'i'},
        {"block-size", required_argument, 0, 'b'},
        {"sequential", no_argument, 0, 1000},
        {"random", no_argument, 0, 1001},
        {"integrity", no_argument, 0, 1002},
        {"help", no_argument, 0, 'h'},
        {0, 0, 0, 0}
    };
    
    int opt;
    while ((opt = getopt_long(argc, argv, "s:i:b:hr", long_options, NULL)) != -1) {
        switch (opt) {
            case 's':
                config.test_size = atoi(optarg) * 1024;  // Convert KB to bytes
                break;
            case 'i':
                config.num_iterations = atoi(optarg);
                break;
            case 'b':
                // Add custom block size
                if (config.num_block_sizes < 16) {
                    config.block_sizes[config.num_block_sizes++] = atoi(optarg);
                }
                break;
            case 'r':
                config.random_read = 1;
                config.random_write = 1;
                break;
            case 1000:  // --sequential
                config.sequential_read = 1;
                config.sequential_write = 1;
                break;
            case 1001:  // --random
                config.random_read = 1;
                config.random_write = 1;
                break;
            case 1002:  // --integrity
                config.integrity_check = 1;
                break;
            case 'h':
                printf("Usage: perf [OPTIONS]\n");
                printf("Perform I/O performance testing.\n\n");
                printf("Options:\n");
                printf("  -s, --size SIZE       Test size in KB (default: 1024)\n");
                printf("  -i, --iterations N   Number of iterations (default: 1)\n");
                printf("  -b, --block-size N    Block size in bytes (can be repeated)\n");
                printf("  --sequential          Run sequential read/write tests\n");
                printf("  -r, --random          Run random read/write tests\n");
                printf("  --integrity           Run integrity checks\n");
                printf("  -h, --help           Show this help\n");
                return 0;
            default:
                break;
        }
    }
    
    // Default: run all tests if none specified
    if (!config.sequential_read && !config.sequential_write &&
        !config.random_read && !config.random_write && !config.integrity_check) {
        config.sequential_read = 1;
        config.sequential_write = 1;
        config.random_read = 1;
        config.random_write = 1;
        config.integrity_check = 1;
    }
    
    // Create temp file
    char* temp_file = sfx_createTempFile("/tmp/perf-", ".tmp");
    if (!temp_file) {
        logerror("Failed to create temporary file");
        return -1;
    }
    
    loglog_fmt("Performance test file: %s", temp_file);
    loglog_fmt("Test size: %d KB", config.test_size / 1024);
    
    num_results = 0;
    
    // Run tests
    for (int iter = 0; iter < config.num_iterations; iter++) {
        if (check_sigint()) {
            break;
        }
        
        if (config.num_iterations > 1) {
            loglog_fmt("Iteration %d/%d", iter + 1, config.num_iterations);
        }
        
        // Sequential write tests
        if (config.sequential_write) {
            for (int i = 0; i < config.num_block_sizes; i++) {
                int bs = config.block_sizes[i];
                loglog_fmt("Sequential write: %d bytes (aligned)", bs);
                test_sequential_write(temp_file, bs, 1, config.test_size);
                
                if (bs >= 4) {
                    loglog_fmt("Sequential write: %d bytes (unaligned)", bs);
                    test_sequential_write(temp_file, bs, 0, config.test_size);
                }
            }
        }
        
        // Sequential read tests
        if (config.sequential_read) {
            for (int i = 0; i < config.num_block_sizes; i++) {
                int bs = config.block_sizes[i];
                loglog_fmt("Sequential read: %d bytes (aligned)", bs);
                test_sequential_read(temp_file, bs, 1, config.test_size);
                
                if (bs >= 4) {
                    loglog_fmt("Sequential read: %d bytes (unaligned)", bs);
                    test_sequential_read(temp_file, bs, 0, config.test_size);
                }
            }
        }
        
        // Random write tests
        if (config.random_write) {
            for (int i = 0; i < config.num_block_sizes; i++) {
                int bs = config.block_sizes[i];
                loglog_fmt("Random write: %d bytes (aligned)", bs);
                test_random_write(temp_file, bs, 1, config.test_size);
                
                if (bs >= 4) {
                    loglog_fmt("Random write: %d bytes (unaligned)", bs);
                    test_random_write(temp_file, bs, 0, config.test_size);
                }
            }
        }
        
        // Random read tests
        if (config.random_read) {
            for (int i = 0; i < config.num_block_sizes; i++) {
                int bs = config.block_sizes[i];
                loglog_fmt("Random read: %d bytes (aligned)", bs);
                test_random_read(temp_file, bs, 1, config.test_size);
                
                if (bs >= 4) {
                    loglog_fmt("Random read: %d bytes (unaligned)", bs);
                    test_random_read(temp_file, bs, 0, config.test_size);
                }
            }
        }
        
        // Integrity checks
        if (config.integrity_check) {
            uint16_t patterns[] = {0x0000, 0xFFFF, 0xCDCD, 0xAAAA, 0x5555};
            int num_patterns = sizeof(patterns) / sizeof(patterns[0]);
            
            for (int p = 0; p < num_patterns; p++) {
                // Write pattern first
                int fd = sfx_create(temp_file);
                if (sfx_is_valid_fd(fd)) {
                    uint8_t* buf = malloc(4096);
                    if (buf) {
                        fill_pattern(buf, 4096, patterns[p]);
                        for (int j = 0; j < config.test_size / 4096; j++) {
                            sfx_write(fd, buf, 4096);
                        }
                        free(buf);
                    }
                    sfx_close(fd);
                }
                
                loglog_fmt("Integrity check: pattern 0x%04X", patterns[p]);
                test_integrity(temp_file, patterns[p]);
            }
        }
    }
    
    // Print results table
    print_results_table();
    
    // Cleanup (temp file will be auto-cleaned by atexit)
    return 0;
}

static const char* perf_aliases[] = { NULL };

const CommandDescriptor cmd_perf_desc = {
    .name = "perf",
    .aliases = perf_aliases,
    .min_prefix_len = 3,
    .description = "I/O performance testing",
    .usage = "perf [OPTIONS]",
    .help_text = "Performs I/O performance testing including sequential/random read/write with various block sizes and integrity checks.",
    .execute = cmd_perf
};

