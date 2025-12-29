# Include common settings
include ../../Makefile.inc

# Vala compiler
VALAC = valac

# GTK libraries
GTK_LIBS = $(shell pkg-config --cflags --libs gtk+-3.0)

# Burner GUI application target
TARGET = sf-burner

# Default target
all: $(TARGET)

debug:
	@echo libdir = $(libdir)
	@echo includedir = $(includedir)
	@echo srcdir = $(srcdir)
	@echo PROJECT_ROOT = $(PROJECT_ROOT)
	@echo VALAC = $(VALAC)
	@echo GTK_LIBS = $(GTK_LIBS)

# Burner GUI application
sf-burner.c: sf-burner.vala
	$(VALAC) -g \
            --pkg gtk+-3.0 \
            --pkg posix \
            --vapidir=. \
            --disable-warnings \
            -C \
            --directory=. \
            sf-burner.vala

sf-burner: sf-burner.c sf-burner-callback.c
	$(CC) $(CFLAGS) -Wno-unused-variable -Wno-unused-but-set-variable \
            -Wno-unused-function -Wno-unused-label -Wno-discarded-qualifiers \
            -Wno-incompatible-pointer-types -Wno-deprecated-declarations \
            -Wno-format \
            $(shell pkg-config --cflags gtk+-3.0) \
            -o $@ \
            sf-burner.c \
            sf-burner-callback.c \
            $(COMMON_SRCS) $(srcdir)/util/string_list.c \
            $(LIBS) \
            $(shell pkg-config --libs gtk+-3.0 glib-2.0)

# Test target - run with testdrive directory
test: sf-burner
	./sf-burner --dir ../../testdrive

# Clean target
clean:
	rm -f $(TARGET) sf-burner.c *.o

.PHONY: all clean debug test

