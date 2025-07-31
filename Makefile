CC = gcc
CFLAGS = -Wall -g -L. -D_FILE_OFFSET_BITS=64 -DFUSE_USE_VERSION=30
VALAC = valac

# Common libraries for all targets
LIBS = -lfsshellc -ldl -lpthread

# GTK libraries
GTK_LIBS = $(shell pkg-config --cflags --libs gtk+-3.0)

# FUSE libraries
FUSE_LIBS = -lfuse

# All targets
TARGETS = sf-ls sf-tree sf-push sf-pull sf-format sf-burn sf-fs sf-cmd sf-rsync

# Default target
all: $(TARGETS)

# Command line tools
sf-ls: sf-ls.c sf-utils.c
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS)

sf-tree: sf-tree.c sf-utils.c
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS)

sf-push: sf-push.c sf-utils.c
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS)

sf-pull: sf-pull.c sf-utils.c
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS)

sf-format: sf-format.c sf-utils.c
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS)

sf-burn: sf-burn.c sf-utils.c
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS)

sf-rsync: sf-rsync.c sf-utils.c
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS)

# Filesystem driver
sf-fs: sf-fs-main.c sf-fs.c sf-utils.c
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS) $(FUSE_LIBS)

# Command line interface
sf-cmd: sf-cmd.c sf-utils.c
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS)

# GUI application (Vala with GTK)
sf-gui: sf-gui.vala
	$(VALAC) --pkg gtk+-3.0 --pkg posix -o $@ $^

# Clean target
clean:
	rm -f $(TARGETS)

.PHONY: all clean