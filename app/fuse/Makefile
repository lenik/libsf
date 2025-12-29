# Include common settings
include ../../Makefile.inc

# FUSE filesystem target
TARGET = sf-fs

# Source files for sf-fs
SF_FS_SRCS = sf-fs-main.c sf-fs.c

# Default target
all: $(TARGET)

debug:
	@echo libdir = $(libdir)
	@echo includedir = $(includedir)
	@echo srcdir = $(srcdir)
	@echo PROJECT_ROOT = $(PROJECT_ROOT)

# Filesystem driver
$(TARGET): $(SF_FS_SRCS) $(COMMON_SRCS) $(srcdir)/util/string_list.c
	$(CC) $(CFLAGS) -DFUSE_USE_VERSION=30 -o $@ $^ $(LIBS) $(FUSE_LIBS)

# Clean target
clean:
	rm -f $(TARGET) *.o

.PHONY: all clean debug

