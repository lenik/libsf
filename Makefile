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
TARGETS = sf-ls sf-tree sf-push sf-pull sf-format sf-burn sf-fs sf-cmd sf-rsync sf-gui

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
sf-gui: sf-gui.vala sf-utils.c
	$(VALAC) --pkg gtk+-3.0 --pkg posix -C sf-gui.vala
	$(CC) -fPIC -I. $(CFLAGS) -c -o sf-utils.o sf-utils.c
	ar rcs libsfutils.a sf-utils.o
	$(CC) $(CFLAGS) -c -o sf-gui.vala.o sf-gui.vala.c `pkg-config --cflags gtk+-3.0`
	$(CC) $(CFLAGS) -o $@ sf-gui.vala.o -lfsshellc -lsfutils -ldl -lpthread `pkg-config --libs gtk+-3.0`

# Clean target
clean:
	rm -f $(TARGETS) sf-gui.vala.c sf-gui.vala.o sf-utils.o libsfutils.a

.PHONY: all clean