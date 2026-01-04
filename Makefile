all:
	meson setup build
	ninja -C build


clean:
	rm -fr build/

