# Include common settings
include ../../Makefile.inc

# FUSE filesystem targets
# Note: This Makefile builds sf-fuse3 by default
# For sf-fuse (FUSE 2.x), use meson build system

TARGET = sf-fuse3

# Source files for sf-fuse3
SF_FUSE3_SRCS = sf-fuse3.c sf-fuse3-impl.c

# Default target
all: $(TARGET)

debug:
	@echo libdir = $(libdir)
	@echo includedir = $(includedir)
	@echo srcdir = $(srcdir)
	@echo PROJECT_ROOT = $(PROJECT_ROOT)

# Filesystem driver (FUSE 3.x)
$(TARGET): $(SF_FUSE3_SRCS) $(COMMON_SRCS) $(srcdir)/util/string_list.c
	$(CC) $(CFLAGS) -DFUSE_USE_VERSION=30 -o $@ $^ $(LIBS) $(FUSE_LIBS)

# Clean target
clean:
	rm -f $(TARGET) *.o

.PHONY: all clean debug

