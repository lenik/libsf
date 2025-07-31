all: sf-tree sf-copy sf-ls sf-export sf-rsync sf-format sf-burn sf-gui sf-gui-gtk sf-gui-vala sf-fs

demo: fsshelldemo.c
	$(CC) -o fsshelldemo fsshelldemo.c fsshellc_lib.c -L. -lfsshellc -ldl -lpthread

sf-tree: sf-tree.c
	$(CC) -o sf-tree sf-tree.c -L. -lfsshellc -ldl -lpthread

sf-copy: sf-copy.c
	$(CC) -o sf-copy sf-copy.c -L. -lfsshellc -ldl -lpthread

sf-ls: sf-ls.c
	$(CC) -o sf-ls sf-ls.c -L. -lfsshellc -ldl -lpthread

sf-export: sf-export.c
	$(CC) -o sf-export sf-export.c -L. -lfsshellc -ldl -lpthread

sf-rsync: sf-rsync.c
	$(CC) -o sf-rsync sf-rsync.c -L. -lfsshellc -ldl -lpthread

sf-format: sf-format.c sf-utils.c
	$(CC) -o sf-format sf-format.c sf-utils.c -L. -lfsshellc -ldl -lpthread

sf-burn: sf-burn.c sf-utils.c
	$(CC) -o sf-burn sf-burn.c sf-utils.c -L. -lfsshellc -ldl -lpthread

sf-gui: sf-gui.c sf-utils.c
	$(CC) -o sf-gui sf-gui.c sf-utils.c -L. -lfsshellc -ldl -lpthread

sf-gui-gtk: sf-gui-gtk.c sf-utils.c
	$(CC) -o sf-gui-gtk sf-gui-gtk.c sf-utils.c -L. -lfsshellc -ldl -lpthread `pkg-config --cflags --libs gtk+-3.0`

sf-gui-vala: sf-gui.vala
	valac -o sf-gui-vala sf-gui.vala --pkg gtk+-3.0

sf-fs: sf-fs-main.c sf-fs.c sf-utils.c
	$(CC) -o sf-fs sf-fs-main.c sf-fs.c sf-utils.c -L. -lfsshellc -ldl -lpthread `pkg-config --cflags --libs fuse3`

clean:
	rm -f fsshelldemo sf-tree sf-copy sf-ls sf-export sf-rsync sf-format sf-burn sf-gui sf-gui-gtk sf-gui-vala sf-fs

init: sf-rsync
	./sf-rsync --delete ../../testdrive /