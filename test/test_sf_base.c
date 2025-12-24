#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "sf-base.h"

int main() {
    printf("Testing SF Base Functions\n");
    printf("========================\n");

    // Test default loading
    printf("1. Testing default loading...\n");
    if (loadDefaults()) {
        printf("   ✓ Default loading successful\n");
        printf("   Drive: %s\n", getCurrentDrive());
        printf("   Partition: %d\n", getCurrentPartition());
        printf("   Password length: %ld\n", strlen(getCurrentPassword()));
    } else {
        printf("   ✗ Default loading failed\n");
    }

    // Test setting values
    printf("\n2. Testing configuration functions...\n");
    setDrive("TEST");
    setPartition(1);
    setPassword("testpassword");
    
    if (strcmp(getCurrentDrive(), "TEST") == 0) {
        printf("   ✓ Drive setting successful\n");
    } else {
        printf("   ✗ Drive setting failed\n");
    }
    
    if (getCurrentPartition() == 1) {
        printf("   ✓ Partition setting successful\n");
    } else {
        printf("   ✗ Partition setting failed\n");
    }
    
    if (strcmp(getCurrentPassword(), "testpassword") == 0) {
        printf("   ✓ Password setting successful\n");
    } else {
        printf("   ✗ Password setting failed\n");
    }

    // Test path manipulation
    printf("\n3. Testing path manipulation...\n");
    char path_buf[256];
    toRealPath(path_buf, sizeof(path_buf), "/test/file.txt");
    printf("   Real path for '/test/file.txt': %s\n", path_buf);
    
    toQPath(path_buf, sizeof(path_buf), "DRIVE", 2, "/test/file.txt");
    printf("   Qualified path: %s\n", path_buf);

    // Test partition functions (will return 0 without actual hardware)
    printf("\n4. Testing partition functions...\n");
    int partitions[8];
    int count = getAvailablePartitions("TEST", partitions, 8);
    printf("   Available partitions: %d\n", count);
    
    bool valid = isValidPartition("TEST", 0);
    printf("   Partition 0 valid: %s\n", valid ? "true" : "false");
    
    // getPartitionSize takes: drive, type, partition
    uint64_t size = getPartitionSize("TEST", 2, 0);  // type 2 = Public partition
    printf("   Partition 0 size: %lu\n", size);
    
    int pcount = getPartitionCount("TEST");
    printf("   Partition count: %d\n", pcount);

    // Test file operations (will return errors without actual hardware)
    printf("\n5. Testing file operations...\n");
    int file_count = 0;
    int error_code = 0;
    char *file_list = SFGetFileListLocal("/", &file_count, &error_code);
    if (file_list) {
        printf("   SFGetFileListLocal result: %d files\n", file_count);
        free(file_list);
    } else {
        printf("   SFGetFileListLocal result: NULL (error: %d)\n", error_code);
    }
    
    int result = SFDeleteLocal("/nonexistent.txt");
    printf("   SFDeleteLocal result: %d\n", result);
    
    uint32_t attr = SFGetAttrExLocal("/nonexistent.txt");
    printf("   SFGetAttrExLocal result: %u\n", attr);
    
    int64_t fsize = SFGetSizeLocal("/nonexistent.txt");
    printf("   SFGetSizeLocal result: %ld\n", fsize);

    printf("\nAll tests completed.\n");
    return 0;
}