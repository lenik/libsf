# SF Burner - ISO Creation and Burning Utility

## Overview

SF Burner is a utility for creating ISO 9660 images from directories and burning them to seczure device CDROM partitions. It supports both GUI and console modes.

## ISO Format Requirements

The seczure device CDROM format requires specific ISO 9660 options to ensure compatibility. The ISO generation uses the following mkisofs/genisoimage flags:

- `-iso-level 3`: ISO 9660 level 3 format (allows files larger than 2GB and deep directory structures)
- `-R`: Rock Ridge extensions (POSIX file permissions and long filenames)
- `-J`: Joliet extensions (Windows-compatible long filenames)
- `-U`: Allow untranslated filenames (preserve special characters)
- `-l`: Allow full 31-character filenames (ISO 9660 level 1 compatibility)
- `-L`: Allow dots in filenames (relaxed filename restrictions)
- `-d`: Omit trailing period from files (compatibility)
- `-N`: Omit version numbers from filenames (compatibility)

### Why These Options?

The seczure device's `SFDiskUpdateCDROM` function requires ISOs that conform to a specific format. Without these options, the ISO may be rejected with error code `FSSHELL_UPDATE_CDROM_ISO_FORMAT_ERROR (1125)`.

The key differences from a basic ISO:
1. **ISO Level 3**: Required for modern file systems with large files and deep directory structures
2. **Rock Ridge + Joliet**: Ensures cross-platform compatibility (Linux/Windows)
3. **Relaxed filename restrictions**: Allows filenames that don't strictly conform to ISO 9660 level 1 (8.3 format)

## Usage

### Console Mode

Create ISO from directory and burn:
```bash
sf-burner -d /path/to/directory
```

Burn existing ISO:
```bash
sf-burner -i /path/to/image.iso
```

Specify drive and password:
```bash
sf-burner -d /path/to/directory -b A -p password
```

### GUI Mode

Launch GUI:
```bash
sf-burner
```

Or with initial file/directory:
```bash
sf-burner /path/to/directory
sf-burner /path/to/image.iso
```

## Building

The burner is written in Vala and requires:
- Vala compiler (valac)
- GTK+ 3.0 development libraries
- seczure SDK headers and libraries

Build with:
```bash
cd sdk/app/burner
make
```

## Troubleshooting

### ISO Format Error (1125)

If you encounter `FSSHELL_UPDATE_CDROM_ISO_FORMAT_ERROR (1125)`, ensure:
1. The ISO was created with all required flags (see above)
2. The ISO is a valid ISO 9660 format (check with `file image.iso`)
3. The seczure device is properly initialized

### Missing genisoimage/mkisofs

The burner requires either `genisoimage` or `mkisofs` to be installed:
- Debian/Ubuntu: `apt-get install genisoimage`
- Fedora: `dnf install genisoimage`
- Arch: `pacman -S cdrtools`

## Implementation Notes

The ISO creation code is located in three places in `sf-burner.vala`:
1. `create_iso_from_directory()` - GUI mode directory conversion
2. Console mode directory conversion (main function)
3. `create_iso_from_files()` - File list to ISO conversion

All three locations use the same set of flags to ensure consistent ISO format.

