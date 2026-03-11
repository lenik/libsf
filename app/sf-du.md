# sf-du - Display disk usage of files and directories on SF storage device

## SYNOPSIS

```
sf-du [options] [path...]
```

## DESCRIPTION

The `sf-du` command displays the disk space used by files and directories on an SF storage device. It functions similarly to the standard Unix `du` command but is specifically designed for SF storage devices.

By default, `sf-du` displays the disk space used by each directory. If no path is specified, it displays the usage for the root directory (`/`).

## OPTIONS

**-a, --all**
: Write counts for all files, not just directories.

**-b, --bytes**
: Print sizes in bytes.

**-c, --total**
: Produce a grand total.

**--max-depth=N**
: Print the total for a directory only if it is N or fewer levels below the command line argument. If N is 0, only the total for each argument is printed (equivalent to `-s`).

**-h, --human-readable**
: Print sizes in human readable format (e.g., 1K 234M 2G).

**-k**
: Print sizes in 1024-byte blocks (default).

**-m**
: Print sizes in 1MB blocks.

**-s, --summarize**
: Display only a total for each argument.

**--drive <drive>**
: Specify drive (default: first available).

**-p, --partition <n>**
: Specify partition number (default: 0).

**-P, --password <pwd>**
: Specify password.

**-v, --verbose**
: Increase verbosity.

**-q, --quiet**
: Decrease verbosity.

**--help**
: Show help message and exit.

## USAGE EXAMPLES

Display disk usage for the root directory:
```
sf-du
```

Display disk usage for a specific directory:
```
sf-du /documents
```

Display disk usage in human-readable format:
```
sf-du -h /documents
```

Display only a summary (total) for each directory:
```
sf-du -s /documents /images
```

Display disk usage with a grand total:
```
sf-du -c /documents /images
```

Display disk usage for all files (not just directories):
```
sf-du -a /documents
```

Display disk usage limited to 2 levels deep:
```
sf-du --max-depth=2 /documents
```

Display disk usage in bytes:
```
sf-du -b /documents
```

Display disk usage in MB:
```
sf-du -m /documents
```

## ENVIRONMENT

**$HOME/.sfpass**
: If this file exists and no password is specified with the `-P` option, the command will attempt to read the password from the first line of this file.

## NOTES

- The command requires an SF storage device to be connected to the system.
- It supports multiple partitions on the device, which can be accessed using the `-p` option.
- By default, hidden files (starting with `.`) are not included unless the `-a` option is used.
- The default block size is 1024 bytes (1KB). Use `-b` for bytes, `-k` for KB (default), or `-m` for MB.
- When using `-s` (summarize), only the total for each argument is displayed, not individual subdirectories.

