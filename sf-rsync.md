# sf-rsync - Synchronize directories with SF storage device

## SYNOPSIS

```
sf-rsync [options] <source> <destination>
```

## DESCRIPTION

The `sf-rsync` command synchronizes directories between the local filesystem and an SF storage device. It compares files in the source and destination directories and copies only those that are missing or different, making it efficient for keeping directories synchronized.

The command works bidirectionally in terms of specifying source and destination, but it primarily copies from the local filesystem to the SF storage device. With the `--delete` option, it can also remove files from the destination that no longer exist in the source.

## OPTIONS

-P password
: Specify the password to access the device. If not provided, the command will attempt to read the password from `$HOME/.sfpass`.

-p partition
: Specify the partition number to access. Default is 0.

-b drive
: Specify the drive to use. By default, the first available drive is used.

--delete
: Delete extra files in the destination that don't exist in the source.

-v
: Enable verbose output for debugging purposes.

-q
: Enable quiet output, reducing the amount of information displayed.

-h
: Display help message and exit.

## USAGE EXAMPLES

Synchronize a local directory with a directory on the SF storage device:
```
sf-rsync ./local_dir /sf_dir
```

Synchronize with verbose output:
```
sf-rsync -v ./local_dir /sf_dir
```

Synchronize with a specific password:
```
sf-rsync -P secret ./local_dir /sf_dir
```

Synchronize and delete extra files on the device:
```
sf-rsync --delete ./local_dir /sf_dir
```

Synchronize with a specific drive:
```
sf-rsync -b /dev/sdb1 ./local_dir /sf_dir
```

## ENVIRONMENT

$HOME/.sfpass
: If this file exists and no password is specified with the -P option, the command will attempt to read the password from the first line of this file.

## NOTES

The command requires an SF storage device to be connected to the system. It supports multiple partitions on the device, which can be accessed using the -p option.

File comparison is based on file size only. Files with the same size are considered identical and are not copied.

The --delete option only works when synchronizing from the local filesystem to the SF storage device.

Directory structures are preserved during synchronization.

## SEE ALSO

sf-push(1), sf-pull(1), sf-ls(1)