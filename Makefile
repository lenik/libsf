all: demo fstree

demo: libfsshell.so fsshelldemo.c
	$(CC) -o fsshelldemo fsshelldemo.c -L. -lfsshell -ldl -lpthread

fstree: fstree.c
	$(CC) -o fstree fstree.c -L. -lfsshell -ldl -lpthread

clean:
	rm -f fsshelldemo fstree
