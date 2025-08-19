
libdir=/usr/local/lib/x86_64-linux-gnu/

install:
	@sudo cp -v lib* $(libdir)

uninstall:
	@for lib in lib*; do test -f $(libdir)/$$lib && sudo rm -v $(libdir)/$$lib; done

