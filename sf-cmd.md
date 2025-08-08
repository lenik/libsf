# sf-cmd - Interactive command-line interface for SF storage device

## SYNOPSIS

```
sf-cmd [options]
```

## DESCRIPTION

The `sf-cmd` command provides an interactive command-line interface for managing SF storage devices. It offers a shell-like environment where users can execute various commands to interact with the device.

The program starts an interactive session where users can type commands to list directory contents, delete files, rename files, format the drive, and perform other operations. The interface is text-based and provides immediate feedback for each command.

## OPTIONS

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

-h, --help
: Display help message and exit.

## USAGE EXAMPLES

Start interactive session with default settings:
```
sf-cmd
```

Start interactive session with a specific drive:
```
sf-cmd -b /dev/sdb1
```

Start interactive session with a password:
```
sf-cmd -P secret
```

Start interactive session with a specific partition:
```
sf-cmd -p 1
```

Enable verbose output:
```
sf-cmd -v
```

## INTERACTIVE COMMANDS

ls
: List directory contents of the current path.

delete <file>
: Delete a file or directory.

rename <old> <new>
: Rename a file or directory.

pwd
: Print the current working path.

format
: Format the current drive.

setpass <password>
: Set the drive password.

quit
: Exit the program.

help
: Show help message with available commands.

## ENVIRONMENT

$HOME/.sfpass
: If this file exists and no password is specified with the -P option, the command will attempt to read the password from the first line of this file.

## NOTES

The command requires an SF storage device to be connected to the system.

The interface is text-based and provides immediate feedback for each command.

Commands are executed in the context of the current partition and path.

The program starts in the root directory of the specified or default partition.

## SEE ALSO

sf-ls(1), sf-pull(1), sf-push(1), sf-format(1)