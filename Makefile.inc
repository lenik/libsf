# Common Makefile settings for all subdirectories
# This file should be included by Makefiles in subdirectories

# Detect project root (assumes this file is in project root)
# When included from subdirs, MAKEFILE_LIST contains the including Makefile path
# We need to find the directory containing this Makefile.inc
PROJECT_ROOT := $(shell dirname $(abspath $(lastword $(filter %Makefile.inc,$(MAKEFILE_LIST)))))
ifeq ($(PROJECT_ROOT),)
# Fallback: try to find project root by looking for this file
PROJECT_ROOT := $(shell pwd)
endif
# If still empty or just ".", use current working directory
ifeq ($(PROJECT_ROOT),.)
PROJECT_ROOT := $(shell pwd)
endif

# Find libs directory
libsdir = $(shell for d in $(PROJECT_ROOT)/lib $(PROJECT_ROOT)/../lib $(PROJECT_ROOT)/../../lib .; do if test -d $$d; then echo $$d; break; fi; done)

# Detect architecture
ARCH := $(shell uname -m)
# Normalize architecture names
ifeq ($(ARCH),amd64)
    ARCH := x86_64
endif
ifeq ($(ARCH),loong64)
    ARCH := loongarch64
endif
ifeq ($(ARCH),arm64)
    ARCH := aarch64
endif

# Set library directory based on architecture
libdir = $(libsdir)/linux/$(ARCH)

# Find include directory
includedir = $(shell for d in $(PROJECT_ROOT)/include $(PROJECT_ROOT)/../include $(PROJECT_ROOT)/../../include .; do if test -d $$d; then echo $$d; break; fi; done)

# Find src directory
srcdir = $(shell for d in $(PROJECT_ROOT)/src $(PROJECT_ROOT)/../src $(PROJECT_ROOT)/../../src .; do if test -d $$d; then echo $$d; break; fi; done)

# Compiler settings
CC = gcc
CFLAGS = -Wall -g -L$(libdir) -D_FILE_OFFSET_BITS=64 -I$(includedir) -Wno-format-truncation -Wa,--noexecstack
LDFLAGS = -Wl,-z,noexecstack

# Common libraries for all targets
LIBS = -lfsshellc -ldl -lpthread

# FUSE libraries
FUSE_LIBS = -lfuse

# Common source files
COMMON_SRCS = $(srcdir)/logging.c $(srcdir)/sf-api.c $(srcdir)/sf-base.c $(srcdir)/sf-fsshellc.c $(srcdir)/file_type.c $(srcdir)/util/wstring_list.c $(srcdir)/util/wstring.c $(srcdir)/util/fileent_list.c $(srcdir)/util/wfileent_list.c

# Export variables for use in subdirectories
export PROJECT_ROOT
export libsdir
export libdir
export includedir
export srcdir
export CC
export CFLAGS
export LDFLAGS
export LIBS
export FUSE_LIBS
export COMMON_SRCS

