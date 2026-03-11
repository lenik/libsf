# SF Storage Device SDK

A comprehensive SDK for interacting with SF (seczure) storage devices, providing command-line tools, GUI applications, and a FUSE filesystem driver.

## Overview

This SDK provides a complete set of tools and libraries for managing SF storage devices on Linux. It includes:

- **Command-line tools**: Interactive shell (`sf-cmd`) and various utilities
- **GUI applications**: GTK-based graphical interface (`sf-gui`) and ISO burner (`sf-burner`)
- **FUSE filesystem**: Mount SF devices as regular Linux filesystems
- **Core libraries**: C API wrappers with path normalization, error handling, and I/O utilities

## Features

### Command-Line Tools

- **sf-cmd**: Interactive shell with 30+ built-in commands (ls, cat, cp, mv, rm, etc.)
- **sf-ls**: List directory contents
- **sf-tree**: Display directory tree structure
- **sf-du**: Disk usage analyzer
- **sf-push/pull**: File transfer utilities
- **sf-rsync**: Synchronize directories
- **sf-format**: Format drives
- **sf-burn**: Burn ISO images to CDROM partitions

### GUI Applications

- **sf-gui**: Full-featured GTK3 file manager
- **sf-burner**: ISO creation and burning utility with GUI

### Filesystem Driver

- **sf-fuse**: FUSE 2.x based filesystem driver for mounting SF devices
- **sf-fuse3**: FUSE 3.x based filesystem driver for mounting SF devices

## Building

### Prerequisites

- GCC compiler
- Make
- Vala compiler (for GUI apps)
- GTK+ 3.0 development libraries (for GUI apps)
- FUSE 3.x development libraries (for filesystem driver)
- libmagic (for file type detection)

### Build All

```bash
make
```

### Build Specific Components

```bash
# Command-line tools
make -C src

# GUI applications
make -C app/gui
make -C app/burner

# FUSE filesystem
make -C app/fuse
```

## Installation

### Manual Installation

```bash
# Build binaries
make

# Install to system (optional)
sudo cp bin/* /usr/local/bin/
```

### Debian Package

The Debian packaging builds three binary packages:

- **`libsf1`**: runtime shared library
- **`libsf-dev`**: headers + `pkg-config` metadata for development
- **`sf-utils`**: command-line tools and applications (including GUI/FUSE helpers, if built)

```bash
dpkg-buildpackage -b
```

## Quick Start

### Using sf-cmd (Interactive Shell)

```bash
# Start interactive session
sf-cmd

# With specific drive and partition
sf-cmd -b A -p 1 -P password

# Non-interactive mode
echo "ls" | sf-cmd
```

### Using Command-Line Tools

```bash
# List directory
sf-ls /path/to/dir

# Display directory tree
sf-tree /path/to/dir

# Copy files
sf-push local_file.txt /remote/path/

# Format drive
sf-format -b A -p 0
```

### Using GUI Applications

```bash
# File manager
sf-gui

# ISO burner
sf-burner
```

### Mounting as Filesystem

```bash
# Mount drive 0
mkdir /mnt/sf
./app/fuse/sf-fuse3 -d 0 /mnt/sf

# Unmount
fusermount3 -u /mnt/sf
```

## Project Structure

```
mysdk/
├── src/              # Command-line tools and core libraries
│   ├── cmd/         # sf-cmd command implementations
│   ├── util/        # Utility modules (args, string_list, etc.)
│   └── *.c          # Individual tool sources
├── app/             # Applications
│   ├── gui/         # GTK GUI application
│   ├── burner/     # ISO burner (Vala)
│   └── fuse/       # FUSE filesystem driver
├── include/         # Header files
├── lib/            # SF SDK libraries (platform-specific)
├── test/           # Test programs
└── debian/         # Debian packaging files
```

## Documentation

- [SF Base Functions](src/README.sf-base.md) - Core API documentation
- [SFX API Status](sfx-status.md) - Complete sfx_* wrapper function reference
- [Command Documentation](src/) - Individual tool documentation (*.md files)
- [Index for AI Assistants](index.md) - Project overview for AI tools

## API Overview

The SDK provides wrapper functions (`sfx_*`) that extend the base SF API with:

- **Path normalization**: Automatic partition prefixing
- **Error handling**: Consistent error checking
- **I/O utilities**: String lists, wide strings, argument parsing
- **Logging**: Configurable log levels with ANSI colors

See `include/sf-base.h` for the complete API reference.

## Utilities

### String Lists

Dynamic arrays for string management:
- `string_list_create()`, `string_list_free()`
- `string_list_add()`, `string_list_join()`
- See `include/string_list.h`

### Wide Strings

Unicode/wide character support:
- `wstring_list` for wide string arrays
- `wstring_*` utility functions
- See `include/wstring.h` and `include/wstring_list.h`

### Argument Parsing

Command-line argument parser with quote support:
- `args_parse()` - Parse command line into argc/argv
- `args_parse_to_list()` - Parse into string_list
- See `include/args.h`

## Testing

```bash
# Run all tests
cd test && ./run_all_tests.sh

# Individual tests
make -C test test_sf_base
make -C test test_args
```

## License

Copyright (C) 2025 Lenik <sfsdk@bodz.net>

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program.  If not, see <https://www.gnu.org/licenses/>.

## Author

Lenik <sfsdk@bodz.net> - 2025

## Contributing

Contributions are welcome! Please ensure your code follows the existing
style and includes appropriate documentation.

## Support

For issues and questions, please contact: sfsdk@bodz.net

