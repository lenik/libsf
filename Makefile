libsdir = $(shell for d in lib ../lib ../../lib .; do if test -d $$d; then echo $$d; break; fi; done)
libdir = $(libsdir)/linux/x86_64

includedir = $(shell for d in include ../include ../../include .; do if test -d $$d; then echo $$d; break; fi; done)

CC = gcc
CFLAGS = -Wall -g -L$(libdir) -D_FILE_OFFSET_BITS=64 -DFUSE_USE_VERSION=30 -I$(includedir)
VALAC = valac

# Common libraries for all targets
LIBS = -lfsshellc -ldl -lpthread

# GTK libraries
GTK_LIBS = $(shell pkg-config --cflags --libs gtk+-3.0)

# FUSE libraries
FUSE_LIBS = -lfuse

# Widget files
WIDGETS_VALA = widgets/DeviceBar.vala widgets/StorageTree.vala widgets/StorageFileList.vala \
               widgets/SimpleTextEditor.vala widgets/StorageInputStream.vala widgets/StorageOutputStream.vala

WIDGETS_C = widgets/DeviceBar.vala.c widgets/StorageTree.vala.c widgets/StorageFileList.vala.c \
            widgets/SimpleTextEditor.vala.c widgets/StorageInputStream.vala.c widgets/StorageOutputStream.vala.c

# All targets
TARGETS = sf-ls sf-tree sf-push sf-pull sf-format sf-burn sf-cmd sf-rsync \
	sf-fs sf-gui

# Default target
all: $(TARGETS)

debug:
	@echo libdir = $(libdir)
	@echo includedir = $(includedir)

# Command line tools
%: %.c logging.c sf-base.c sf-api.c sf-fsshellc.c
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS)

%.o: %.c
	$(CC) -fPIC -I$(includedir) $(CFLAGS) -c -o $@ $<

lib%.a: %.o
	ar rcs $@ $<

# Filesystem driver
sf-fs: sf-fs-main.c sf-fs.c logging.c sf-api.c sf-base.c sf-fsshellc.c
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS) $(FUSE_LIBS)

# GUI application (Modular Vala with GTK)
sf-gui: sf-gui.vala $(WIDGETS)
	valac -g \
            --pkg gtk+-3.0 \
            --pkg posix \
            --vapidir=. \
            -o $@ \
            sf-gui.vala \
            widgets/DeviceBar.vala \
            widgets/StorageTree.vala \
            widgets/StorageFileList.vala \
            widgets/SimpleTextEditor.vala \
            widgets/StorageInputStream.vala \
            widgets/StorageOutputStream.vala \
            logging.c \
            sf-base.c \
            sf-api.c \
            sf-fsshellc.c \
            $(addprefix -X ,$(LIBS)) -X -I$(includedir)

# Filesystem driver
fsshelldemo: fsshelldemo.c fsshell_c.c
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS)

# Clean target
clean:
	rm -f $(TARGETS) logging.o liblogging.a

.PHONY: all clean
