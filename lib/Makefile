
#libdir=/usr/local/lib/
libdir=/usr/local/lib/x86_64-linux-gnu/

install:
	@for a in lib*; do \
		test $(libdir)/$$a -nt $$a || sudo cp -av $$a $(libdir); \
	done || true

uninstall:
	@for lib in lib*; do \
	    test -f $(libdir)/$$lib && sudo rm -v $(libdir)/$$lib; \
    done || true

