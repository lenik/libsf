# Root Makefile - builds all components
include Makefile.inc

.PHONY: all clean install

# Default target - build everything
all:
	@echo "Building command line tools..."
	$(MAKE) -C src all
	@echo "Building FUSE filesystem..."
	$(MAKE) -C app/fuse all
	@echo "Building GUI application..."
	$(MAKE) -C app/gui all
	@echo "Building tests..."
	$(MAKE) -C test all

# Clean all build artifacts
clean:
	$(MAKE) -C src clean
	$(MAKE) -C app/fuse clean
	$(MAKE) -C app/gui clean
	$(MAKE) -C test clean

# Debug - show all variables
debug:
	@echo "=== Root Makefile Debug ==="
	@echo PROJECT_ROOT = $(PROJECT_ROOT)
	@echo libdir = $(libdir)
	@echo includedir = $(includedir)
	@echo srcdir = $(srcdir)
	@echo ""
	@echo "=== src/Makefile ==="
	$(MAKE) -C src debug
	@echo ""
	@echo "=== app/fuse/Makefile ==="
	$(MAKE) -C app/fuse debug
	@echo ""
	@echo "=== app/gui/Makefile ==="
	$(MAKE) -C app/gui debug
	@echo ""
	@echo "=== test/Makefile ==="
	$(MAKE) -C test debug

