# sf-format - Format SF storage device partition

## SYNOPSIS

```
sf-format [options]
```

## DESCRIPTION

The `sf-format` command formats a partition on an SF storage device, erasing all data on that partition. It prepares the partition for use by creating a new file system structure.

By default, the command formats partition 0 of the first available SF storage device. Various options allow you to specify which device or partition to format and set a password for the device.

## OPTIONS

-P password
: Specify the password to set for the device after formatting. If not provided, the command will attempt to read the password from `$HOME/.sfpass`.

-p partition
: Specify the partition number to format. Default is 0.

-b drive
: Specify the drive to format. By default, the first available drive is used.

-v
: Enable verbose output for debugging purposes.

-q
: Enable quiet output, reducing the amount of information displayed.

-h
: Display help message and exit.

## USAGE EXAMPLES

Format the first available drive:
```
sf-format
```

Format a specific drive:
```
sf-format -b /dev/sdb1
```

Format with a password:
```
sf-format -P secret
```

Format a specific partition:
```
sf-format -p 1
```

Enable verbose output for debugging:
```
sf-format -v
```

## ENVIRONMENT

$HOME/.sfpass
: If this file exists and no password is specified with the -P option, the command will attempt to read the password from the first line of this file.

## NOTES

Formatting erases all data on the specified partition. Make sure to backup any important data before formatting.

The command requires an SF storage device to be connected to the system.

After formatting, if a password is specified, it will be set on the device for future access protection.

The command also displays device information such as capacity, serial number, and LUN information during the process.

## WARNINGS

This operation is irreversible and will permanently delete all data on the formatted partition. Use with caution.

## SEE ALSO

sf-ls(1), sf-burn(1)