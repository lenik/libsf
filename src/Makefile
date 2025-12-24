# Include common settings
include ../Makefile.inc

# All command line tool targets
TARGETS = sf-ls sf-tree sf-push sf-pull sf-format sf-burn sf-cmd sf-rsync

# Default target
all: $(TARGETS)

debug:
	@echo libdir = $(libdir)
	@echo includedir = $(includedir)
	@echo srcdir = $(srcdir)
	@echo PROJECT_ROOT = $(PROJECT_ROOT)

# Command line tools - build from .c files in this directory
%: %.c $(COMMON_SRCS)
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS)

%.o: %.c
	$(CC) -fPIC -I$(includedir) $(CFLAGS) -c -o $@ $<

lib%.a: %.o
	ar rcs $@ $<

# Legacy demo target
fsshelldemo: fsshelldemo.c fsshell_c.c
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS)

# Clean target
clean:
	rm -f $(TARGETS) *.o *.a

.PHONY: all clean debug
