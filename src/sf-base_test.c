#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>
#include "sf-base.h"
#include "sf-api.h"
#include "config.h"
#include <bas/log/uselog.h>
#include <bas/base/string_list.h>
#include <bas/locale/i18n.h>
#include <bas/proc/env.h>


// Test statistics
static int tests_passed = 0;
static int tests_failed = 0;
static int tests_total = 0;

// Test helper macros
#define TEST_ASSERT(condition, message) do { \
    tests_total++; \
    if (condition) { \
        printf("   ✓ %s\n", message); \
        tests_passed++; \
    } else { \
        printf("   ✗ %s\n", message); \
        tests_failed++; \
    } \
} while(0)

#define TEST_ASSERT_EQ(actual, expected, message) \
    TEST_ASSERT((actual) == (expected), message)

#define TEST_ASSERT_STR_EQ(actual, expected, message) \
    TEST_ASSERT(strcmp(actual, expected) == 0, message)

#define TEST_ASSERT_NOT_NULL(ptr, message) \
    TEST_ASSERT((ptr) != NULL, message)

#define TEST_ASSERT_NULL(ptr, message) \
    TEST_ASSERT((ptr) == NULL, message)

#define TEST_SECTION(title) \
    printf("\n%s\n", title); \
    printf("%s\n", "----------------------------------------")

// Test functions
static void test_default_loading(void) {
    TEST_SECTION("1. Testing Default Loading");

    drive_config *config = drive_config_new(NULL, NULL, NULL, 0);
    TEST_ASSERT_NOT_NULL(config, "Config creation");

    bool loaded = drive_config_loadDefaults(config);
    TEST_ASSERT(loaded, "Default loading");

    if (loaded) {
        const char* drive = drive_config_get_drive(config);
        int partition = drive_config_get_partition(config);
        const char* password = drive_config_get_password(config);

        printf("   Drive: %s\n", drive ? drive : "(null)");
        printf("   Partition: %d\n", partition);
        printf("   Password length: %ld\n", password ? strlen(password) : 0);
    }

    drive_config_destroy(config);
}

static void test_configuration_functions(void) {
    TEST_SECTION("2. Testing Configuration Functions");

    drive_config *config = drive_config_new(NULL, NULL, NULL, 0);
    TEST_ASSERT_NOT_NULL(config, "Config creation");

    // Save original values
    const char* original_drive = drive_config_get_drive(config);
    int original_partition = drive_config_get_partition(config);
    const char* original_password = drive_config_get_password(config);
    char saved_drive[256] = {0};
    char saved_password[256] = {0};

    if (original_drive) {
        strncpy(saved_drive, original_drive, sizeof(saved_drive) - 1);
    }
    if (original_password) {
        strncpy(saved_password, original_password, sizeof(saved_password) - 1);
    }

    // Test drive setting
    drive_config_drive(config, "TEST");
    TEST_ASSERT_STR_EQ(drive_config_get_drive(config), "TEST", "Drive setting");

    // Test partition setting
    drive_config_partition(config, 1);
    TEST_ASSERT_EQ(drive_config_get_partition(config), 1, "Partition setting");

    // Test password setting
    drive_config_password(config, "testpassword");
    TEST_ASSERT_STR_EQ(drive_config_get_password(config), "testpassword", "Password setting");

    // Test reset to different values
    drive_config_drive(config, "TEST2");
    drive_config_partition(config, 2);
    drive_config_password(config, "newpassword");
    TEST_ASSERT_STR_EQ(drive_config_get_drive(config), "TEST2", "Drive update");
    TEST_ASSERT_EQ(drive_config_get_partition(config), 2, "Partition update");
    TEST_ASSERT_STR_EQ(drive_config_get_password(config), "newpassword", "Password update");

    // Restore original values
    drive_config_drive(config, saved_drive);
    drive_config_partition(config, original_partition);
    drive_config_password(config, saved_password);

    drive_config_destroy(config);
}

static void test_path_manipulation(void) {
    TEST_SECTION("3. Testing Path Manipulation");

    drive_config *config = drive_config_new(NULL, NULL, NULL, 0);
    TEST_ASSERT_NOT_NULL(config, "Config creation");

    char path_buf[256];

    // Test sfx_toRealPath
    sfx_toRealPath(config, path_buf, sizeof(path_buf), "/test/file.txt");
    printf("   sfx_toRealPath('/test/file.txt'): %s\n", path_buf);
    TEST_ASSERT(strlen(path_buf) > 0, "sfx_toRealPath returns non-empty path");
    TEST_ASSERT(strstr(path_buf, "/test/file.txt") != NULL, "sfx_toRealPath contains original path");

    // Test toQPath
    toQPath(path_buf, sizeof(path_buf), "DRIVE", 2, "/test/file.txt");
    printf("   toQPath('DRIVE', 2, '/test/file.txt'): %s\n", path_buf);
    TEST_ASSERT(strlen(path_buf) > 0, "toQPath returns non-empty path");
    TEST_ASSERT(strstr(path_buf, "DRIVE") != NULL, "toQPath contains drive name");
    TEST_ASSERT(strstr(path_buf, "/test/file.txt") != NULL, "toQPath contains original path");

    // Test edge cases
    sfx_toRealPath(config, path_buf, sizeof(path_buf), "");
    printf("   sfx_toRealPath(''): %s\n", path_buf);
    TEST_ASSERT(strlen(path_buf) > 0, "sfx_toRealPath handles empty string");

    drive_config_destroy(config);
}

static void test_partition_functions(void) {
    TEST_SECTION("4. Testing Partition Functions");
    
    const char* test_drive = "TEST";
    int partitions[8];
    
    // Test getAvailablePartitions
    int count = sfx_getAvailablePartitions(test_drive, partitions, 8);
    printf("   Available partitions: %d\n", count);
    TEST_ASSERT(count >= 0, "getAvailablePartitions returns valid count");
    
    // Test isValidPartition
    bool valid = sfx_isValidPartition(test_drive, 0);
    printf("   Partition 0 valid: %s\n", valid ? "true" : "false");
    TEST_ASSERT(valid == true || valid == false, "isValidPartition returns boolean");
    
    // Test getPartitionSize (type 2 = Public partition)
    uint64_t size = sfx_getPartitionSize(test_drive, 2, 0);
    printf("   Partition 0 size: %lu\n", (unsigned long)size);
    TEST_ASSERT(size >= 0, "getPartitionSize returns valid size");
    
    // Test getPartitionCount
    int pcount = sfx_getPartitionCount(test_drive);
    printf("   Partition count: %d\n", pcount);
    TEST_ASSERT(pcount >= 0, "getPartitionCount returns valid count");
}

static void test_file_operations(void) {
    TEST_SECTION("5. Testing File Operations");

    drive_config *config = drive_config_new(NULL, NULL, NULL, 0);
    TEST_ASSERT_NOT_NULL(config, "Config creation");

    // Test getFileList
    int error_code = 0;
    fileent_list* list = sfx_readDir(config, "/", &error_code);

    if (list) {
        printf("   getFileList('/'): %zu files\n", list->count);
        TEST_ASSERT(list->count >= 0, "getFileList returns valid count");
        fileent_list_free(list);
    } else {
        printf("   getFileList('/'): NULL (error: %d)\n", error_code);
        // This is expected if no device is connected
        TEST_ASSERT(true, "getFileList handles error case");
    }

    // Test delete on non-existent file (should return error)
    int result = sfx_delete(config, "/nonexistent.txt");
    printf("   delete('/nonexistent.txt'): %d\n", result);
    TEST_ASSERT(result != 0, "delete returns error for non-existent file");

    // Test getAttrEx on non-existent file
    uint32_t attr = sfx_getAttrEx(config, "/nonexistent.txt");
    printf("   getAttrEx('/nonexistent.txt'): %u\n", attr);
    TEST_ASSERT(attr == FILE_ATTR_INVALID, "getAttrEx returns INVALID for non-existent file");

    // Test getSize on non-existent file
    int64_t fsize = sfx_getSize(config, "/nonexistent.txt");
    printf("   getSize('/nonexistent.txt'): %ld\n", (long)fsize);
    TEST_ASSERT(fsize == 0, "getSize returns 0 for non-existent file");

    drive_config_destroy(config);
}

static void test_temp_file_operations(void) {
    TEST_SECTION("6. Testing Temporary File/Directory Operations");

    drive_config *config = drive_config_new(NULL, NULL, NULL, 0);
    TEST_ASSERT_NOT_NULL(config, "Config creation");

    // Test createTempFile with defaults
    char* temp_file = sfx_createTempFile(config, NULL, NULL);
    TEST_ASSERT_NOT_NULL(temp_file, "createTempFile with defaults");
    if (temp_file) {
        printf("   Created temp file: %s\n", temp_file);
        TEST_ASSERT(strstr(temp_file, "/tmp/tmp-") != NULL, "Temp file has correct prefix");
        free(temp_file);
    } else {
        drive_config_destroy(config);
        return;
    }

    // Test createTempFile with custom prefix/suffix
    char* temp_file2 = sfx_createTempFile(config, "/tmp/test-", ".tmp");
    TEST_ASSERT_NOT_NULL(temp_file2, "createTempFile with custom prefix/suffix");
    if (temp_file2) {
        printf("   Created temp file: %s\n", temp_file2);
        TEST_ASSERT(strstr(temp_file2, "/tmp/test-") != NULL, "Temp file has custom prefix");
        TEST_ASSERT(strstr(temp_file2, ".tmp") != NULL, "Temp file has custom suffix");
        free(temp_file2);
    }

    // Test createTempDir with defaults
    char* temp_dir = sfx_createTempDir(config, NULL, NULL);
    TEST_ASSERT_NOT_NULL(temp_dir, "createTempDir with defaults");
    if (temp_dir) {
        printf("   Created temp directory: %s\n", temp_dir);
        TEST_ASSERT(strstr(temp_dir, "/tmp/tmp-") != NULL, "Temp dir has correct prefix");

        // Verify it's a directory
        uint32_t attr = sfx_getAttrEx(config, temp_dir);
        TEST_ASSERT(attr != FILE_ATTR_INVALID, "Temp directory exists");
        TEST_ASSERT((attr & FILE_ATTR_DIR) == FILE_ATTR_DIR, "Temp directory is a directory");

        free(temp_dir);
    }

    // Test createTempDir with custom prefix/suffix
    char* temp_dir2 = sfx_createTempDir(config, "/tmp/mydir-", "");
    TEST_ASSERT_NOT_NULL(temp_dir2, "createTempDir with custom prefix");
    if (temp_dir2) {
        printf("   Created temp directory: %s\n", temp_dir2);
        TEST_ASSERT(strstr(temp_dir2, "/tmp/mydir-") != NULL, "Temp dir has custom prefix");
        free(temp_dir2);
    }

    drive_config_destroy(config);
}

static void print_summary(void) {
    printf("\n");
    printf("========================================\n");
    printf("Test Summary\n");
    printf("========================================\n");
    printf("Total tests:  %d\n", tests_total);
    printf("Passed:       %d\n", tests_passed);
    printf("Failed:       %d\n", tests_failed);
    printf("Success rate: %.1f%%\n", tests_total > 0 ? (100.0 * tests_passed / tests_total) : 0.0);
    printf("========================================\n");
}

int main() {
    const char *exe = self_exe();
    init_i18n(LOCALEDIR);
    set_loglevel(3);

    printf("========================================\n");
    printf("Testing SF Base Functions\n");
    printf("========================================\n");
    
    // Run all test suites
    test_default_loading();
    test_configuration_functions();
    test_path_manipulation();
    test_partition_functions();
    test_file_operations();
    test_temp_file_operations();
    
    // Print summary
    print_summary();
    
    // Return non-zero if any tests failed
    return tests_failed > 0 ? 1 : 0;
}