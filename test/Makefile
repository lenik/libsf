# Include common settings
include ../Makefile.inc

# Test targets
TARGETS = test_sf_base

# Default target
all: $(TARGETS)

debug:
	@echo libdir = $(libdir)
	@echo includedir = $(includedir)
	@echo srcdir = $(srcdir)
	@echo PROJECT_ROOT = $(PROJECT_ROOT)

# Test executables
test_sf_base: test_sf_base.c $(COMMON_SRCS)
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS)

# Clean target
clean:
	rm -f $(TARGETS) *.o

.PHONY: all clean debug
