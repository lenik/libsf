#include "../sf-cmd.h"
#include "sf-base.h"
#include <bas/cli/opt_parser.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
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

// Progress bar state
static int progress_enabled = 1;
static int last_progress_percent = -1;

// Get current time in microseconds
static uint64_t get_time_us(void) {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (uint64_t)tv.tv_sec * 1000000ULL + (uint64_t)tv.tv_usec;
}

// Update progress bar
static void update_progress(int current, int total, const char* label) {
    if (!progress_enabled || total == 0) return;
    
    int percent = (int)((double)current * 100.0 / total);
    if (percent == last_progress_percent && current < total) return;
    last_progress_percent = percent;
    
    int bar_width = 40;
    int filled = (int)((double)percent / 100.0 * bar_width);
    
    printf("\r%s [", label);
    for (int i = 0; i < bar_width; i++) {
        if (i < filled) {
            printf("=");
        } else if (i == filled) {
            printf(">");
        } else {
            printf(" ");
        }
    }
    printf("] %3d%%", percent);
    fflush(stdout);
    
    if (current >= total) {
        printf("\n");
        last_progress_percent = -1;
    }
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
    drive_config *config = require_config();
    int fd = sfx_create(config, path);
    if (!is_valid_fd( fd)) {
        logerror_fmt("Failed to create file: %s", path);
        return -1;
    }
    
    uint8_t* buffer = malloc(block_size);
    if (!buffer) {
        sfx_close(config, fd);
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
            printf("\n");
            free(buffer);
            sfx_close(config, fd);
            return -1;
        }
        
        // Update progress every 1% or every 100 iterations, whichever is more frequent
        if (i % (iterations / 100 + 1) == 0 || i == iterations - 1) {
            update_progress(i + 1, iterations, "Writing");
        }
        
        int32_t written = sfx_write(config,  fd, aligned_buf, block_size);
        if (written < 0) {
            printf("\n");
            logerror_fmt("Write failed at iteration %d", i);
            free(buffer);
            sfx_close(config, fd);
            return -1;
        }
        total_written += written;
    }
    
    uint64_t end = get_time_us();
    double elapsed_sec = (end - start) / 1000000.0;
    double mbps = (total_written / (1024.0 * 1024.0)) / elapsed_sec;
    double iops = iterations / elapsed_sec;
    
    sfx_close(config, fd);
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
    drive_config *config = require_config();
    
    int fd = sfx_openReadOnly(config, path);
    if (!is_valid_fd( fd)) {
        logerror_fmt("Failed to open file: %s", path);
        return -1;
    }
    
    uint8_t* buffer = malloc(block_size + 4);
    if (!buffer) {
        sfx_close(config, fd);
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
            printf("\n");
            free(buffer);
            sfx_close(config, fd);
            return -1;
        }
        
        // Update progress every 1% or every 100 iterations, whichever is more frequent
        if (i % (iterations / 100 + 1) == 0 || i == iterations - 1) {
            update_progress(i + 1, iterations, "Reading");
        }
        
        int32_t read_bytes = sfx_read(config, fd, aligned_buf, block_size);
        if (read_bytes < 0) {
            printf("\n");
            logerror_fmt("Read failed at iteration %d", i);
            free(buffer);
            sfx_close(config, fd);
            return -1;
        }
        total_read += read_bytes;
    }
    
    uint64_t end = get_time_us();
    double elapsed_sec = (end - start) / 1000000.0;
    double mbps = (total_read / (1024.0 * 1024.0)) / elapsed_sec;
    double iops = iterations / elapsed_sec;
    
    sfx_close(config, fd);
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
    drive_config *config = require_config();
    
    // Create file first and fill it with zeros
    int fd = sfx_create(config, path);
    if (!is_valid_fd( fd)) {
        logerror_fmt("Failed to create file: %s", path);
        return -1;
    }
    
    // Pre-allocate file by writing zeros
    uint8_t* zero_buf = malloc(4096);
    if (zero_buf) {
        memset(zero_buf, 0, 4096);
        for (int i = 0; i < test_size / 4096; i++) {
            sfx_write(config,  fd, zero_buf, 4096);
        }
        free(zero_buf);
    }
    sfx_close(config, fd);
    
    // Now open for writing
    fd = sfx_open(config, path);
    if (!is_valid_fd( fd)) {
        logerror_fmt("Failed to open file: %s", path);
        return -1;
    }
    
    uint8_t* buffer = malloc(block_size);
    if (!buffer) {
        sfx_close(config, fd);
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
            printf("\n");
            free(buffer);
            sfx_close(config, fd);
            return -1;
        }
        
        // Update progress every 1% or every 100 iterations, whichever is more frequent
        if (i % (iterations / 100 + 1) == 0 || i == iterations - 1) {
            update_progress(i + 1, iterations, "Random Write");
        }
        
        int offset = (rand() % max_offset) * block_size;
        sfx_seek(config, fd, offset, SEEK_SET);
        
        int32_t written = sfx_write(config,  fd, aligned_buf, block_size);
        if (written < 0) {
            printf("\n");
            logerror_fmt("Random write failed at offset %d", offset);
            free(buffer);
            sfx_close(config, fd);
            return -1;
        }
        total_written += written;
    }
    
    uint64_t end = get_time_us();
    double elapsed_sec = (end - start) / 1000000.0;
    double mbps = (total_written / (1024.0 * 1024.0)) / elapsed_sec;
    double iops = iterations / elapsed_sec;
    
    sfx_close(config, fd);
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
static int test_random_read(drive_config* config, const char* path, int block_size, int aligned, int test_size) {
    int fd = sfx_openReadOnly(config, path);
    if (!is_valid_fd( fd)) {
        logerror_fmt("Failed to open file: %s", path);
        return -1;
    }
    
    uint8_t* buffer = malloc(block_size + 4);
    if (!buffer) {
        sfx_close(config, fd);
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
            printf("\n");
            free(buffer);
            sfx_close(config, fd);
            return -1;
        }
        
        // Update progress every 1% or every 100 iterations, whichever is more frequent
        if (i % (iterations / 100 + 1) == 0 || i == iterations - 1) {
            update_progress(i + 1, iterations, "Random Read");
        }
        
        int offset = (rand() % max_offset) * block_size;
        sfx_seek(config, fd, offset, SEEK_SET);
        
        int32_t read_bytes = sfx_read(config, fd, aligned_buf, block_size);
        if (read_bytes < 0) {
            printf("\n");
            logerror_fmt("Random read failed at offset %d", offset);
            free(buffer);
            sfx_close(config, fd);
            return -1;
        }
        total_read += read_bytes;
    }
    
    uint64_t end = get_time_us();
    double elapsed_sec = (end - start) / 1000000.0;
    double mbps = (total_read / (1024.0 * 1024.0)) / elapsed_sec;
    double iops = iterations / elapsed_sec;
    
    sfx_close(config, fd);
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
static int test_integrity(drive_config* config, const char* path, uint16_t pattern) {
    int fd = sfx_openReadOnly(config, path);
    if (!is_valid_fd( fd)) {
        logerror_fmt("Failed to open file: %s", path);
        return -1;
    }
    
    int64_t file_size = sfx_getSize(config, path);
    if (file_size <= 0) {
        sfx_close(config, fd);
        return -1;
    }
    
    uint8_t* buffer = malloc(4096);
    if (!buffer) {
        sfx_close(config, fd);
        logerror("Out of memory");
        return -1;
    }
    
    int integrity_ok = 1;
    int64_t pos = 0;
    int64_t total_chunks = (file_size + 4095) / 4096;
    int64_t current_chunk = 0;
    
    while (pos < file_size) {
        if (check_sigint()) {
            printf("\n");
            free(buffer);
            sfx_close(config, fd);
            return -1;
        }
        
        // Update progress
        if (current_chunk % (total_chunks / 100 + 1) == 0 || pos >= file_size - 4096) {
            update_progress((int)current_chunk + 1, (int)total_chunks, "Checking");
        }
        
        int to_read = (file_size - pos < 4096) ? (file_size - pos) : 4096;
        int32_t read_bytes = sfx_read(config, fd, buffer, to_read);
        if (read_bytes < 0) {
            printf("\n");
            integrity_ok = 0;
            break;
        }
        
        if (!check_pattern(buffer, read_bytes, pattern)) {
            printf("\n");
            integrity_ok = 0;
            break;
        }
        
        pos += read_bytes;
        current_chunk++;
    }
    
    sfx_close(config, fd);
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

// Print verbose summary of what will be tested
static void print_test_plan(const perf_config_t* perf_config) {
    printf("\n=== Performance Test Plan ===\n");
    printf("Test size: %d KB (%d bytes)\n", perf_config->test_size / 1024, perf_config->test_size);
    printf("Iterations: %d\n", perf_config->num_iterations);
    printf("Block sizes: ");
    for (int i = 0; i < perf_config->num_block_sizes; i++) {
        printf("%d", perf_config->block_sizes[i]);
        if (i < perf_config->num_block_sizes - 1) printf(", ");
    }
    printf("\n\nTests to run:\n");
    
    int test_count = 0;
    if (perf_config->sequential_write) {
        printf("  [X] Sequential Write tests");
        int count = 0;
        for (int i = 0; i < perf_config->num_block_sizes; i++) {
            if (perf_config->block_sizes[i] >= 4) count += 2;  // aligned + unaligned
            else count += 1;  // aligned only
        }
        printf(" (%d variants)\n", count);
        test_count += count;
    } else {
        printf("  [ ] Sequential Write tests\n");
    }

    if (perf_config->sequential_read) {
        printf("  [X] Sequential Read tests");
        int count = 0;
        for (int i = 0; i < perf_config->num_block_sizes; i++) {
            if (perf_config->block_sizes[i] >= 4) count += 2;  // aligned + unaligned
            else count += 1;  // aligned only
        }
        printf(" (%d variants)\n", count);
        test_count += count;
    } else {
        printf("  [ ] Sequential Read tests\n");
    }

    if (perf_config->random_write) {
        printf("  [X] Random Write tests");
        int count = 0;
        for (int i = 0; i < perf_config->num_block_sizes; i++) {
            if (perf_config->block_sizes[i] >= 4) count += 2;  // aligned + unaligned
            else count += 1;  // aligned only
        }
        printf(" (%d variants)\n", count);
        test_count += count;
    } else {
        printf("  [ ] Random Write tests\n");
    }
    
    if (perf_config->random_read) {
        printf("  [X] Random Read tests");
        int count = 0;
        for (int i = 0; i < perf_config->num_block_sizes; i++) {
            if (perf_config->block_sizes[i] >= 4) count += 2;  // aligned + unaligned
            else count += 1;  // aligned only
        }
        printf(" (%d variants)\n", count);
        test_count += count;
    } else {
        printf("  [ ] Random Read tests\n");
    }
    
    if (perf_config->integrity_check) {
        printf("  [X] Integrity Check tests (5 patterns)\n");
        test_count += 5;
    } else {
        printf("  [ ] Integrity Check tests\n");
    }

    printf("\nTotal: %d test variants x %d iteration(s) = %d total tests\n",
           test_count, perf_config->num_iterations, test_count * perf_config->num_iterations);
    printf("================================\n\n");
}

// Print results table
static void print_results_table(void) {
    if (num_results == 0) {
        printf("No results to display.\n");
        return;
    }
    
    // Safety check: ensure num_results doesn't exceed array bounds
    if (num_results > MAX_RESULTS) {
        num_results = MAX_RESULTS;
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
        // Ensure test_name is null-terminated
        r->test_name[sizeof(r->test_name) - 1] = '\0';
        int len = strlen(r->test_name);
        if (len > col_test) col_test = len;
    }
    
    // Ensure column widths are reasonable (prevent format string issues)
    if (col_test < 10) col_test = 10;
    if (col_test > 100) col_test = 100;
    if (col_block < 5) col_block = 5;
    if (col_block > 50) col_block = 50;
    if (col_align < 5) col_align = 5;
    if (col_align > 20) col_align = 20;
    if (col_mbps < 5) col_mbps = 5;
    if (col_mbps > 50) col_mbps = 50;
    if (col_iops < 5) col_iops = 5;
    if (col_iops > 50) col_iops = 50;
    if (col_integrity < 5) col_integrity = 5;
    if (col_integrity > 20) col_integrity = 20;
    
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
        if (i >= MAX_RESULTS) break;  // Safety check
        
        perf_result_t* r = &results[i];
        if (!r) continue;  // Safety check
        
        // Ensure test_name is null-terminated
        r->test_name[sizeof(r->test_name) - 1] = '\0';
        const char* test_name = r->test_name[0] ? r->test_name : "(unknown)";
        const char* align_str = r->aligned ? "Yes" : "No";
        const char* integrity_str = r->integrity_ok ? "OK" : "FAIL";
        const char* block_str = r->block_size > 0 ? "" : "N/A";
        
        // Validate numeric values to prevent format string issues
        double mbps = r->mbps;
        double iops = r->iops;
        // Check for NaN or infinity
        if (mbps != mbps || mbps < 0.0 || mbps > 1e6) mbps = 0.0;  // Sanitize
        if (iops != iops || iops < 0.0 || iops > 1e9) iops = 0.0;  // Sanitize
        
        if (r->block_size > 0) {
            char block_buf[16];
            snprintf(block_buf, sizeof(block_buf), "%d", r->block_size);
            block_buf[sizeof(block_buf) - 1] = '\0';
            printf("%-*s %*s %-*s %*.2f %*.0f %-*s\n",
                   col_test, test_name,
                   col_block, block_buf,
                   col_align, align_str,
                   col_mbps, mbps,
                   col_iops, iops,
                   col_integrity, integrity_str);
        } else {
            printf("%-*s %*s %-*s %*s %*s %-*s\n",
                   col_test, test_name,
                   col_block, block_str,
                   col_align, align_str,
                   col_mbps, "",
                   col_iops, "",
                   col_integrity, integrity_str);
        }
    }
    printf("\n");
    fflush(stdout);
}

int cmd_perf(int argc, char** argv) {
    perf_config_t config = {0};
    config.test_size = 1024 * 1024;  // 1MB default
    config.num_iterations = 1;
    
    // Default block sizes
    drive_config *drive_config = require_config();
    config.block_sizes[0] = 512;
    config.block_sizes[1] = 1024;
    config.block_sizes[2] = 4096;
    config.block_sizes[3] = 8192;
    config.block_sizes[4] = 16384;
    config.num_block_sizes = 5;
    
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
    
    opt_parser_t parser;
    opt_parser_init(&parser);
    
    int opt;
    int show_help_flag = 0;
    // Only parse options if there are arguments (argc > 1, since argv[0] is command name)
    while (argc > 1 && (opt = opt_parse_long(&parser, argc, argv, "s:i:b:hr", long_options, NULL)) != -1) {
        switch (opt) {
            case 's':
                if (parser.optarg) {
                config.test_size = atoi(parser.optarg) * 1024;  // Convert KB to bytes
                }
                break;
            case 'i':
                if (parser.optarg) {
                config.num_iterations = atoi(parser.optarg);
                }
                break;
            case 'b':
                // Add custom block size
                if (parser.optarg && config.num_block_sizes < 16) {
                    config.block_sizes[config.num_block_sizes++] = atoi(parser.optarg);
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
                show_help_flag = 1;
                break;
            default:
                break;
        }
    }
    
    if (show_help_flag) {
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
    char* temp_file = sfx_createTempFile(drive_config, "/tmp/perf-", ".tmp");
    if (!temp_file) {
        logerror("Failed to create temporary file");
        return -1;
    }
    
    printf("Performance test file: %s\n", temp_file);
    
    // Print verbose test plan
    print_test_plan(&config);
    
    // Initialize results array
    num_results = 0;
    memset(results, 0, sizeof(results));
    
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
                printf("Sequential write: %d bytes (aligned)\n", bs);
                test_sequential_write(temp_file, bs, 1, config.test_size);
                
                if (bs >= 4) {
                    printf("Sequential write: %d bytes (unaligned)\n", bs);
                    test_sequential_write(temp_file, bs, 0, config.test_size);
                }
            }
        }
        
        // Sequential read tests
        if (config.sequential_read) {
            for (int i = 0; i < config.num_block_sizes; i++) {
                int bs = config.block_sizes[i];
                printf("Sequential read: %d bytes (aligned)\n", bs);
                test_sequential_read(temp_file, bs, 1, config.test_size);
                
                if (bs >= 4) {
                    printf("Sequential read: %d bytes (unaligned)\n", bs);
                    test_sequential_read(temp_file, bs, 0, config.test_size);
                }
            }
        }
        
        // Random write tests
        if (config.random_write) {
            for (int i = 0; i < config.num_block_sizes; i++) {
                int bs = config.block_sizes[i];
                printf("Random write: %d bytes (aligned)\n", bs);
                test_random_write(temp_file, bs, 1, config.test_size);
                
                if (bs >= 4) {
                    printf("Random write: %d bytes (unaligned)\n", bs);
                    test_random_write(temp_file, bs, 0, config.test_size);
                }
            }
        }
        
        // Random read tests
        if (config.random_read) {
            for (int i = 0; i < config.num_block_sizes; i++) {
                int bs = config.block_sizes[i];
                printf("Random read: %d bytes (aligned)\n", bs);
                test_random_read(drive_config, temp_file, bs, 1, config.test_size);

                if (bs >= 4) {
                    printf("Random read: %d bytes (unaligned)\n", bs);
                    test_random_read(drive_config, temp_file, bs, 0, config.test_size);
                }
            }
        }
        
        // Integrity checks
        if (config.integrity_check) {
            uint16_t patterns[] = {0x0000, 0xFFFF, 0xCDCD, 0xAAAA, 0x5555};
            int num_patterns = sizeof(patterns) / sizeof(patterns[0]);
            
            for (int p = 0; p < num_patterns; p++) {
                // Write pattern first
                printf("Integrity check: pattern 0x%04X (preparing...)\n", patterns[p]);
                int fd = sfx_create(drive_config, temp_file);
                if (is_valid_fd( fd)) {
                    uint8_t* buf = malloc(4096);
                    if (buf) {
                        fill_pattern(buf, 4096, patterns[p]);
                        int write_iterations = config.test_size / 4096;
                        for (int j = 0; j < write_iterations; j++) {
                            if (j % (write_iterations / 100 + 1) == 0 || j == write_iterations - 1) {
                                update_progress(j + 1, write_iterations, "Preparing");
                            }
                            sfx_write(drive_config,  fd, buf, 4096);
                        }
                        free(buf);
                    }
                    sfx_close(drive_config, fd);
                }
                
                printf("Integrity check: pattern 0x%04X\n", patterns[p]);
                test_integrity(drive_config, temp_file, patterns[p]);
            }
        }
    }
    
    // Print results table
    print_results_table();
    
    // Flush all output before returning
    fflush(stdout);
    fflush(stderr);
    
    // Cleanup (temp file will be auto-cleaned by atexit)
    // Note: temp_file is allocated by sfx_createTempFile and will be freed by atexit handler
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

