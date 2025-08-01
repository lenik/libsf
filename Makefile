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
TARGETS = sf-ls sf-tree sf-push sf-pull sf-format sf-burn sf-cmd sf-rsync \
	sf-fs sf-gui

# Default target
all: $(TARGETS)

# Command line tools
%: %.c logging.c
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS)

%.o: %.c
	$(CC) -fPIC -I. $(CFLAGS) -c -o $@ $<

lib%.a: %.o
	ar rcs $@ $<

# Filesystem driver
sf-fs: sf-fs-main.c sf-fs.c logging.c
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS) $(FUSE_LIBS)

# GUI application (Vala with GTK)
sf-gui: sf-gui.vala.o logging.o
	ld -o $@ $< -lfsshellc -ldl -lpthread `pkg-config --libs gtk+-3.0`

#%.vala.o: %.vala.c
#	$(CC) $(CFLAGS) -o $@ $<

%.vala.c: %.vala
	$(VALAC) --pkg gtk+-3.0 --pkg posix -C $<

# Clean target
clean:
	rm -f $(TARGETS) sf-gui.vala.c sf-gui.vala.o logging.o liblogging.a

.PHONY: all clean
