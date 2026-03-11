#include "file_type.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Detect file type from header bytes and filename
// Returns a newly allocated string describing the file type
// Caller must free the returned string
char* detect_file_type(const char* path, const uint8_t* header, size_t header_len) {
    if (path == NULL || header == NULL || header_len == 0) {
        char* result = malloc(32);
        strcpy(result, "unknown");
        return result;
    }
    
    // Get file extension
    const char* extension = "";
    const char* dot = strrchr(path, '.');
    if (dot != NULL && dot[1] != '\0') {
        extension = dot + 1;
    }
    
    // Check magic bytes (file signatures)
    if (header_len >= 4) {
        // PNG: 89 50 4E 47
        if (header[0] == 0x89 && header[1] == 0x50 && header[2] == 0x4E && header[3] == 0x47) {
            char* result = malloc(16);
            strcpy(result, "PNG image");
            return result;
        }
        // JPEG: FF D8 FF
        if (header[0] == 0xFF && header[1] == 0xD8 && header[2] == 0xFF) {
            char* result = malloc(16);
            strcpy(result, "JPEG image");
            return result;
        }
        // GIF: 47 49 46 38
        if (header[0] == 0x47 && header[1] == 0x49 && header[2] == 0x46 && header[3] == 0x38) {
            char* result = malloc(16);
            strcpy(result, "GIF image");
            return result;
        }
        // PDF: 25 50 44 46 (%PDF)
        if (header[0] == 0x25 && header[1] == 0x50 && header[2] == 0x44 && header[3] == 0x46) {
            char* result = malloc(16);
            strcpy(result, "PDF document");
            return result;
        }
        // ZIP: 50 4B 03 04 (PK..)
        if (header[0] == 0x50 && header[1] == 0x4B && header[2] == 0x03 && header[3] == 0x04) {
            char* result = malloc(16);
            strcpy(result, "ZIP archive");
            return result;
        }
        // ELF: 7F 45 4C 46
        if (header[0] == 0x7F && header[1] == 0x45 && header[2] == 0x4C && header[3] == 0x46) {
            char* result = malloc(20);
            strcpy(result, "ELF executable");
            return result;
        }
    }
    
    if (header_len >= 3) {
        // UTF-8 BOM: EF BB BF
        if (header[0] == 0xEF && header[1] == 0xBB && header[2] == 0xBF) {
            char* result = malloc(24);
            strcpy(result, "UTF-8 text (with BOM)");
            return result;
        }
    }
    
    if (header_len >= 2) {
        // UTF-16 LE BOM: FF FE
        if (header[0] == 0xFF && header[1] == 0xFE) {
            char* result = malloc(20);
            strcpy(result, "UTF-16 LE text");
            return result;
        }
        // UTF-16 BE BOM: FE FF
        if (header[0] == 0xFE && header[1] == 0xFF) {
            char* result = malloc(20);
            strcpy(result, "UTF-16 BE text");
            return result;
        }
    }
    
    // Check if it's text by looking for binary characters
    int is_text = 1;
    size_t check_len = (header_len < 256) ? header_len : 256;
    for (size_t i = 0; i < check_len; i++) {
        uint8_t c = header[i];
        if (c == 0 || (c < 32 && c != 9 && c != 10 && c != 13)) {
            is_text = 0;
            break;
        }
    }
    
    if (is_text) {
        // Try to detect text file type by extension
        char* result = malloc(64);
        if (strcasecmp(extension, "txt") == 0 || 
            strcasecmp(extension, "md") == 0 || 
            strcasecmp(extension, "readme") == 0) {
            strcpy(result, "ASCII text");
        } else if (strcasecmp(extension, "c") == 0 || strcasecmp(extension, "h") == 0) {
            strcpy(result, "C source code");
        } else if (strcasecmp(extension, "cpp") == 0 || 
                   strcasecmp(extension, "cc") == 0 || 
                   strcasecmp(extension, "hpp") == 0) {
            strcpy(result, "C++ source code");
        } else if (strcasecmp(extension, "py") == 0) {
            strcpy(result, "Python script");
        } else if (strcasecmp(extension, "sh") == 0 || strcasecmp(extension, "bash") == 0) {
            strcpy(result, "Shell script");
        } else if (strcasecmp(extension, "xml") == 0) {
            strcpy(result, "XML document");
        } else if (strcasecmp(extension, "html") == 0 || strcasecmp(extension, "htm") == 0) {
            strcpy(result, "HTML document");
        } else if (strcasecmp(extension, "json") == 0) {
            strcpy(result, "JSON data");
        } else {
            strcpy(result, "ASCII text");
        }
        return result;
    } else {
        // Binary file - try to detect by extension
        char* result = malloc(32);
        if (strcasecmp(extension, "exe") == 0 || strcasecmp(extension, "bin") == 0) {
            strcpy(result, "executable");
        } else if (strcasecmp(extension, "so") == 0 || strcasecmp(extension, "dll") == 0) {
            strcpy(result, "shared library");
        } else if (strcasecmp(extension, "mp3") == 0 || 
                   strcasecmp(extension, "wav") == 0 || 
                   strcasecmp(extension, "ogg") == 0) {
            strcpy(result, "audio");
        } else if (strcasecmp(extension, "mp4") == 0 || 
                   strcasecmp(extension, "avi") == 0 || 
                   strcasecmp(extension, "mkv") == 0) {
            strcpy(result, "video");
        } else {
            strcpy(result, "binary data");
        }
        return result;
    }
}

