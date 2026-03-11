#include "cdrom.h"

#include <bas/log/uselog.h>

#include <sys/stat.h>
#include <sys/types.h> // for off_t, ssize_t

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>   // for int64_t, uint64_t, uint8_t
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>  // for strcasecmp
#include <unistd.h>

#ifdef __linux__

// Helper function to read and trim serial from file
static int read_serial_from_file(const char* path, char* serial_buf, size_t buf_size) {
    FILE* fp = fopen(path, "r");
    if (!fp) {
        logdebug_fmt("read_serial_from_file: failed to open: %s (errno: %d, %s)", path, errno, strerror(errno));
        return -1;
    }
    
    if (fgets(serial_buf, buf_size - 1, fp)) {
        // Remove trailing newline and whitespace
        size_t len = strlen(serial_buf);
        while (len > 0 && (serial_buf[len - 1] == '\n' || 
                          serial_buf[len - 1] == ' ' || 
                          serial_buf[len - 1] == '\t' ||
                          serial_buf[len - 1] == '\r')) {
            serial_buf[len - 1] = '\0';
            len--;
        }
        // Also trim leading whitespace
        char* start = serial_buf;
        while (*start == ' ' || *start == '\t') {
            start++;
        }
        if (start != serial_buf) {
            memmove(serial_buf, start, strlen(start) + 1);
        }
        fclose(fp);
        logdebug_fmt("read_serial_from_file: read serial '%s' (length: %zu) from %s", 
                    serial_buf, strlen(serial_buf), path);
        return 0;
    }
    
    fclose(fp);
    return -1;
}

// Helper function to compare serial numbers
static int serial_match(const char* serial1, const char* serial2) {
    if (!serial1 || !serial2 || strlen(serial1) == 0 || strlen(serial2) == 0) {
        return 0;
    }
    // Try exact match first
    if (strcmp(serial1, serial2) == 0) {
        return 1;
    }
    // Try case-insensitive match
    if (strcasecmp(serial1, serial2) == 0) {
        logdebug_fmt("serial_match: case-insensitive match found");
        return 1;
    }
    return 0;
}

// Helper function to populate cdrom_info from /sys/block device
static void populate_cdrom_info_from_block(const char* device_name, cdrom_info* info, const char* serial) {
    // Copy device name
    strncpy(info->device_name, device_name, sizeof(info->device_name) - 1);
    
    // Get device path
    snprintf(info->device_path, sizeof(info->device_path), "/dev/%s", device_name);
    logdebug_fmt("populate_cdrom_info_from_block: device path: %s", info->device_path);
    
    // Read vendor
    char sys_path[512];
    snprintf(sys_path, sizeof(sys_path), "/sys/block/%s/device/vendor", device_name);
    FILE* fp = fopen(sys_path, "r");
    if (fp) {
        if (fgets(info->vendor, sizeof(info->vendor) - 1, fp)) {
            size_t len = strlen(info->vendor);
            if (len > 0 && info->vendor[len - 1] == '\n') {
                info->vendor[len - 1] = '\0';
            }
            // Trim whitespace
            while (len > 0 && (info->vendor[len - 1] == ' ' || info->vendor[len - 1] == '\t')) {
                info->vendor[len - 1] = '\0';
                len--;
            }
            logdebug_fmt("populate_cdrom_info_from_block: vendor: %s", info->vendor);
        }
        fclose(fp);
    }
    
    // Read model
    snprintf(sys_path, sizeof(sys_path), "/sys/block/%s/device/model", device_name);
    fp = fopen(sys_path, "r");
    if (fp) {
        if (fgets(info->model, sizeof(info->model) - 1, fp)) {
            size_t len = strlen(info->model);
            if (len > 0 && info->model[len - 1] == '\n') {
                info->model[len - 1] = '\0';
            }
            // Trim whitespace
            while (len > 0 && (info->model[len - 1] == ' ' || info->model[len - 1] == '\t')) {
                info->model[len - 1] = '\0';
                len--;
            }
            logdebug_fmt("populate_cdrom_info_from_block: model: %s", info->model);
        }
        fclose(fp);
    }
    
    // Read version
    snprintf(sys_path, sizeof(sys_path), "/sys/block/%s/device/version", device_name);
    fp = fopen(sys_path, "r");
    if (fp) {
        if (fgets(info->version, sizeof(info->version) - 1, fp)) {
            size_t len = strlen(info->version);
            if (len > 0 && info->version[len - 1] == '\n') {
                info->version[len - 1] = '\0';
            }
            // Trim whitespace
            while (len > 0 && (info->version[len - 1] == ' ' || info->version[len - 1] == '\t')) {
                info->version[len - 1] = '\0';
                len--;
            }
            logdebug_fmt("populate_cdrom_info_from_block: version: %s", info->version);
        }
        fclose(fp);
    }
    
    // Get SCSI host
    snprintf(sys_path, sizeof(sys_path), "/sys/block/%s/device/host", device_name);
    fp = fopen(sys_path, "r");
    if (fp) {
        if (fgets(info->scsi_host, sizeof(info->scsi_host) - 1, fp)) {
            size_t len = strlen(info->scsi_host);
            if (len > 0 && info->scsi_host[len - 1] == '\n') {
                info->scsi_host[len - 1] = '\0';
            }
            logdebug_fmt("populate_cdrom_info_from_block: SCSI host: %s", info->scsi_host);
        }
        fclose(fp);
    }
    
    // Check for /dev/cdrom symlink
    char link_target[256] = {0};
    ssize_t link_len = readlink("/dev/cdrom", link_target, sizeof(link_target) - 1);
    if (link_len > 0) {
        link_target[link_len] = '\0';
        logdebug_fmt("populate_cdrom_info_from_block: /dev/cdrom symlink points to: %s", link_target);
        if (strstr(link_target, device_name)) {
            strcpy(info->cdrom_path, "/dev/cdrom");
            logdebug_fmt("populate_cdrom_info_from_block: /dev/cdrom symlink matches device");
        }
    }
    
    // Copy serial
    if (serial) {
        strncpy(info->serial, serial, sizeof(info->serial) - 1);
    }
}

// Find CDROM device in /sys/block by serial number
int find_cdrom_in_sys_block(const char* serial, cdrom_info* info) {
    logdebug_fmt("find_cdrom_in_sys_block: searching for serial: %s", serial ? serial : "(null)");
    
    if (!serial || strlen(serial) == 0 || !info) {
        logdebug_fmt("find_cdrom_in_sys_block: invalid parameters");
        return -1;
    }
    
    // Search /sys/block for CDROM devices
    DIR* dir = opendir("/sys/block");
    if (!dir) {
        logdebug_fmt("find_cdrom_in_sys_block: failed to open /sys/block");
        return -1;
    }
    
    logdebug_fmt("find_cdrom_in_sys_block: opened /sys/block, scanning for CDROM devices");
    
    struct dirent* entry;
    int checked_count = 0;
    
    while ((entry = readdir(dir)) != NULL) {
        // Look for sr* devices (SCSI CDROM)
        if (strncmp(entry->d_name, "sr", 2) != 0) {
            continue;
        }
        
        checked_count++;
        logdebug_fmt("find_cdrom_in_sys_block: checking device: %s", entry->d_name);
        
        // Check if device directory exists
        char device_dir[512];
        snprintf(device_dir, sizeof(device_dir), "/sys/block/%s/device", entry->d_name);
        struct stat st;
        if (stat(device_dir, &st) != 0 || !S_ISDIR(st.st_mode)) {
            logdebug_fmt("find_cdrom_in_sys_block: device directory does not exist: %s", device_dir);
            continue;
        }
        
        // Try to read serial from device/serial
        char serial_path[512];
        char device_serial[256] = {0};
        snprintf(serial_path, sizeof(serial_path), "/sys/block/%s/device/serial", entry->d_name);
        
        if (read_serial_from_file(serial_path, device_serial, sizeof(device_serial)) == 0) {
            // Compare serial numbers
            if (serial_match(device_serial, serial)) {
                loginfo_fmt("find_cdrom_in_sys_block: found matching device: %s (serial: %s)", entry->d_name, serial);
                populate_cdrom_info_from_block(entry->d_name, info, serial);
                closedir(dir);
                logdebug_fmt("find_cdrom_in_sys_block: checked %d CDROM devices, match found", checked_count);
                return 0;
            } else {
                logdebug_fmt("find_cdrom_in_sys_block: device %s serial mismatch (expected: %s, got: %s)", 
                            entry->d_name, serial, device_serial);
            }
        }
    }
    
    closedir(dir);
    logdebug_fmt("find_cdrom_in_sys_block: checked %d CDROM devices, no match", checked_count);
    return -1;
}

// Find CDROM device in /sys/devices (USB devices) by serial number
int find_cdrom_in_sys_devices(const char* serial, cdrom_info* info) {
    logdebug_fmt("find_cdrom_in_sys_devices: searching for serial: %s", serial ? serial : "(null)");
    
    if (!serial || strlen(serial) == 0 || !info) {
        logdebug_fmt("find_cdrom_in_sys_devices: invalid parameters");
        return -1;
    }
    
    // Search /sys/devices for USB devices with matching serial
    // USB devices are typically under /sys/devices/.../usb*/.../
    DIR* dir = opendir("/sys/devices");
    if (!dir) {
        logdebug_fmt("find_cdrom_in_sys_devices: failed to open /sys/devices");
        return -1;
    }
    
    logdebug_fmt("find_cdrom_in_sys_devices: opened /sys/devices, searching for USB device with serial");
    
    struct dirent* entry;
    int checked_count = 0;
    
    // Recursively search for USB device directories with serial files
    // For efficiency, we'll search in /sys/bus/usb/devices which is a symlink to USB devices
    closedir(dir);
    dir = opendir("/sys/bus/usb/devices");
    if (!dir) {
        logdebug_fmt("find_cdrom_in_sys_devices: failed to open /sys/bus/usb/devices");
        return -1;
    }
    
    logdebug_fmt("find_cdrom_in_sys_devices: searching in /sys/bus/usb/devices");
    
    while ((entry = readdir(dir)) != NULL) {
        // Skip . and ..
        if (entry->d_name[0] == '.') {
            continue;
        }
        
        // Skip entries with ':' (these are interfaces, not devices)
        if (strchr(entry->d_name, ':') != NULL) {
            continue;
        }
        
        checked_count++;
        logdebug_fmt("find_cdrom_in_sys_devices: checking USB device: %s", entry->d_name);
        
        // Check for serial file
        char serial_path[512];
        char device_serial[256] = {0};
        snprintf(serial_path, sizeof(serial_path), "/sys/bus/usb/devices/%s/serial", entry->d_name);
        
        if (read_serial_from_file(serial_path, device_serial, sizeof(device_serial)) == 0) {
            // Compare serial numbers
            if (serial_match(device_serial, serial)) {
                loginfo_fmt("find_cdrom_in_sys_devices: found matching USB device: %s (serial: %s)", entry->d_name, serial);
                
                // Now find the corresponding CDROM device in /sys/block
                // The USB device might have a CDROM interface, find it
                DIR* block_dir = opendir("/sys/block");
                if (block_dir) {
                    struct dirent* block_entry;
                    while ((block_entry = readdir(block_dir)) != NULL) {
                        if (strncmp(block_entry->d_name, "sr", 2) != 0) {
                            continue;
                        }
                        
                        // Check if this sr* device is connected to our USB device
                        char device_link[512];
                        snprintf(device_link, sizeof(device_link), "/sys/block/%s/device", block_entry->d_name);
                        char resolved_link[512];
                        if (realpath(device_link, resolved_link)) {
                            // Check if resolved path contains our USB device name
                            if (strstr(resolved_link, entry->d_name)) {
                                loginfo_fmt("find_cdrom_in_sys_devices: found CDROM device %s for USB device %s", 
                                           block_entry->d_name, entry->d_name);
                                populate_cdrom_info_from_block(block_entry->d_name, info, serial);
                                closedir(block_dir);
                                closedir(dir);
                                logdebug_fmt("find_cdrom_in_sys_devices: checked %d USB devices, match found", checked_count);
                                return 0;
                            }
                        }
                    }
                    closedir(block_dir);
                }
                
                // If we found the USB device but no CDROM, still return success with partial info
                logwarn_fmt("find_cdrom_in_sys_devices: found USB device %s but no CDROM device", entry->d_name);
                strncpy(info->serial, serial, sizeof(info->serial) - 1);
                closedir(dir);
                return 0;
            } else {
                logdebug_fmt("find_cdrom_in_sys_devices: USB device %s serial mismatch (expected: %s, got: %s)", 
                            entry->d_name, serial, device_serial);
            }
        }
    }
    
    closedir(dir);
    logdebug_fmt("find_cdrom_in_sys_devices: checked %d USB devices, no match", checked_count);
    return -1;
}

// Find CDROM device info by serial number from /sys filesystem
int find_cdrom_by_serial(const char* serial, cdrom_info* info) {
    logdebug_fmt("find_cdrom_by_serial: searching for serial: %s", serial ? serial : "(null)");
    
    if (!serial || strlen(serial) == 0 || !info) {
        logdebug_fmt("find_cdrom_by_serial: invalid parameters");
        return -1;
    }
    
    memset(info, 0, sizeof(cdrom_info));
    
    // First try /sys/block (direct CDROM device search)
    if (find_cdrom_in_sys_block(serial, info) == 0) {
        loginfo_fmt("find_cdrom_by_serial: found device via /sys/block");
        return 0;
    }
    
    // If not found, try /sys/devices (USB device search)
    if (find_cdrom_in_sys_devices(serial, info) == 0) {
        loginfo_fmt("find_cdrom_by_serial: found device via /sys/devices");
        return 0;
    }
    
    logdebug_fmt("find_cdrom_by_serial: device not found in /sys/block or /sys/devices");
    return -1;
}

// Get used size from ISO9660 headers on CDROM device
// ISO9660 Primary Volume Descriptor (PVD) is at sector 16 (offset 32768 bytes)
// PVD contains volume size information at offset 80-87 (8 bytes, little-endian)
int64_t get_cdrom_used_size_from_iso(const char* device_path) {
    logdebug_fmt("get_cdrom_used_size_from_iso: reading ISO headers from: %s", device_path);
    
    if (!device_path || strlen(device_path) == 0) {
        logdebug_fmt("get_cdrom_used_size_from_iso: invalid device path");
        return -1;
    }
    
    // Open the CDROM device
    int fd = open(device_path, O_RDONLY);
    if (fd < 0) {
        logdebug_fmt("get_cdrom_used_size_from_iso: failed to open device: %s (errno: %d, %s)", 
                    device_path, errno, strerror(errno));
        return -1;
    }
    
    // ISO9660 PVD is at sector 16 (2048 bytes per sector)
    off_t pvd_offset = 16 * 2048;
    
    // Seek to PVD
    if (lseek(fd, pvd_offset, SEEK_SET) != pvd_offset) {
        logdebug_fmt("get_cdrom_used_size_from_iso: failed to seek to PVD offset: %lld (errno: %d, %s)", 
                    (long long)pvd_offset, errno, strerror(errno));
        close(fd);
        return -1;
    }
    
    // Read PVD header (need at least 88 bytes to get volume size)
    uint8_t pvd[2048];
    ssize_t bytes_read = read(fd, pvd, sizeof(pvd));
    if (bytes_read < 88) {
        logdebug_fmt("get_cdrom_used_size_from_iso: failed to read PVD (read %zd bytes, need 88)", bytes_read);
        close(fd);
        return -1;
    }
    
    // Check for ISO9660 signature ("CD001" at offset 1)
    if (pvd[0] != 1 || memcmp(&pvd[1], "CD001", 5) != 0) {
        logdebug_fmt("get_cdrom_used_size_from_iso: invalid ISO9660 signature");
        close(fd);
        return -1;
    }
    
    // Read volume space size (8 bytes, both-endian format, at offset 80)
    // ISO9660 stores this in both-endian format:
    // - Bytes 0-3: little-endian (32-bit value)
    // - Bytes 4-7: big-endian (32-bit value, same as little-endian)
    // Both should contain the same value (for validation)
    uint32_t volume_size_le = 0;
    uint32_t volume_size_be = 0;
    
    // Read little-endian (bytes 0-3)
    for (int i = 0; i < 4; i++) {
        volume_size_le |= ((uint32_t)pvd[80 + i]) << (i * 8);
    }
    
    // Read big-endian (bytes 4-7)
    for (int i = 0; i < 4; i++) {
        volume_size_be |= ((uint32_t)pvd[80 + 4 + i]) << ((3 - i) * 8);
    }
    
    logdebug_fmt("get_cdrom_used_size_from_iso: raw bytes at offset 80: %02x %02x %02x %02x %02x %02x %02x %02x",
                pvd[80], pvd[81], pvd[82], pvd[83], pvd[84], pvd[85], pvd[86], pvd[87]);
    logdebug_fmt("get_cdrom_used_size_from_iso: LE=%u, BE=%u", volume_size_le, volume_size_be);
    
    // Validate that both values match (ISO9660 requirement)
    if (volume_size_le != volume_size_be) {
        logwarn_fmt("get_cdrom_used_size_from_iso: both-endian mismatch (LE: %u, BE: %u), using LE", 
                   volume_size_le, volume_size_be);
    }
    
    // Use little-endian value (both should be the same)
    uint32_t volume_size_blocks = volume_size_le;
    
    // Validate reasonable range (1 block to 1TB = ~536M blocks)
    // Maximum reasonable: 1TB = 1,099,511,627,776 bytes = 536,870,912 blocks
    if (volume_size_blocks == 0 || volume_size_blocks > 536870912U) {
        logwarn_fmt("get_cdrom_used_size_from_iso: invalid volume size: %u blocks (out of range 1-%u)", 
                   volume_size_blocks, 536870912U);
        close(fd);
        return -1;
    }
    
    // Convert to bytes (ISO9660 uses 2048-byte logical blocks)
    int64_t used_size = (int64_t)volume_size_blocks * 2048;
    
    // Additional validation: used size should be reasonable (not exceed 2TB)
    // Also check for obviously wrong values (like the huge number the user reported)
    int64_t max_reasonable = 2LL * 1024 * 1024 * 1024 * 1024;  // 2TB
    if (used_size < 0 || used_size > max_reasonable) {
        logwarn_fmt("get_cdrom_used_size_from_iso: calculated size out of range: %lld bytes (max: %lld)", 
                   (long long)used_size, (long long)max_reasonable);
        close(fd);
        return -1;
    }
    
    // Extra safety check: if the value seems corrupted (e.g., > 10TB), reject it
    if (used_size > (10LL * 1024 * 1024 * 1024 * 1024)) {
        logwarn_fmt("get_cdrom_used_size_from_iso: size seems corrupted: %lld bytes, rejecting", (long long)used_size);
        close(fd);
        return -1;
    }
    
    loginfo_fmt("get_cdrom_used_size_from_iso: ISO volume size: %u blocks (%lld bytes, %lld MB)", 
               volume_size_blocks, 
               (long long)used_size,
               (long long)(used_size / (1024 * 1024)));
    
    close(fd);
    return used_size;
}

int get_cdrom_usage(const cdrom_info* info, const char* serial, cdrom_usage* usage) {
    if (!usage) {
        return -1;
    }
    
    // Initialize usage struct
    usage->capacity = 0;
    usage->used_size = 0;
    usage->iso_size = 0;
    
    cdrom_info cdrom_info_local;
    const cdrom_info* cdrom = NULL;
    
    // Get cdrom_info if not provided
    if (info) {
        cdrom = info;
    } else if (serial) {
        if (find_cdrom_by_serial(serial, &cdrom_info_local) != 0) {
            logdebug_fmt("get_cdrom_usage: failed to find CDROM by serial: %s", serial);
            return -1;
        }
        cdrom = &cdrom_info_local;
    } else {
        logdebug_fmt("get_cdrom_usage: no info or serial provided");
        return -1;
    }
    
    // Get system size from /sys/block/sr*/size (in 512-byte sectors)
    char size_path[512];
    snprintf(size_path, sizeof(size_path), "/sys/block/%s/size", cdrom->device_name);
    logdebug_fmt("get_cdrom_usage: reading system size from: %s", size_path);
    FILE* fp = fopen(size_path, "r");
    if (fp) {
        char size_str[64] = {0};
        if (fgets(size_str, sizeof(size_str) - 1, fp)) {
            // Size is in 512-byte sectors
            int64_t sectors = strtoll(size_str, NULL, 10);
            usage->capacity = sectors * 512;
            loginfo_fmt("get_cdrom_usage: system CDROM size: %lld bytes (%lld MB)", 
                       (long long)usage->capacity, (long long)(usage->capacity / (1024 * 1024)));
        }
        fclose(fp);
    } else {
        logdebug_fmt("get_cdrom_usage: failed to open size file: %s", size_path);
    }
    
    // Get ISO size from ISO headers
    const char* dev_path = cdrom->device_path;
    if (strlen(cdrom->cdrom_path) > 0) {
        dev_path = cdrom->cdrom_path;
    }
    usage->iso_size = get_cdrom_used_size_from_iso(dev_path);
    
    // Set used_size to iso_size by default
    if (usage->iso_size > 0) {
        usage->used_size = usage->iso_size;
        loginfo_fmt("get_cdrom_usage: ISO volume size: %lld bytes (%lld MB)", 
                   (long long)usage->iso_size, (long long)(usage->iso_size / (1024 * 1024)));
    }
    
    return 0;
}

#else

// Non-Linux: return error
int find_cdrom_by_serial(const char* serial, cdrom_info* info) {
    (void)serial;
    (void)info;
    return -1;
}

int find_cdrom_in_sys_block(const char* serial, cdrom_info* info) {
    (void)serial;
    (void)info;
    return -1;
}

int find_cdrom_in_sys_devices(const char* serial, cdrom_info* info) {
    (void)serial;
    (void)info;
    return -1;
}

int64_t get_cdrom_used_size_from_iso(const char* device_path) {
    (void)device_path;
    return -1;
}

int get_cdrom_usage(const cdrom_info* info, const char* serial, cdrom_usage* usage) {
    (void)info;
    (void)serial;
    (void)usage;
    return -1;
}

#endif
