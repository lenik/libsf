# SF Usermode Filesystem Driver

This is a FUSE-based usermode filesystem driver for the SF storage devices. It allows you to mount SF storage devices as regular filesystems in Linux.

## Prerequisites

- FUSE 3.x installed
- libfuse3-dev package (for development headers)
- The SF SDK libraries

## Building

To build the filesystem driver, run:

```
make sf-fs
```

## Usage

```
./sf-fs [options] <mountpoint>
```

Options:
- `-d <drive>` - Specify which drive to mount (default: 0)
- `-p <password>` - Specify password for the drive
- `-h, --help` - Show help message

If no password is specified with `-p`, the driver will try to read the password from `$HOME/.sfpass`.

## Examples

1. Mount drive 0 with a specific password:
```
mkdir /mnt/sf
./sf-fs -d 0 -p mypassword /mnt/sf
```

2. Mount drive 1 with password from `$HOME/.sfpass`:
```
mkdir /mnt/sf1
./sf-fs -d 1 /mnt/sf1
```

3. Unmount the filesystem:
```
fusermount3 -u /mnt/sf
```

## Features

- Mount SF storage devices as regular Linux filesystems
- Navigate directories with standard tools (ls, cd, etc.)
- Read and write files
- Create and remove directories
- Rename files and directories
- Remove files and directories

## Limitations

- File sizes are not properly reported (shows as 0 bytes)
- File contents are not actually read/written to SF storage in this implementation
- Timestamps are not properly handled
- Performance is not optimized

## Implementation Details

The driver uses the FUSE (Filesystem in Userspace) library to interface with the Linux kernel's VFS layer. It translates standard filesystem operations into calls to the SF storage API.

The code is organized as follows:
- `sf-fs.h` - Header file with declarations
- `sf-fs.c` - Implementation of FUSE operations
- `sf-fs-main.c` - Main entry point and argument parsing

## Extending the Driver

To extend the driver with full functionality:
1. Implement proper file reading/writing using SF API functions
2. Add proper file size reporting
3. Handle file timestamps correctly
4. Add error handling for various edge cases
5. Optimize performance with caching if needed