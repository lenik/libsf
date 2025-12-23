
srcdir = ../lib/linux/$(shell arch)
#libdir = /usr/local/lib/
libdir = /usr/lib/x86_64-linux-gnu/

install:
	@cd $(srcdir); for a in *.so; do \
		test $(libdir)/$$a -nt $$a || sudo cp -av $$a $(libdir); \
	done || true

uninstall:
	@cd $(srcdir); for lib in *; do \
	    test -f $(libdir)/$$lib && sudo rm -v $(libdir)/$$lib; \
	done || true

