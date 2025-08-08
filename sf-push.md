# sf-push - Copy files from local filesystem to SF storage device

## SYNOPSIS

```
sf-push [-R] [-P password] [-p partition] [-b drive] <files>... <destination>
```

## DESCRIPTION

The `sf-push` command copies files and directories from the local filesystem to an SF storage device. It functions similarly to the standard Unix `cp` command but is specifically designed for SF storage devices.

The command requires at least one source file or directory from the local filesystem and a destination directory on the SF storage device. Multiple source files can be specified, but only one destination directory is allowed.

## OPTIONS

-R
: Recursively copy directories and their contents, preserving the directory structure.

-P password
: Specify the password to access the device. If not provided, the command will attempt to read the password from `$HOME/.sfpass`.

-p partition
: Specify the partition number to access. Default is 0.

-b drive
: Specify the drive to use. By default, the first available drive is used.

-v
: Enable verbose output for debugging purposes.

-q
: Enable quiet output, reducing the amount of information displayed.

-h
: Display help message and exit.

## USAGE EXAMPLES

Copy a single file from the local filesystem to the SF storage device:
```
sf-push file.txt /documents
```

Recursively copy a directory and its contents:
```
sf-push -R local_folder /documents
```

Copy multiple files to a directory on the SF storage device:
```
sf-push file1.txt file2.txt images /backup
```

Copy files to a specific partition with a password:
```
sf-push -P secret -p 1 local_docs /documents
```

Copy files to a specific drive:
```
sf-push -b /dev/sdb1 file.txt /backup
```

Enable verbose output for debugging:
```
sf-push -v file.txt /backup
```

## ENVIRONMENT

$HOME/.sfpass
: If this file exists and no password is specified with the -P option, the command will attempt to read the password from the first line of this file.

## NOTES

The command requires an SF storage device to be connected to the system. It supports multiple partitions on the device, which can be accessed using the -p option.

Without the -R option, directories will be skipped and a warning will be displayed.

The destination path should be specified as an absolute path on the SF storage device (starting with /).

## SEE ALSO

sf-pull(1), sf-ls(1), sf-rsync(1)