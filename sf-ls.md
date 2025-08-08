# sf-ls - List files and directories on SF storage device

## SYNOPSIS

```
sf-ls [-a] [-l] [-P password] [-p partition] [-b drive] [path]
```

## DESCRIPTION

The `sf-ls` command lists files and directories stored on an SF storage device. It provides similar functionality to the standard Unix `ls` command but operates on SF storage devices.

By default, the command lists the contents of the root directory of the first available SF storage device. Various options allow you to customize the output format and specify which device or partition to access.

## OPTIONS

-a
: Show all files, including hidden files (those starting with a dot).

-l
: Use long format, displaying detailed file information including permissions, owner, group, size, and modification time.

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

List files in the root directory of the first available drive:
```
sf-ls
```

List all files (including hidden ones) in long format:
```
sf-ls -al
```

List files in a specific directory:
```
sf-ls /documents
```

List files on a specific partition:
```
sf-ls -p 1
```

List files with a specific drive and password:
```
sf-ls -b /dev/sdb1 -P mypassword
```

Enable verbose output for debugging:
```
sf-ls -v
```

## ENVIRONMENT

$HOME/.sfpass
: If this file exists and no password is specified with the -P option, the command will attempt to read the password from the first line of this file.

## NOTES

The command requires an SF storage device to be connected to the system. It supports multiple partitions on the device, which can be accessed using the -p option.

The long format output is simulated and does not reflect actual file permissions or modification times, as these are not available from the SF storage device.

## SEE ALSO

sf-tree(1), sf-pull(1), sf-push(1)