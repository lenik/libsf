# SFX API Status Documentation

This document provides a complete mapping of all `sfx_*` wrapper functions to their corresponding `SF*` API functions, along with implementation details and status.

## Overview

The `sfx_*` functions are wrapper functions that provide:
- **Path normalization**: Automatic conversion of local paths to full paths with partition prefix
- **I/O slowdown support**: Optional delay simulation for read/write operations
- **Error handling**: Consistent error checking and logging
- **Helper utilities**: Additional functionality beyond the base SF API

## Function Categories

### 1. Configuration Functions

| sfx_ Function | SF* Function | Status | Notes |
|--------------|--------------|--------|-------|
| `drive_config_drive(const char*)` | N/A | ✅ | Sets global `drive_name` variable |
| `drive_config_partition(int)` | N/A | ✅ | Sets global `partition_number` variable |
| `drive_config_password(const char*)` | N/A | ✅ | Sets global `password` variable |
| `sfx_getCurrentDrive()` | N/A | ✅ | Returns global `drive_name` |
| `sfx_getCurrentPartition()` | N/A | ✅ | Returns global `partition_number` |
| `sfx_getCurrentPassword()` | N/A | ✅ | Returns global `password` |
| `drive_config_loadDefaultPassword()` | N/A | ✅ | Loads from `$HOME/.sfpass` |
| `drive_config_loadDefaultDrive()` | `SFDiskGetCount()`, `SFDiskGetDrives()` | ✅ | Auto-detects first available drive |
| `drive_config_loadDefaultPartition()` | `SFDiskGetLUNInfoList()` | ✅ | Auto-detects first available partition |
| `drive_config_loadDefaults()` | Multiple | ✅ | Calls all load functions |

### 2. Drive and Partition Management

| sfx_ Function | SF* Function | Status | Notes |
|--------------|--------------|--------|-------|
| `sfx_getAvailablePartitions(const char*, int*, int)` | `SFDiskGetLUNInfoList()` | ✅ | Returns array of partition indices |
| `sfx_getPartitionCount(const char*)` | `SFDiskGetLUNInfoList()` | ✅ | Counts non-zero partitions |
| `sfx_isValidPartition(const char*, int)` | `SFDiskGetLUNInfoList()` | ✅ | Checks if partition exists |
| `sfx_getPartitionSize(const char*, int, int)` | `SFDiskGetLUNInfoList()` | ✅ | Gets size by type and index |

### 3. File Operations - Basic

| sfx_ Function | SF* Function | Status | Notes |
|--------------|--------------|--------|-------|
| `sfx_create(const char*)` | `SFCreate()` | ✅ | Path normalized via `toRealPath()` |
| `sfx_open(const char*)` | `SFOpen()` | ✅ | Path normalized via `toRealPath()` |
| `sfx_openReadOnly(const char*)` | `SFOpenReadOnly()` | ✅ | Path normalized via `toRealPath()` |
| `sfx_openW(const uint16_t*)` | `SFOpenW()` | ✅ | Path normalized via `toRealPathW()` |
| `sfx_close(int)` | `SFClose()` | ✅ | Direct wrapper |
| `sfx_delete(const char*)` | `SFDelete()` | ✅ | Path normalized via `toRealPath()` |
| `sfx_rename(const char*, const char*)` | `SFRename()` | ✅ | Both paths normalized |
| `sfx_getAttrEx(const char*)` | `SFGetAttrEx()` | ✅ | Path normalized via `toRealPath()` |
| `sfx_getSize(const char*)` | `SFGetSize()` | ✅ | Opens file, gets size, closes |
| `sfx_newDir(const char*)` | `SFNewDir()` | ✅ | Path normalized via `toRealPath()` |
| `sfx_removeDir(const char*)` | `SFRemoveDir()` | ✅ | Path normalized via `toRealPath()` |
| `sfx_format(const char*)` | `SFFormat()` | ✅ | Path normalized via `toRealPath()` |

### 4. File Operations - I/O with Slowdown Support

| sfx_ Function | SF* Function | Status | Notes |
|--------------|--------------|--------|-------|
| `sfx_read(int, uint8_t*, uint32_t)` | `SFRead()` | ✅ | **With io_slowdown support** |
| `sfx_write(int, uint8_t*, uint32_t)` | `SFWrite()` | ✅ | **With io_slowdown support** |
| `sfx_seek(int, ssize_t, int)` | `SFSeek()` | ✅ | Direct wrapper (no slowdown) |
| `sfx_seek32(int, int32_t, int)` | `SFSeek32()` | ✅ | Direct wrapper for 32-bit seek |
| `sfx_seek64(int, int64_t, int)` | `SFSeek64()` | ✅ | Direct wrapper for 64-bit seek |
| `sfx_getAttr(int)` | `SFGetAttr()` | ✅ | Direct wrapper (gets attr from fd) |
| `sfx_setSize(int, int64_t)` | `SFSetSize()` | ✅ | Direct wrapper (sets file size) |
| `sfx_getTime(int, int64_t*, int64_t*, int64_t*)` | `SFGetTime()` | ✅ | Direct wrapper (gets file times) |
| `sfx_setTime(int, int64_t*, int64_t*, int64_t*)` | `SFSetTime()` | ✅ | Direct wrapper (sets file times) |
| `sfx_readHeader(const char*, int)` | `SFOpenReadOnly()`, `SFRead()`, `SFClose()` | ✅ | Opens, reads header, closes |

### 5. Directory Listing

| sfx_ Function | SF* Function | Status | Notes |
|--------------|--------------|--------|-------|
| `sfx_readDir(const char*, int*)` | `SFGetFileList()`, `SFSetFileListSeparators()` | ✅ | Returns `string_list*` (new API) |
| `sfx_readDir_legacy(const char*, int*, int*)` | `sfx_readDir()` | ✅ | Legacy wrapper for Vala compatibility |
| `sfx_getFileList(const char*, char*, uint32_t)` | `SFGetFileList()`, `SFSetFileListSeparators()` | ✅ | Direct wrapper with path normalization |
| `sfx_getFileListW(const uint16_t*, uint16_t*, uint32_t)` | `SFGetFileListW()`, `SFSetFileListSeparators()` | ✅ | Wide char version with path normalization |
| `sfx_findDirFile(const char*, const char*, char*)` | `SFFindDirFile()` | ✅ | Path normalized via `toRealPath()` |
| `sfx_openAsDir(const char*)` | `SFOpenAsDir()` | ✅ | Path normalized via `toRealPath()` |
| `sfx_getCapacity(const char*, int64_t*, int64_t*)` | `SFGetCapacity()` | ✅ | Path normalized via `toRealPath()` |

### 6. Temporary File Management

| sfx_ Function | SF* Function | Status | Notes |
|--------------|--------------|--------|-------|
| `sfx_createTempFile(const char*, const char*)` | `sfx_getAttrEx()`, `sfx_create()` | ✅ | Creates temp file with random name |
| `sfx_createTempDir(const char*, const char*)` | `sfx_getAttrEx()`, `sfx_newDir()` | ✅ | Creates temp dir with random name |
| `sfx_cleanupTempFiles()` | `sfx_delete()`, `sfx_removeDir()` | ✅ | Cleans up all registered temp files/dirs |

### 7. System Variables

| sfx_ Function | SF* Function | Status | Notes |
|--------------|--------------|--------|-------|
| `sfx_get_io_slowdown(void)` | N/A | ✅ | Returns `io_slowdown` global variable |
| `sfx_set_io_slowdown(int)` | N/A | ✅ | Sets `io_slowdown` global variable |

### 8. Helper Functions

| sfx_ Function | SF* Function | Status | Notes |
|--------------|--------------|--------|-------|
| `sfx_is_valid_fd(int)` | N/A | ✅ | Checks if fd is valid (returns < -1000 or positive) |

## Implementation Details

### Path Normalization

Most `sfx_*` functions that take file paths use `toRealPath()` to convert local paths to full paths with partition prefix. The format is:
```
<partition_prefix>/<local_path>
```

Where `partition_prefix` is constructed from the current drive and partition settings.

### I/O Slowdown

The `sfx_read()` and `sfx_write()` functions support an optional I/O slowdown feature:
- Controlled by global `io_slowdown` variable (milliseconds)
- When `io_slowdown > 0`, adds `usleep(io_slowdown * 1000)` after each successful read/write
- Useful for debugging and simulating hardware delays

### Error Handling

- Most functions use `sfx_is_valid_fd()` to check file descriptor validity
- Error codes are checked using `SFGetLastError()`
- Logging is performed via `loginfo_fmt()`, `logwarn_fmt()`, `logerror_fmt()`

### Return Value Semantics

For file descriptors:
- **Success**: Return value < -1000 or positive
- **Failure**: Return value is 0 or -1

This is checked by `sfx_is_valid_fd()`.

## Missing Wrappers

The following `SF*` functions do not have `sfx_*` wrappers:

| SF* Function | Status | Notes |
|-------------|--------|-------|
| `SFReadv(int, struct iovec*, int)` | ❌ | Not implemented in library (linker error) |
| `SFGetFileListEx(const char*, char**, int32_t*)` | ❌ | No wrapper |
| `SFGetFileListExW(const uint16_t*, uint16_t**, int32_t*)` | ❌ | No wrapper |
| `SFDiskSetDriverMode(int)` | ❌ | No wrapper (used directly) |
| `SFDiskGetCount()` | ❌ | No wrapper (used directly) |
| `SFDiskGetDrives(char*, int)` | ❌ | No wrapper (used directly) |
| `SFDiskOpen(const char*, const char*)` | ❌ | No wrapper (used directly) |
| `SFDiskClose()` | ❌ | No wrapper (used directly) |
| `SFDiskSetPassword(const char*)` | ❌ | No wrapper (used directly) |
| `SFDiskUpdateCDROM(...)` | ❌ | No wrapper (used directly) |
| `SFCommonAreaReadBuffer(...)` | ❌ | No wrapper |
| `SFCommonAreaWriteBuffer(...)` | ❌ | No wrapper |

## Summary Statistics

- **Total sfx_* functions**: 50
- **Functions with path normalization**: 21
- **Functions with I/O slowdown support**: 2 (`sfx_read`, `sfx_write`)
- **Functions that are direct wrappers**: 15
- **Functions that are composite (multiple SF* calls)**: 8
- **Functions that are pure helpers (no SF* calls)**: 7

## Notes

1. **Path Normalization**: All file/directory operations automatically prepend the partition prefix based on current drive and partition settings.

2. **Legacy Support**: `sfx_readDir_legacy()` exists for backward compatibility with Vala code that expects the old "::" separated string format.

3. **Temporary Files**: Temp files/dirs are automatically registered and cleaned up via `atexit()` handler.

4. **Error Codes**: Error code 600 means "empty directory", not a real error.

5. **File Descriptors**: The SF API uses a non-standard return value convention where negative values < -1000 or positive values indicate success.

## Version History

- **2024**: Initial implementation
- **2024**: Added `sfx_seek()` wrapper
- **2024**: Added I/O slowdown support to `sfx_read()` and `sfx_write()`
- **2024**: Added `sfx_readDir()` returning `string_list*` (new API)
- **2024**: Added temporary file management functions

