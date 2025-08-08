# sf-pull - Copy files from SF storage device to local filesystem

## SYNOPSIS

```
sf-pull [-R] [-P password] [-p partition] [-b drive] <files>... <localdir>
```

## DESCRIPTION

The `sf-pull` command copies files and directories from an SF storage device to the local filesystem. It functions similarly to the standard Unix `cp` command but is specifically designed for SF storage devices.

The command requires at least one source file or directory on the SF storage device and a destination directory on the local filesystem. Multiple source files can be specified, but only one destination directory is allowed.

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

Copy a single file from the SF storage device to the local directory:
```
sf-pull file.txt ./local_backup
```

Recursively copy a directory and its contents:
```
sf-pull -R documents ./local_backup
```

Copy multiple files to a local directory:
```
sf-pull file1.txt file2.txt images ./local_backup
```

Copy files from a specific partition with a password:
```
sf-pull -P secret -p 1 documents ./backup
```

Copy files from a specific drive:
```
sf-pull -b /dev/sdb1 file.txt ./backup
```

Enable verbose output for debugging:
```
sf-pull -v file.txt ./backup
```

## ENVIRONMENT

$HOME/.sfpass
: If this file exists and no password is specified with the -P option, the command will attempt to read the password from the first line of this file.

## NOTES

The command requires an SF storage device to be connected to the system. It supports multiple partitions on the device, which can be accessed using the -p option.

Without the -R option, directories will be skipped and a warning will be displayed.

The destination directory must exist before running the command.

## SEE ALSO

sf-push(1), sf-ls(1), sf-rsync(1)