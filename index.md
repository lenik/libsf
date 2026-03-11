# SF Storage Device SDK - Index for AI Assistants

This document provides a comprehensive overview of the SF Storage Device SDK project structure, architecture, and key components for AI assistants working with this codebase.

## Project Overview

The SF Storage Device SDK is a comprehensive toolkit for interacting with SF (seczure) storage devices on Linux. It provides command-line tools, GUI applications, a FUSE filesystem driver, and core libraries for device management.

**Author**: Lenik <sfsdk@bodz.net>  
**License**: GPL (GNU General Public License)  
**Year**: 2025

## Project Structure

```
mysdk/
├── src/                    # Core source code
│   ├── cmd/               # sf-cmd command implementations
│   │   ├── cmd_*.c        # Individual command modules
│   │   └── completion.c   # Readline/completion support
│   ├── util/              # Utility modules
│   │   ├── args.c         # Command-line argument parsing
│   │   ├── string_list.c  # Dynamic string array
│   │   ├── wstring_list.c # Wide string array
│   │   ├── wstring.c      # Wide string utilities
│   │   └── prefix_map.c   # Prefix-based hash map
│   ├── sf-base.c          # Core API wrappers
│   ├── sf-api.c           # SF API bindings
│   ├── sf-cmd.c           # Interactive shell
│   └── *.c                # Individual tool sources
├── app/                    # Applications
│   ├── gui/               # GTK3 file manager (Vala)
│   ├── burner/           # ISO burner (Vala)
│   └── fuse/             # FUSE filesystem driver
├── include/               # Header files
│   ├── sf-base.h         # Core API
│   ├── sf-cmd.h          # Command shell API
│   ├── string_list.h     # String list API
│   ├── wstring_list.h    # Wide string list API
│   ├── wstring.h         # Wide string utilities
│   ├── args.h            # Argument parsing API
│   └── prefix_map.h      # Prefix map API
├── lib/                   # SF SDK libraries (platform-specific)
│   └── linux/
│       ├── x86_64/
│       ├── arm64/
│       └── ...
├── test/                  # Test programs
├── debian/               # Debian packaging
└── bin/                  # Built binaries
```

## Key Components

### 1. Core Libraries (`src/`)

#### `sf-base.c` / `include/sf-base.h`
- **Purpose**: Wrapper functions for SF API with path normalization
- **Key Features**:
  - Automatic partition prefixing for paths
  - I/O slowdown simulation (`io_slowdown` system variable)
  - Error handling and validation
  - Wide string support (`sfx_readDirW`, `sfx_readDirW_legacy`)
- **Important Functions**:
  - `sfx_readDir()` - Read directory (returns `string_list*`)
  - `sfx_readDirW()` - Read directory (wide strings, returns `wstring_list*`)
  - `sfx_open()`, `sfx_create()`, `sfx_read()`, `sfx_write()`
  - `sfx_getSize()`, `sfx_getAttrEx()`, `sfx_delete()`, `sfx_rename()`

#### `sf-api.c` / `include/sf-api.h`
- **Purpose**: Direct bindings to SF SDK library functions
- **Functions**: `SFOpen`, `SFRead`, `SFWrite`, `SFClose`, `SFGetFileList`, etc.

#### `logging.c` / `include/logging.h`
- **Purpose**: Logging system with ANSI colors and prefixes
- **Log Levels**: ERROR, WARN, MESG, INFO, LOG, DEBUG
- **Format**: `[sdk] <colored message>`
- **Functions**: `logerror_fmt()`, `logwarn_fmt()`, `loginfo_fmt()`, etc.

### 2. Utility Modules (`src/util/`)

#### `args.c` / `include/args.h`
- **Purpose**: Command-line argument parsing with quote support
- **Functions**:
  - `args_parse()` - Parse into argc/argv
  - `args_parse_to_list()` - Parse into string_list
  - `args_free_parsed()` - Free parsed arguments

#### `string_list.c` / `include/string_list.h`
- **Purpose**: Dynamic array of strings
- **Structure**: `string_list { count, capacity, items[] }`
- **Functions**: `string_list_create()`, `string_list_add()`, `string_list_join()`, etc.

#### `wstring_list.c` / `include/wstring_list.h`
- **Purpose**: Dynamic array of wide strings (`uint16_t*`)
- **Structure**: `wstring_list { count, capacity, items[] }`
- **Functions**: Similar to `string_list` but for wide strings

#### `wstring.c` / `include/wstring.h`
- **Purpose**: Wide string utility functions
- **Functions**: `wstring_len()`, `wstring_cmp()`, `wstring_strstr()`, `wstring_dup()`, `wstring_from_ascii()`

#### `prefix_map.c` / `include/prefix_map.h`
- **Purpose**: Hash map with prefix matching
- **Features**: Value destroy callbacks, prefix search
- **Used by**: Command registry in `sf-cmd`

### 3. Command Shell (`src/sf-cmd.c`)

- **Purpose**: Interactive shell for SF device management
- **Features**:
  - 30+ built-in commands
  - Readline support (optional)
  - Tab completion
  - Output redirection (`>`, `>>`)
  - Signal handling (Ctrl-C)
  - System variables (`get`/`set`)
- **Command Structure**: `CommandDescriptor` with `execute(int argc, char** argv)`
- **Command Registry**: Uses `prefix_map` for name/alias lookup

### 4. Command Modules (`src/cmd/`)

Each command is a separate module with:
- `cmd_<name>_desc` - Command descriptor
- `cmd_<name>(int argc, char** argv)` - Execute function
- Uses `getopt_long` for option parsing
- Supports multiple file arguments
- Integrated with logging system

**Available Commands**:
- File operations: `ls`, `cat`, `cp`, `mv`, `rm`, `touch`, `head`, `tail`
- Directory operations: `cd`, `mkdir`, `rmdir`, `tree`, `pwd`
- File inspection: `file`, `hd`, `strings`, `wc`, `sort`
- System: `df`, `format`, `alias`, `help`, `status`
- Performance: `perf` (I/O benchmarking)

### 5. Applications (`app/`)

#### `app/gui/` (Vala/GTK3)
- **Purpose**: Graphical file manager
- **Files**: `sf-gui.vala`, widget files
- **Features**: File browsing, editing, device management

#### `app/burner/` (Vala/GTK3)
- **Purpose**: ISO creation and burning
- **Files**: `sf-burner.vala`
- **Features**: ISO generation, CDROM burning, GUI/console modes

#### `app/fuse/` (C)
- **Purpose**: FUSE filesystem driver (supports both FUSE 2.x and 3.x)
- **Files**: 
  - FUSE 2.x: `sf-fuse.c`, `sf-fuse-impl.c`
  - FUSE 3.x: `sf-fuse3.c`, `sf-fuse3-impl.c`
- **Features**: Mount SF devices as regular filesystems

## Build System

### Makefiles
- `Makefile.inc` - Common settings (CFLAGS, LDFLAGS, paths)
- `src/Makefile` - Command-line tools
- `app/*/Makefile` - Application-specific

### Compilation Flags
- `-Wa,--noexecstack` - Assembler: no executable stack
- `-Wl,-z,noexecstack` - Linker: enforce non-executable stack
- `-Wno-format-truncation` - Suppress format truncation warnings

## API Conventions

### Return Values
- **File descriptors**: Values < -1000 or positive = success, 0 or -1 = failure
- **Use**: `sfx_is_valid_fd(int fd)` to check validity

### Path Handling
- All paths are normalized with partition prefix via `toRealPath()`
- Wide string paths use `toRealPathW()` for `uint16_t*` paths

### Error Handling
- Use logging functions instead of `printf`/`fprintf`
- "Will do" messages: `loglog_fmt()`
- "Result" messages: `loginfo_fmt()`
- Errors: `logerror_fmt()`

## Important Patterns

### Command Implementation
```c
int cmd_example(int argc, char** argv) {
    // argv[0] is command name
    // Parse options with getopt_long
    // Handle multiple file arguments
    // Use sfx_* functions for operations
    // Check sigint_received for cancellation
    return 0; // success, -1 for error
}
```

### File Operations
```c
// Open file
int fd = sfx_openReadOnly(path);
if (!sfx_is_valid_fd(fd)) {
    logerror_fmt("Failed to open: %s", path);
    return -1;
}

// Read/write with I/O slowdown
uint32_t bytes = sfx_read(fd, buffer, size);
sfx_write(fd, buffer, size);

// Close
sfx_close(fd);
```

### Directory Listing
```c
int errorCode = 0;
string_list* list = sfx_readDir(path, &errorCode);
if (!list) {
    // Handle error
    return -1;
}

for (size_t i = 0; i < list->count; i++) {
    // Process list->items[i]
}

string_list_free(list);
```

## Testing

- `test/test_sf_base.c` - Core API tests
- `test/test_args.c` - Argument parsing tests
- `test/test_filelist.c` - File list API tests
- `test/*.sh` - Integration tests

## Documentation Files

- `README.md` - Main project documentation
- `sfx-status.md` - Complete sfx_* API reference
- `src/README.sf-base.md` - Core API documentation
- `src/*.md` - Individual tool documentation

## Common Tasks

### Adding a New Command
1. Create `src/cmd/cmd_<name>.c`
2. Implement `cmd_<name>(int argc, char** argv)`
3. Define `cmd_<name>_desc` with metadata
4. Register in `sf-cmd.c`: `register_command(&cmd_<name>_desc)`
5. Add to `src/Makefile` CMD_SRCS

### Adding a New Utility Module
1. Create `src/util/<name>.c` and `include/<name>.h`
2. Add to `COMMON_SRCS` in `Makefile.inc`
3. Include header where needed

### Modifying Core API
1. Update `src/sf-base.c` for implementation
2. Update `include/sf-base.h` for declarations
3. Update `sfx-status.md` for documentation
4. Update tests if needed

## Notes for AI Assistants

- **Path normalization**: Always use `sfx_*` functions, not direct `SF*` calls
- **Error checking**: Use `sfx_is_valid_fd()` for file descriptors
- **Memory management**: `string_list` and `wstring_list` must be freed
- **Logging**: Prefer logging functions over `printf`/`fprintf`
- **Signal handling**: Long-running operations should check `check_sigint()`
- **Command arguments**: Commands receive `argc/argv` with `argv[0]` as command name
- **Wide strings**: Use `wstring_*` functions, not standard string functions

## License

Copyright (C) 2025 Lenik <sfsdk@bodz.net>

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

