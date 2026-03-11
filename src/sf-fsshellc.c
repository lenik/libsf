#define SF_NO_WRAP 1

#include "fsshellc_lib.h"
#include "sf-api.h"

#include <bas/log/uselog.h>

#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define LOG_BEGIN(fmt, ...) loglog_fmt("Invoke %s(" fmt ")", __func__, ##__VA_ARGS__)
#define LOG_BEGIN2(fmt, ...) logdebug_fmt("Invoke %s(" fmt ")", __func__, ##__VA_ARGS__)
#define LOG_ERROR(ret, fmt, ...) logerror_fmt("    error %s(" fmt ") => %d (%s)", __func__, ##__VA_ARGS__, (ret), getErrorName(ret))
#define LOG_RET(ret) loglog_fmt("    %s => %d", __func__, (ret))
#define LOG_RET2(ret) logdebug_fmt("    %s => %d", __func__, (ret))
#define LOG_OK(ret, fmt, ...) loglog_fmt("    ok %s(" fmt ") => %d", __func__, ##__VA_ARGS__, (ret))
#define LOG_OK2(ret, fmt, ...) logdebug_fmt("    ok %s(" fmt ") => %d", __func__, ##__VA_ARGS__, (ret))

// Helper function to convert attribute flags to flag names separated by '|'
static const char* getAttrFlagNames(uint32_t attr) {
    static char buf[256];
    buf[0] = '\0';
    
    if (attr == FILE_ATTR_INVALID) {
        return "INVALID";
    }
    
    int first = 1;
    if (attr & FILE_ATTR_DIR) {
        if (!first) {
            strcat(buf, "|");
        }
        strcat(buf, "DIR");
        first = 0;
    }
    
    // Handle any other unknown bits
    uint32_t remaining = attr & ~FILE_ATTR_DIR;
    if (remaining != 0) {
        if (!first) {
            strcat(buf, "|");
        }
        char hex[16];
        sprintf(hex, "0x%08X", remaining);
        strcat(buf, hex);
    }
    
    if (buf[0] == '\0') {
        return "0x00000000";
    }
    
    return buf;
}

// Helper function to format first 40 bytes of data buffer with escaped characters
static const char* formatBufferPreview(const uint8_t *p_buffer, uint32_t i_len) {
    static char buf[256];
    if (p_buffer == NULL) {
        return "(null)";
    }
    
    uint32_t preview_len = (i_len < 40) ? i_len : 40;
    char *p = buf;
    *p = '\0';
    
    for (uint32_t i = 0; i < preview_len; i++) {
        uint8_t c = p_buffer[i];
        if (c == '\0') {
            strcpy(p, "\\0");
            p += 2;
        } else if (c == '\n') {
            strcpy(p, "\\n");
            p += 2;
        } else if (c == '\r') {
            strcpy(p, "\\r");
            p += 2;
        } else if (c == '\t') {
            strcpy(p, "\\t");
            p += 2;
        } else if (c == '\\') {
            strcpy(p, "\\\\");
            p += 2;
        } else if (c >= 32 && c < 127) {
            // Printable ASCII character
            *p++ = c;
            *p = '\0';
        } else {
            // Non-printable, show as hex
            sprintf(p, "\\x%02X", c);
            p += 4;
        }
    }
    
    if (i_len > 40) {
        strcpy(p, "...");
    }
    
    return buf;
}

// Tracking state for consecutive sf_read() calls
static struct {
    int fd;
    uint8_t *buffer;
    uint32_t total_read;
    uint32_t call_count;
    uint8_t first_buffer_preview[40];
    uint32_t first_read_size;
} read_stats = {-1, NULL, 0, 0, {0}, 0};

// Tracking state for consecutive sf_write() calls
static struct {
    int fd;
    uint8_t *buffer;
    uint32_t total_written;
    uint32_t call_count;
    uint8_t first_buffer_preview[40];
    uint32_t first_write_size;
} write_stats = {-1, NULL, 0, 0, {0}, 0};

// Dump accumulated read statistics
static void dump_read_stats(void) {
    if (read_stats.call_count > 0) {
        if (read_stats.buffer != NULL && read_stats.first_read_size > 0) {
            loginfo_fmt("    sf_read => %u (accumulated from %u calls), buffer[%u]: \"%s\"", 
                       read_stats.total_read, read_stats.call_count, 
                       read_stats.first_read_size, 
                       formatBufferPreview(read_stats.first_buffer_preview, read_stats.first_read_size));
        } else {
            loginfo_fmt("    sf_read => %u (accumulated from %u calls)", 
                       read_stats.total_read, read_stats.call_count);
        }
    }
    // Reset stats
    read_stats.fd = -1;
    read_stats.buffer = NULL;
    read_stats.total_read = 0;
    read_stats.call_count = 0;
    read_stats.first_read_size = 0;
}

// Dump accumulated write statistics
static void dump_write_stats(void) {
    if (write_stats.call_count > 0) {
        if (write_stats.buffer != NULL && write_stats.first_write_size > 0) {
            loginfo_fmt("    sf_write => %u (accumulated from %u calls), buffer[%u]: \"%s\"", 
                       write_stats.total_written, write_stats.call_count, 
                       write_stats.first_write_size, 
                       formatBufferPreview(write_stats.first_buffer_preview, write_stats.first_write_size));
        } else {
            loginfo_fmt("    sf_write => %u (accumulated from %u calls)", 
                       write_stats.total_written, write_stats.call_count);
        }
    }
    // Reset stats
    write_stats.fd = -1;
    write_stats.buffer = NULL;
    write_stats.total_written = 0;
    write_stats.call_count = 0;
    write_stats.first_write_size = 0;
}

int sf_diskSetDriverMode(int nDriverMode) {
    LOG_BEGIN("%d", nDriverMode);
    int ret = SFDiskSetDriverMode(nDriverMode);
    if (ret != 0) LOG_ERROR(ret, "%d", nDriverMode); else LOG_RET(ret);
    return ret;
}

int sf_diskGetCount(void) {
    LOG_BEGIN("");
    int ret = SFDiskGetCount();
    LOG_RET(ret);
    return ret;
}

int sf_diskGetCountByID(uint16_t wVID, uint16_t wPID) {
    LOG_BEGIN("%u, %u", wVID, wPID);
    int ret = SFDiskGetCountByID(wVID, wPID);
    if (ret < 0) LOG_ERROR(ret, "%u, %u", wVID, wPID); else LOG_RET(ret);
    return ret;
}

int sf_diskSetUSBTransHelper(size_t helper_control_transfer, size_t helper_bulk_transfer) {
    LOG_BEGIN("%zu, %zu", helper_control_transfer, helper_bulk_transfer);
    int ret = SFDiskSetUSBTransHelper(helper_control_transfer, helper_bulk_transfer);
    if (ret != 0) LOG_ERROR(ret, "%zu, %zu", helper_control_transfer, helper_bulk_transfer); else LOG_RET(ret);
    return ret;
}

int sf_diskGetDrives(char *szDrives, int nBufferLength) {
    LOG_BEGIN("%p, %d", szDrives, nBufferLength);
    int ret = SFDiskGetDrives(szDrives, nBufferLength);
    if (ret <= 0) {
        LOG_ERROR(ret, "%p, %d", szDrives, nBufferLength);
    } else {
        LOG_OK(ret, "%s", szDrives);
    }
    return ret;
}

int sf_diskGetConnectionAddress(const char *szDrive, uint32_t *nBusNum, uint32_t *nDevAddr) {
    LOG_BEGIN("%s, %p, %p", szDrive, nBusNum, nDevAddr);
    int ret = SFDiskGetConnectionAddress(szDrive, nBusNum, nDevAddr);
    if (ret != 0) LOG_ERROR(ret, "%s, %p, %p", szDrive, nBusNum, nDevAddr); else LOG_RET(ret);
    return ret;
}

int sf_diskGetSN(const char *szDrive, char *szSerial, int32_t nBufferLength) {
    LOG_BEGIN("%s, %p, %d", szDrive, szSerial, nBufferLength);
    int ret = SFDiskGetSN(szDrive, szSerial, nBufferLength);
    // ret is serial length on success (>0), error code on failure (<=0)
    if (ret <= 0) 
        LOG_ERROR(ret, "%s, %p, %d", szDrive, szSerial, nBufferLength); 
    else 
        LOG_OK(ret, "%s", szSerial);
    return ret;
}

int sf_diskGetCapacity(const char *szDrive, int64_t *nSize) {
    LOG_BEGIN("%s, %p", szDrive, nSize);
    int ret = SFDiskGetCapacity(szDrive, nSize);
    if (ret != 0) LOG_ERROR(ret, "%s, %p", szDrive, nSize); else LOG_RET(ret);
    return ret;
}

int sf_diskGetLUNInfoList(const char *szDrive, struct TFSLUNInfoList *aLUNInfoList) {
    LOG_BEGIN("%s, %p", szDrive, aLUNInfoList);
    int ret = SFDiskGetLUNInfoList(szDrive, aLUNInfoList);
    if (ret != 0) LOG_ERROR(ret, "%s, %p", szDrive, aLUNInfoList); else LOG_RET(ret);
    return ret;
}

int sf_diskSetLUNReadOnly(const char *szDrive, struct TFSLUNReadOnlyInfoList *aLUNReadOnlyInfoList, int32_t bTemp) {
    LOG_BEGIN("%s, %p, %d", szDrive, aLUNReadOnlyInfoList, bTemp);
    int ret = SFDiskSetLUNReadOnly(szDrive, aLUNReadOnlyInfoList, bTemp);
    if (ret != 0) LOG_ERROR(ret, "%s, %p, %d", szDrive, aLUNReadOnlyInfoList, bTemp); else LOG_RET(ret);
    return ret;
}

int sf_diskOpen(const char *szDrive, const char *szPwd) {
    LOG_BEGIN("%s, %s", szDrive, szPwd ? szPwd : "(null)");
    int ret = SFDiskOpen(szDrive, szPwd);
    if (ret != 0) LOG_ERROR(ret, "%s, %s", szDrive, szPwd ? szPwd : "(null)"); else LOG_RET(ret);
    return ret;
}

int sf_diskOpenAsUser(const char *szDrive, const char *szUser, const char *szPwd) {
    LOG_BEGIN("%s, %s, %s", szDrive, szUser ? szUser : "(null)", szPwd ? szPwd : "(null)");
    int ret = SFDiskOpenAsUser(szDrive, szUser, szPwd);
    if (ret != 0) LOG_ERROR(ret, "%s, %s, %s", szDrive, szUser ? szUser : "(null)", szPwd ? szPwd : "(null)"); else LOG_RET(ret);
    return ret;
}

int sf_diskClose(void) {
    LOG_BEGIN("");
    int ret = SFDiskClose();
    if (ret != 0) LOG_ERROR(ret, ""); else LOG_RET(ret);
    return ret;
}

int sf_diskSetPassword(const char *szNewPwd) {
    LOG_BEGIN("%s", szNewPwd ? szNewPwd : "(null)");
    int ret = SFDiskSetPassword(szNewPwd);
    if (ret != 0) LOG_ERROR(ret, "%s", szNewPwd ? szNewPwd : "(null)"); else LOG_RET(ret);
    return ret;
}

int sf_diskUpdateCDROM(const char *szDrive, const char *szISOFile, void *pCallBack, size_t pCustomData) {
    LOG_BEGIN("%s, %s, %p, %zu", szDrive, szISOFile, pCallBack, pCustomData);
    int ret = SFDiskUpdateCDROM(szDrive, szISOFile, pCallBack, pCustomData);
    if (ret != 0) LOG_ERROR(ret, "%s, %s, %p, %zu", szDrive, szISOFile, pCallBack, pCustomData); else LOG_RET(ret);
    return ret;
}

// int sf_diskUpdateCDROMWithFileHandle(const char *szDrive, size_t hISOFile, void *pCallBack, size_t pCustomData) {
//     LOG_BEGIN("%s, %zu, %p, %zu", szDrive, hISOFile, pCallBack, pCustomData);
//     int ret = SFDiskUpdateCDROMWithFileHandle(szDrive, hISOFile, pCallBack, pCustomData);
//     if (ret != 0) LOG_ERROR(ret, "%s, %zu, %p, %zu", szDrive, hISOFile, pCallBack, pCustomData); else LOG_RET(ret);
//     return ret;
// }

int sf_commonAreaReadBuffer(const char *szDrive, int64_t nOffset, uint8_t *p_buffer, uint32_t i_len, uint32_t* i_retlen) {
    LOG_BEGIN("%s, %lld, %p, %u, %p", szDrive, (long long)nOffset, p_buffer, i_len, i_retlen);
    if (p_buffer != NULL) {
        loglog_fmt("    buffer[%u]: \"%s\"", i_len, formatBufferPreview(p_buffer, i_len));
    }
    int ret = SFCommonAreaReadBuffer(szDrive, nOffset, p_buffer, i_len, i_retlen);
    if (ret != 0) LOG_ERROR(ret, "%s, %lld, %p, %u, %p", szDrive, (long long)nOffset, p_buffer, i_len, i_retlen); else LOG_RET(ret);
    return ret;
}

int sf_commonAreaWriteBuffer(const char *szDrive, int64_t nOffset, uint8_t *p_buffer, uint32_t i_len, uint32_t* i_retlen) {
    LOG_BEGIN("%s, %lld, %p, %u, %p", szDrive, (long long)nOffset, p_buffer, i_len, i_retlen);
    if (p_buffer != NULL) {
        loglog_fmt("    buffer[%u]: \"%s\"", i_len, formatBufferPreview(p_buffer, i_len));
    }
    int ret = SFCommonAreaWriteBuffer(szDrive, nOffset, p_buffer, i_len, i_retlen);
    if (ret != 0) LOG_ERROR(ret, "%s, %lld, %p, %u, %p", szDrive, (long long)nOffset, p_buffer, i_len, i_retlen); else LOG_RET(ret);
    return ret;
}

int sf_getCapacity(const char *szRootDir, int64_t *nTotalSize, int64_t *nFreeSize) {
    LOG_BEGIN("%s, %p, %p", szRootDir, nTotalSize, nFreeSize);
    int ret = SFGetCapacity(szRootDir, nTotalSize, nFreeSize);
    if (ret != 0) LOG_ERROR(ret, "%s, %p, %p", szRootDir, nTotalSize, nFreeSize); else LOG_RET(ret);
    return ret;
}

int sf_format(const char *szRootDir) {
    LOG_BEGIN("%s", szRootDir);
    int ret = SFFormat(szRootDir);
    if (ret != 0) LOG_ERROR(ret, "%s", szRootDir); else LOG_RET(ret);
    return ret;
}

int sf_newDir(const char *szDir, ...) {
    LOG_BEGIN("%s", szDir);
    int ret = SFNewDir(szDir);
    if (ret != 0) LOG_ERROR(ret, "%s", szDir); else LOG_RET(ret);
    return ret;
}

int sf_removeDir(const char *szDir, ...) {
    LOG_BEGIN("%s", szDir);
    int ret = SFRemoveDir(szDir);
    if (ret != 0) LOG_ERROR(ret, "%s", szDir); else LOG_RET(ret);
    return ret;
}

int sf_create(const char *szFileName, ...) {
    LOG_BEGIN("%s", szFileName);
    int fd = SFCreate(szFileName);
    if (fd == 0 || fd == -1) {
        int error = SFGetLastError();
        LOG_ERROR(fd, "error %d, file %s", error, szFileName); 
    } else {
        LOG_RET(fd);
    }
    return fd;
}

int sf_openReadOnly(const char *szFileName, ...) {
    LOG_BEGIN("%s", szFileName);
    int fd = SFOpenReadOnly(szFileName);
    if (fd == 0 || fd == -1) {
        int error = SFGetLastError();
        LOG_ERROR(fd, "error %d, file %s", error, szFileName); 
    } else {
        LOG_RET(fd);
    }
    return fd;
}

int sf_open(const char *szFileName, ...) {
    LOG_BEGIN("%s", szFileName);
    int fd = SFOpen(szFileName);
    if (fd == 0 || fd == -1) {
        int error = SFGetLastError();
        LOG_ERROR(fd, "error %d, file %s", error, szFileName); 
    } else {
        LOG_RET(fd);
    }
    return fd;
}

int sf_openW(const uint16_t *szFileName, ...) {
    LOG_BEGIN("%p", szFileName);
    int fd = SFOpenW(szFileName);
    if (fd == 0 || fd == -1) {
        int error = SFGetLastError();
        LOG_ERROR(fd, "error %d, file %p", error, szFileName); 
    } else {
        LOG_RET(fd);
    }
    return fd;
}

int sf_openAsDir(const char *szDirName, ...) {
    LOG_BEGIN("%s", szDirName);
    int fd = SFOpenAsDir(szDirName);
    if (fd == 0 || fd == -1) {
        int error = SFGetLastError();
        LOG_ERROR(fd, "error %d, file %s", error, szDirName); 
    } else {
        LOG_RET(fd);
    }
    return fd;
}

int sf_close(int fd) {
    LOG_BEGIN("%d", fd);
    
    // Dump accumulated read stats if this fd was being tracked
    if (read_stats.fd == fd && read_stats.call_count > 0) {
        dump_read_stats();
    }
    
    // Dump accumulated write stats if this fd was being tracked
    if (write_stats.fd == fd && write_stats.call_count > 0) {
        dump_write_stats();
    }
    
    int ret = SFClose(fd);
    if (ret != 0) LOG_ERROR(ret, "%d", fd); else LOG_RET(ret);
    return ret;
}

int sf_delete(const char *szFileName) {
    LOG_BEGIN("%s", szFileName);
    int ret = SFDelete(szFileName);
    if (ret != 0) LOG_ERROR(ret, "%s", szFileName); else LOG_RET(ret);
    return ret;
}

int sf_rename(const char *szOldName, const char *szNewName) {
    LOG_BEGIN("%s, %s", szOldName, szNewName);
    int ret = SFRename(szOldName, szNewName);
    if (ret != 0) LOG_ERROR(ret, "%s, %s", szOldName, szNewName); else LOG_RET(ret);
    return ret;
}

uint32_t sf_getAttr(int fd) {
    LOG_BEGIN2("%d", fd);
    uint32_t ret = SFGetAttr(fd);
    logdebug_fmt("    %s => %u (%s)", __func__, ret, getAttrFlagNames(ret));
    return ret;
}

uint32_t sf_getAttrEx(const char *szFileName) {
    LOG_BEGIN("%s", szFileName);
    uint32_t ret = SFGetAttrEx(szFileName);
    loginfo_fmt("    %s => %u (%s)", __func__, ret, getAttrFlagNames(ret));
    return ret;
}

size_t sf_seek(int fd, ssize_t i_pos, int nMode) {
    LOG_BEGIN("%d, %zd, %d", fd, i_pos, nMode);
    size_t ret = SFSeek(fd, i_pos, nMode);
    loginfo_fmt("    %s => %zu", __func__, ret);
    return ret;
}

uint32_t sf_seek32(int fd, int32_t i_pos, int nMode) {
    LOG_BEGIN("%d, %d, %d", fd, i_pos, nMode);
    uint32_t ret = SFSeek32(fd, i_pos, nMode);
    loginfo_fmt("    %s => %u", __func__, ret);
    return ret;
}

int64_t sf_seek64(int fd, int64_t i_pos, int nMode) {
    LOG_BEGIN("%d, %lld, %d", fd, (long long)i_pos, nMode);
    int64_t ret = SFSeek64(fd, i_pos, nMode);
    loginfo_fmt("    %s => %lld", __func__, (long long)ret);
    return ret;
}

uint32_t sf_read(int fd, uint8_t *p_buffer, uint32_t i_len) {
    // Check if this is a consecutive call (same fd, regardless of buffer pointer)
    bool is_consecutive = (read_stats.fd == fd);

    if (! is_consecutive)
        LOG_BEGIN("%d, %p, %u", fd, p_buffer, i_len);
    
    uint32_t ret = SFRead(fd, p_buffer, i_len);
    
    if (is_consecutive && ret > 0) {
        // Consecutive call with success: accumulate stats, don't log
        read_stats.total_read += ret;
        read_stats.call_count++;
    } else if (is_consecutive && ret == 0) {
        // Consecutive call but EOF: dump accumulated stats, then log EOF
        if (read_stats.call_count > 0) {
            dump_read_stats();
        }
        loginfo_fmt("    %s => %u", __func__, ret);
    } else {
        // Not consecutive (different fd): dump previous stats (if any) and start new tracking
        if (read_stats.call_count > 0) {
            dump_read_stats();
        }
        
        // Start new tracking
        if (ret > 0) {
            read_stats.fd = fd;
            read_stats.buffer = p_buffer;  // Store buffer for preview, but don't use for tracking
            read_stats.total_read = ret;
            read_stats.call_count = 1;
            if (p_buffer != NULL) {
                // Save first buffer preview
                uint32_t preview_len = (ret < 40) ? ret : 40;
                memcpy(read_stats.first_buffer_preview, p_buffer, preview_len);
                read_stats.first_read_size = ret;
            } else {
                read_stats.first_read_size = 0;
            }
            // Log first call
            if (p_buffer != NULL && ret > 0) {
                loginfo_fmt("    %s => %u, buffer[%u]: \"%s\"", __func__, ret, ret, formatBufferPreview(p_buffer, ret));
            } else {
                loginfo_fmt("    %s => %u", __func__, ret);
            }
        } else {
            // Failed read (ret == 0): log immediately and don't track
            loginfo_fmt("    %s => %u", __func__, ret);
        }
    }
    
    return ret;
}

// int sf_readv(int fd, const struct iovec *p_iovec, int i_blocks) {
//     LOG_BEGIN("%d, %p, %d", fd, p_iovec, i_blocks);
//     int ret = SFReadv(fd, p_iovec, i_blocks);
//     if (ret < 0) LOG_ERROR(ret, "%d, %p, %d", fd, p_iovec, i_blocks); else LOG_RET(ret);
//     return ret;
// }

uint32_t sf_write(int fd, const uint8_t *p_buffer, uint32_t i_len) {
    // Check if this is a consecutive call (same fd, regardless of buffer pointer)
    bool is_consecutive = (write_stats.fd == fd);

    if (! is_consecutive)
        LOG_BEGIN("%d, %p, %u", fd, p_buffer, i_len);
    
    uint32_t ret = SFWrite(fd, p_buffer, i_len);
    
    if (is_consecutive && ret > 0) {
        // Consecutive call with success: accumulate stats, don't log
        write_stats.total_written += ret;
        write_stats.call_count++;
    } else if (is_consecutive && ret == 0) {
        // Consecutive call but failed: dump accumulated stats, then log failure
        if (write_stats.call_count > 0) {
            dump_write_stats();
        }
        loginfo_fmt("    %s => %u", __func__, ret);
    } else {
        // Not consecutive (different fd): dump previous stats (if any) and start new tracking
        if (write_stats.call_count > 0) {
            dump_write_stats();
        }

        // Start new tracking
        if (ret > 0) {
            write_stats.fd = fd;
            write_stats.buffer = p_buffer;  // Store buffer for preview, but don't use for tracking
            write_stats.total_written = ret;
            write_stats.call_count = 1;
            if (p_buffer != NULL && ret > 0) {
                // Save first buffer preview
                uint32_t preview_len = (ret < 40) ? ret : 40;
                memcpy(write_stats.first_buffer_preview, p_buffer, preview_len);
                write_stats.first_write_size = ret;
            } else {
                write_stats.first_write_size = 0;
            }
            // Log first call
            if (p_buffer != NULL) {
                loglog_fmt("    buffer[%u]: \"%s\"", i_len, formatBufferPreview(p_buffer, i_len));
            }
            loginfo_fmt("    %fs => %u", __func__, ret);
        } else {
            // Failed write (ret == 0): log immediately and don't track
            if (p_buffer != NULL) {
                loglog_fmt("    buffer[%u]: \"%s\"", i_len, formatBufferPreview(p_buffer, i_len));
            }
            loginfo_fmt("    %s => %u", __func__, ret);
        }
    }
    
    return ret;
}

int64_t sf_getSize(int fd) {
    LOG_BEGIN("%d", fd);
    int64_t ret = SFGetSize(fd);
    loginfo_fmt("    %s => %lld", __func__, (long long)ret);
    return ret;
}

int sf_setSize(int fd, int64_t nSize) {
    LOG_BEGIN("%d, %lld", fd, (long long)nSize);
    int ret = SFSetSize(fd, nSize);
    if (ret != 0) LOG_ERROR(ret, "%d, %lld", fd, (long long)nSize); else LOG_RET(ret);
    return ret;
}

int sf_getTime(int fd, int64_t *nCreateTime, int64_t *nModifyTime, int64_t *nAccessTime) {
    LOG_BEGIN("%d, %p, %p, %p", fd, nCreateTime, nModifyTime, nAccessTime);
    int ret = SFGetTime(fd, nCreateTime, nModifyTime, nAccessTime);
    if (ret != 0) LOG_ERROR(ret, "%d, %p, %p, %p", fd, nCreateTime, nModifyTime, nAccessTime); else LOG_RET(ret);
    return ret;
}

int sf_setTime(int fd, int64_t *nCreateTime, int64_t *nModifyTime, int64_t *nAccessTime) {
    LOG_BEGIN("%d, %p, %p, %p", fd, nCreateTime, nModifyTime, nAccessTime);
    int ret = SFSetTime(fd, nCreateTime, nModifyTime, nAccessTime);
    if (ret != 0) LOG_ERROR(ret, "%d, %p, %p, %p", fd, nCreateTime, nModifyTime, nAccessTime); else LOG_RET(ret);
    return ret;
}

int sf_findDirFile(const char *path, const char *file, char *filename) {
    LOG_BEGIN("%s, %s, %p", path, file, filename);
    int ret = SFFindDirFile(path, file, filename);
    if (ret != 0) LOG_ERROR(ret, "%s, %s, %p", path, file, filename); else LOG_RET(ret);
    return ret;
}

int sf_setFileListSeparators(const char *szDirHead, const char *szFileHead, const char *szHeadNameSeparator, const char *szItemSeparator) {
    LOG_BEGIN("%s, %s, %s, %s", szDirHead, szFileHead, szHeadNameSeparator, szItemSeparator);
    int ret = SFSetFileListSeparators(szDirHead, szFileHead, szHeadNameSeparator, szItemSeparator);
    if (ret != 0) LOG_ERROR(ret, "%s, %s, %s, %s", szDirHead, szFileHead, szHeadNameSeparator, szItemSeparator); else LOG_RET(ret);
    return ret;
}

/**
 * return char count
 */
extern int SFGetFileList(const char *path, char *szList, unsigned int i_len);
extern int SFGetFileListW(const uint16_t *path, uint16_t *szList, unsigned int i_len);

int sf_getFileList(const char *path, char *szFileList, uint32_t i_len) {
    LOG_BEGIN("%s, %p, %p", path, szFileList, i_len);
    int32_t ret = SFGetFileList(path, szFileList, i_len);
    if (ret < 0) LOG_ERROR(ret, "%s, %p, %p", path, szFileList, i_len); else LOG_RET(ret);
    return ret;
}

int sf_getFileListW(const uint16_t *path, uint16_t *szFileList, uint32_t i_len) {
    LOG_BEGIN("%p, %p, %p", path, szFileList, i_len);
    int32_t ret = SFGetFileListW(path, szFileList, i_len);
    if (ret < 0) LOG_ERROR(ret, "%p, %p, %p", path, szFileList, i_len); else LOG_RET(ret);
    return ret;
}

// int32_t sf_getFileListEx(const char *path, char **szFileList, int32_t *nCount) {
//     LOG_BEGIN("%s, %p, %p", path, szFileList, nCount);
//     int32_t ret = SFGetFileListEx(path, szFileList, nCount);
//     if (ret < 0) LOG_ERROR(ret, "%s, %p, %p", path, szFileList, nCount); else LOG_RET(ret);
//     return ret;
// }

// int32_t sf_getFileListExW(const uint16_t *path, uint16_t **szFileList, int32_t *nCount) {
//     LOG_BEGIN("%p, %p, %p", path, szFileList, nCount);
//     int32_t ret = SFGetFileListExW(path, szFileList, nCount);
//     if (ret < 0) LOG_ERROR(ret, "%p, %p, %p", path, szFileList, nCount); else LOG_RET(ret);
//     return ret;
// }

int sf_logToTemp(const char *szLog) {
    LOG_BEGIN("%s", szLog);
    int ret = SFLogToTemp(szLog);
    if (ret != 0) LOG_ERROR(ret, "%s", szLog); else LOG_RET(ret);
    return ret;
}

int32_t sf_setLogFunc(void *pFunc) {
    LOG_BEGIN("%p", pFunc);
    int32_t ret = SFSetLogFunc(pFunc);
    if (ret != 0) LOG_ERROR(ret, "%p", pFunc); else LOG_RET(ret);
    return ret;
}

uint32_t sf_getLastError(void) {
    uint32_t ret = SFGetLastError();
    return ret;
}

