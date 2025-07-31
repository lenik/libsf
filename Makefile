CC = gcc
CFLAGS = -Wall -g -L.
VALAC = valac

# Common libraries for all targets
LIBS = -lfsshellc -ldl -lpthread

# GTK libraries
GTK_LIBS = $(shell pkg-config --cflags --libs gtk+-3.0)

# All targets
TARGETS = sf-ls sf-tree sf-copy sf-export sf-format sf-burn sf-fs sf-gui sf-rsync

# Default target
all: $(TARGETS)

# Command line tools
sf-ls: sf-ls.c sf-utils.c sf-utils.h
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS)

sf-tree: sf-tree.c sf-utils.c sf-utils.h
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS)

sf-copy: sf-copy.c sf-utils.c sf-utils.h
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS)

sf-export: sf-export.c sf-utils.c sf-utils.h
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS)

sf-format: sf-format.c sf-utils.c sf-utils.h
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS)

sf-burn: sf-burn.c sf-utils.c sf-utils.h
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS)

sf-rsync: sf-rsync.c sf-utils.c sf-utils.h
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS)

# Filesystem driver
sf-fs: sf-fs-main.c sf-fs.c sf-utils.c sf-utils.h
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS) -lfuse

# GUI application (Vala with GTK)
sf-gui: sf-gui.vala
	$(VALAC) --pkg gtk+-3.0 --pkg posix -o $@ $^

# Clean target
clean:
	rm -f $(TARGETS)

.PHONY: all clean