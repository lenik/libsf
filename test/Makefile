# Include common settings
include ../Makefile.inc

# Test targets
TARGETS = test_sf_base test_filelist test_args

# Default target
all: $(TARGETS)

debug:
	@echo libdir = $(libdir)
	@echo includedir = $(includedir)
	@echo srcdir = $(srcdir)
	@echo PROJECT_ROOT = $(PROJECT_ROOT)

# Test executables
test_sf_base: test_sf_base.c $(COMMON_SRCS) $(srcdir)/util/string_list.c
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS)

test_filelist: test_filelist.c $(COMMON_SRCS) $(srcdir)/util/string_list.c
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS)

test_args: test_args.c $(srcdir)/util/args.c $(srcdir)/util/string_list.c
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS)

# Clean target
clean:
	rm -f $(TARGETS) *.o

.PHONY: all clean debug
