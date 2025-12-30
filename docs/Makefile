# Makefile for SF documentation
# 编译所有文档

.PHONY: all clean libsf sf-cmd sf-apps

all: libsf sf-cmd sf-apps

libsf:
	$(MAKE) -C libsf

sf-cmd:
	$(MAKE) -C sf-cmd

sf-apps:
	$(MAKE) -C sf-apps

clean:
	$(MAKE) -C libsf clean
	$(MAKE) -C sf-cmd clean
	$(MAKE) -C sf-apps clean

