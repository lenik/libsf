MKWRAPPER = ./mkwrapper

update:
	@echo "Creating wrapper scripts for command line tools..."
	@for c in ../src/sf-*.c \
				../test/test_*.c \
				../app/burner/sf-burner \
				../app/fuse/sf-fuse \
				../app/fuse/sf-fuse3 \
				../app/gui/sf-gui \
				; do \
            base=$${c##*/}; \
            name=$${base%.c}; \
            dir=$${c%/*}; \
			dir=$${dir#../}; \
			case "$${dir%%/*}" in \
				src) \
					builddir=build;; \
				*) \
					builddir=build/$${dir};; \
			esac; \
            if [ "$$name" != "sf-fsshellc" ] && [ "$$name" != "sf-api" ] && [ "$$name" != "sf-base" ]; then \
                echo $$name; \
                $(MKWRAPPER) $$name $${builddir}/$$name; \
            fi; \
        done

test:
	@echo $(projectdir)

