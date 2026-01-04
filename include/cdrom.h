#ifndef CDROM_H
#define CDROM_H

#include <stdint.h>

// CDROM device information structure
typedef struct {
    char device_name[32];      // e.g., "sr0"
    char device_path[256];     // e.g., "/dev/sr0"
    char cdrom_path[256];      // e.g., "/dev/cdrom" (if symlink exists)
    char vendor[128];          // Vendor name
    char model[128];            // Model name
    char version[128];         // Version/firmware
    char serial[256];          // Serial number
    char scsi_host[64];        // SCSI host number
} cdrom_info;

// Find CDROM device by serial number
// Returns 0 on success, -1 on failure
int find_cdrom_by_serial(const char* serial, cdrom_info* info);

// Find CDROM device in /sys/block by serial number
// Returns 0 on success, -1 on failure
int find_cdrom_in_sys_block(const char* serial, cdrom_info* info);

// Find CDROM device in /sys/devices (USB devices) by serial number
// Returns 0 on success, -1 on failure
int find_cdrom_in_sys_devices(const char* serial, cdrom_info* info);

// Get used size from ISO9660 headers on CDROM device
// Returns used size in bytes on success, -1 on failure
int64_t get_cdrom_used_size_from_iso(const char* device_path);

// CDROM usage information structure
typedef struct {
    int64_t capacity;    // System size (from /sys/block/sr*/size)
    int64_t used_size;   // Used size (default := iso_size)
    int64_t iso_size;    // ISO9660 volume size from headers
} cdrom_usage;

// Get CDROM usage information (capacity, used_size, iso_size)
// Returns 0 on success, -1 on failure
// If cdrom_info is provided, uses it; otherwise finds CDROM by serial
int get_cdrom_usage(const cdrom_info* info, const char* serial, cdrom_usage* usage);

#endif // CDROM_H

