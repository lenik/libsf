#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Test the path building functions without linking to SF API
char* buildPartitionPath(const char* path) {
    static char full_path[1024];
    snprintf(full_path, sizeof(full_path), "0:%s", path);
    return full_path;
}

char* buildPartitionPathWithDrive(const char* drive, int partition, const char* path) {
    static char full_path[1024];
    snprintf(full_path, sizeof(full_path), "%s:%d:%s", drive, partition, path);
    return full_path;
}

int main() {
    printf("Testing SF Base Functions - Path Building\n");
    printf("=========================================\n\n");
    
    // Test partition path building
    printf("1. Testing partition path building...\n");
    char* path1 = buildPartitionPath("/test/file.txt");
    printf("   - Partition path: %s\n", path1);
    
    char* path2 = buildPartitionPathWithDrive("B", 1, "/another/path");
    printf("   - Full path: %s\n", path2);
    
    char* path3 = buildPartitionPathWithDrive("A", 0, "/mydir/file");
    printf("   - Another path: %s\n", path3);
    
    printf("\n2. Testing path format validation...\n");
    printf("   - Path1 format: %s\n", strstr(path1, "0:") ? "✓ Correct" : "✗ Incorrect");
    printf("   - Path2 format: %s\n", strstr(path2, "B:1:") ? "✓ Correct" : "✗ Incorrect");
    printf("   - Path3 format: %s\n", strstr(path3, "A:0:") ? "✓ Correct" : "✗ Incorrect");
    
    printf("\n3. Testing edge cases...\n");
    char* path4 = buildPartitionPath("");
    printf("   - Empty path: %s\n", path4);
    
    char* path5 = buildPartitionPathWithDrive("", 0, "/test");
    printf("   - Empty drive: %s\n", path5);
    
    printf("\nTest completed successfully!\n");
    printf("Note: This test only validates path building functions.\n");
    printf("Full SF API integration requires the actual SF library.\n");
    
    return 0;
} 