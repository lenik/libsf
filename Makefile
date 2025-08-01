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
TARGETS = sf-ls sf-tree sf-push sf-pull sf-format sf-cmd sf-rsync # fsshelldemo # sf-gui sf-bs sf-burn

# Default target
all: $(TARGETS)

# Command line tools
sf-ls: sf-ls.c logging.c
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS)

sf-tree: sf-tree.c logging.c
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS)

sf-push: sf-push.c logging.c
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS)

sf-pull: sf-pull.c logging.c
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS)

sf-format: sf-format.c logging.c
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS)

# sf-burn: sf-burn.c logging.c
# 	$(CC) $(CFLAGS) -o $@ $^ $(LIBS)

# sf-fs: sf-fs-main.c sf-fs.c logging.c
# 	$(CC) $(CFLAGS) -o $@ $^ $(LIBS) $(FUSE_LIBS)

sf-rsync: sf-rsync.c logging.c
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS)

# Command line interface
sf-cmd: sf-cmd.c logging.c
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS)

# fsshelldemo
# fsshelldemo: fsshelldemo.c
# 	$(CC) $(CFLAGS) -o $@ $^ $(LIBS)

# GUI application (Vala with GTK)
# sf-gui: sf-gui.vala logging.c
# 	$(VALAC) --pkg gtk+-3.0 --pkg posix -C sf-gui.vala
# 	$(CC) -fPIC -I. $(CFLAGS) -c -o logging.o logging.c
# 	ar rcs liblogging.a logging.o
# 	$(CC) $(CFLAGS) -c -o sf-gui.vala.o sf-gui.vala.c `pkg-config --cflags gtk+-3.0`
# 	$(CC) $(CFLAGS) -o $@ sf-gui.vala.o -lfsshellc -llogging -ldl -lpthread `pkg-config --libs gtk+-3.0`

# Clean target
clean:
	rm -f $(TARGETS) sf-gui.vala.c sf-gui.vala.o logging.o liblogging.a

.PHONY: all clean