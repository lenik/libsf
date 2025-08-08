# sf-tree - Display directory tree of SF storage device

## SYNOPSIS

```
sf-tree [options] [path]
```

## DESCRIPTION

The `sf-tree` command displays the directory structure of an SF storage device in a tree format. It provides a visual representation of the file hierarchy, similar to the standard Unix `tree` command but for SF storage devices.

By default, the command displays the tree structure starting from the root directory of the first available SF storage device. Various options allow you to customize the output and specify which device or partition to access.

## OPTIONS

-a
: Show hidden files (those starting with a dot).

-d num
: Limit the depth of the tree display to `num` levels.

-P password
: Specify the password to access the device. If not provided, the command will attempt to read the password from `$HOME/.sfpass`.

-p partition
: Specify the partition number to access. Default is 0.

-b drive
: Specify the drive to use. By default, the first available drive is used.

-l
: List available drives instead of displaying the directory tree.

-v
: Enable verbose output for debugging purposes.

-q
: Enable quiet output, reducing the amount of information displayed.

-h
: Display help message and exit.

## USAGE EXAMPLES

Display the directory tree of the root directory:
```
sf-tree
```

Display the directory tree including hidden files:
```
sf-tree -a
```

Limit the tree depth to 2 levels:
```
sf-tree -d 2
```

Display the tree of a specific directory:
```
sf-tree /documents
```

Display the tree of a specific partition:
```
sf-tree -p 1
```

Display the tree with a specific drive and password:
```
sf-tree -b /dev/sdb1 -P mypassword
```

List available drives:
```
sf-tree -l
```

Enable verbose output for debugging:
```
sf-tree -v
```

## ENVIRONMENT

$HOME/.sfpass
: If this file exists and no password is specified with the -P option, the command will attempt to read the password from the first line of this file.

## NOTES

The command requires an SF storage device to be connected to the system. It supports multiple partitions on the device, which can be accessed using the -p option.

The tree display uses standard ASCII characters to represent the directory structure:
- `|--` for branches
- `` `-- `` for the last item in a directory

## SEE ALSO

sf-ls(1), sf-pull(1), sf-push(1)