# SF Base Functions

A collection of base functions for SF applications to provide consistent behavior across all SF tools.

## Features

1. **Drive Selection**: Automatic or manual drive selection
2. **Partition Management**: Support for multiple partitions per drive
3. **Password Handling**: Default password from file or manual input
4. **Connection Management**: Open/close drive connections
5. **Path Manipulation**: Automatic partition prefixing for paths
6. **File Operations**: Partition-aware file operations
7. **Error Handling**: Consistent error reporting
8. **List Separators**: Configurable list formatting

## Connection Management

```c
bool sfx_start(config);      // Open connection to drive
bool sfx_stop(config);    // Close connection to drive

## Path Manipulation

```c
// Convert path to real path with partition prefix
char* toRealPath(char *buf, int buf_size, const char* path);

// Convert path to qualified path with drive and partition
char* toQPath(char *buf, int buf_size, const char* drive, int partition, const char* path);

## Drive and Partition Management

```c
// Get available partitions for a drive
int sfx_getAvailablePartitions(config, const char* drive, int* partitions, int max_partitions);

// Check if a partition is valid (non-zero size)
bool sfx_isValidPartition(config, const char* drive, int partition);

// Get partition size
uint64_t sfx_getPartitionSize(config, const char* drive, int type, int partition);

// Count available partitions
int sfx_getPartitionCount(config, const char* drive);

## File Operations

```c
// All file operations automatically use partition-prefixed paths
int result = sfx_getFileList(config, "/", file_list, 4096);
int result = sfx_delete(config, "/oldfile.txt");
int result = sfx_rename(config, "/oldfile.txt", "/newfile.txt");
int result = sfx_getSize(config, "/file.txt", &size);
uint32_t attr = sfx_getAttrEx(config, "/file.txt");

## List Formatting

```c
// Set custom list separators
void setFileListSeparators(const char *szDirHead, const char *szFileHead, 
                          const char *szHeadNameSeparator, const char *szItemSeparator);

### 6. Error Handling

- **`printError()`**: Prints formatted error messages
- **`checkError()`**: Checks error codes and prints messages if needed

## Constants

The module provides constants for file list parsing:

```c
extern char DIR_HEAD[20];
extern char FILE_HEAD[20];
extern char HEAD_SEPARATOR[20];
extern char ITEM_SEPARATOR[20];
extern int DIR_HEAD_LEN;
extern int FILE_HEAD_LEN;
extern int HEAD_SEPARATOR_LEN;
extern int ITEM_SEPARATOR_LEN;

extern char DIR_PREFIX[20];
extern char FILE_PREFIX[20];
extern int DIR_PREFIX_LEN;
extern int FILE_PREFIX_LEN;
```

## Global Variables

```c
extern char password[256];
extern int use_password;

extern char drive_name[256];
extern int use_specific_drive;

extern int partition_number;
extern int use_specific_partition;
```

## Configuration Functions

```c
// Set drive, partition, and password
void drive_config_drive(const char* drive);
void drive_config_partition(int partition);
void drive_config_password(const char* pwd);

// Get current configuration
const char* sfx_getCurrentDrive(config);
int sfx_getCurrentPartition(config);
const char* sfx_getCurrentPassword(config);

// Load default values
bool drive_config_loadDefaultPassword();     // From ~/.sfpass
bool drive_config_loadDefaultDrive();        // First available drive
bool drive_config_loadDefaultPartition();    // First non-zero size partition
bool drive_config_loadDefaults();            // Load all defaults
```

### File Operations

```c
// All file operations automatically use partition prefix
int result = sfx_getFileList(config, "/", file_list, 4096);
int result = sfx_delete(config, "/oldfile.txt");
int result = sfx_rename(config, "/oldfile.txt", "/newfile.txt");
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