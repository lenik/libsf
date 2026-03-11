# sf-burn - Burn ISO file to SF storage device

## SYNOPSIS

```
sf-burn [options] <iso_file>
```

## DESCRIPTION

The `sf-burn` command burns an ISO file to an SF storage device, typically for creating bootable media or transferring disk images to the device.

The command requires an ISO file as an argument and will burn it to the specified or default SF storage device. A progress indicator is displayed during the burning process.

## OPTIONS

-P password
: Specify the password to access the device. If not provided, the command will attempt to read the password from `$HOME/.sfpass`.

-b drive
: Specify the drive to burn to. By default, the first available drive is used.

-v
: Enable verbose output for debugging purposes.

-q
: Enable quiet output, reducing the amount of information displayed.

-h
: Display help message and exit.

## USAGE EXAMPLES

Burn an ISO file to the first available drive:
```
sf-burn image.iso
```

Burn an ISO file to a specific drive:
```
sf-burn -b /dev/sdb1 image.iso
```

Burn an ISO file with a password:
```
sf-burn -P secret image.iso
```

Enable verbose output for debugging:
```
sf-burn -v image.iso
```

## ENVIRONMENT

$HOME/.sfpass
: If this file exists and no password is specified with the -P option, the command will attempt to read the password from the first line of this file.

## NOTES

The command requires an SF storage device to be connected to the system and an ISO file to burn.

A progress indicator is displayed during the burning process, showing the percentage completed.

The command uses the SFDiskUpdateCDROM API function to perform the burning operation.

## SEE ALSO

sf-format(1), sf-ls(1)