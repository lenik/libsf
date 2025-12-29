# Include common settings
include ../../Makefile.inc

# Vala compiler
VALAC = valac

# GTK libraries
GTK_LIBS = $(shell pkg-config --cflags --libs gtk+-3.0)

# Widget files (for GUI)
WIDGETS_VALA = DeviceBar.vala StorageTree.vala StorageFileList.vala \
               SimpleTextEditor.vala StorageInputStream.vala StorageOutputStream.vala \
               RandomPlayer.vala

# GUI application target
TARGET = sf-gui

# Default target
all: $(TARGET)

debug:
	@echo libdir = $(libdir)
	@echo includedir = $(includedir)
	@echo srcdir = $(srcdir)
	@echo PROJECT_ROOT = $(PROJECT_ROOT)
	@echo VALAC = $(VALAC)
	@echo GTK_LIBS = $(GTK_LIBS)
	@echo WIDGETS_VALA = $(WIDGETS_VALA)

# GUI application (Modular Vala with GTK)
$(TARGET): sf-gui.vala $(WIDGETS_VALA)
	$(VALAC) -g \
            --pkg gtk+-3.0 \
            --pkg posix \
            --vapidir=. \
            --disable-warnings \
            -o $@ \
            sf-gui.vala \
            $(WIDGETS_VALA) \
            $(COMMON_SRCS) $(srcdir)/util/string_list.c \
            -X -L$(libdir) $(addprefix -X ,$(LIBS)) -X -I$(includedir) \
            -X -Wno-unused-variable -X -Wno-unused-but-set-variable \
            -X -Wno-unused-function -X -Wno-discarded-qualifiers \
            -X -Wno-incompatible-pointer-types -X -Wno-deprecated-declarations \
            -X -Wno-format -X -Wno-format-truncation

# Clean target
clean:
	rm -f $(TARGET) sf-gui.c *.o

.PHONY: all clean debug

