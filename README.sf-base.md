# SF Base Functions Implementation

This document describes the implementation of `sf-base.c` and `sf-base.h` which provide abstracted base functions for the SF Storage system.

## Overview

The `sf-base` module provides a centralized abstraction layer for common SF Storage operations, including:

- Drive and partition management
- Password handling
- Path manipulation with partition prefixes
- File operations with automatic partition prefixing
- Error handling utilities

## Key Features

### 1. Drive and Partition Management

- **`loadDefaultDrive()`**: Automatically detects and loads the first available drive
- **`loadDefaultPartition()`**: Finds the first available partition on the current drive
- **`getAvailablePartitions()`**: Gets list of available partitions for a drive
- **`isValidPartition()`**: Validates if a partition exists and is accessible
- **`getPartitionSize()`**: Gets the size of a specific partition

### 2. Password Management

- **`loadDefaultPassword()`**: Loads password from `~/.sfpass` file
- **`setPassword()`**: Sets password programmatically
- **`getCurrentPassword()`**: Retrieves current password

### 3. Path Manipulation

- **`buildPartitionPath()`**: Adds partition prefix to paths (e.g., `0:/mydir/file`)
- **`buildPartitionPathWithDrive()`**: Creates full path with drive and partition

### 4. File Operations with Partition Support

- **`SFGetFileListWithPartition()`**: Gets file list with automatic partition prefix
- **`SFDeleteWithPartition()`**: Deletes files with partition prefix
- **`SFRenameWithPartition()`**: Renames files with partition prefix
- **`SFGetAttrExWithPartition()`**: Gets file attributes with partition prefix

### 5. Connection Management

- **`connect()`**: Establishes connection using current drive, partition, and password
- **`disconnect()`**: Closes the current connection
- **`loadDefaults()`**: Loads all default settings

### 6. Error Handling

- **`printError()`**: Prints formatted error messages
- **`checkError()`**: Checks error codes and prints messages if needed

## Global Variables

```c
// File list parsing constants
char DIR_HEAD[20];
char FILE_HEAD[20];
char HEAD_SEPARATOR[20];
char ITEM_SEPARATOR[20];
int DIR_HEAD_LEN;
int FILE_HEAD_LEN;
int HEAD_SEPARATOR_LEN;
int ITEM_SEPARATOR_LEN;

// Configuration
char password[256];
char drive_name[256];
int partition_number;
int use_password;
int use_specific_drive;
int use_specific_partition;
```

## Usage Examples

### Basic Setup

```c
#include "sf-base.h"

// Load all defaults
if (!loadDefaults()) {
    fprintf(stderr, "Failed to load defaults\n");
    return 1;
}

// Connect to the drive
if (!connect()) {
    fprintf(stderr, "Failed to connect\n");
    return 1;
}
```

### Working with Partitions

```c
// Set specific drive and partition
setDrive("A");
setPartition(0);

// Get available partitions
int partitions[8];
int count = getAvailablePartitions("A", partitions, 8);

// Build partition-prefixed paths
char* path = buildPartitionPath("/mydir/file.txt");
// Result: "0:/mydir/file.txt"
```

### File Operations

```c
// All file operations automatically use partition prefix
int result = SFGetFileListWithPartition("/", file_list, 4096);
int result = SFDeleteWithPartition("/oldfile.txt");
int result = SFRenameWithPartition("/oldfile.txt", "/newfile.txt");
```

## GUI Integration

The `sf-gui.vala` has been updated to support partition selection:

### New Features

1. **Partition Dropdown**: Added partition selection dropdown in DeviceBar
2. **Automatic Partition Detection**: Uses `SFDiskGetLUNInfoList()` to get available partitions
3. **Partition-Aware Operations**: All SF function calls use partition-prefixed paths
4. **Drive Change Handling**: When drive changes, partitions are automatically updated

### DeviceBar Changes

- Added `partition_combo` ComboBoxText for partition selection
- Added `drive_changed` signal for drive change notifications
- Updated `connect_clicked` signal to include partition parameter
- Added `populate_partitions()` method to populate partition list

### GUI Flow

1. **Startup**: Loads available drives and partitions for first drive
2. **Drive Selection**: When user selects a drive, partitions are automatically populated
3. **Connection**: Connects using selected drive, partition, and password
4. **File Operations**: All file operations use partition-prefixed paths

## Testing

A test program `test_sf_base.c` is provided to verify the base functions:

```bash
make -f Makefile.test
./test_sf_base
```

## Dependencies

- `sf-api.h`: Core SF API functions
- `fsshellc_lib.h`: LUN info structures and functions
- Standard C libraries: `stdio.h`, `string.h`, `stdlib.h`

## Error Handling

All functions include proper error handling:

- Return `false` or error codes on failure
- Print descriptive error messages using `getErrorName()`
- Validate parameters before operations
- Check for null pointers and buffer overflows

## Future Enhancements

1. **Configuration File**: Support for more configuration options
2. **Multiple Drive Support**: Enhanced multi-drive management
3. **Partition Information**: Display partition details (size, type, etc.)
4. **Caching**: Cache partition information for better performance
5. **Thread Safety**: Make functions thread-safe for multi-threaded applications 