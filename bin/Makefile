
projectdir_=$(dir $(PWD))
projectdir=$(projectdir_:/=)

update:
	@echo "Creating wrapper scripts for command line tools..."
	@for c in ../src/sf-*.c; do \
        base=$${c##*/}; \
        name=$${base%.c}; \
        if [ "$$name" != "sf-fsshellc" ] && [ "$$name" != "sf-api" ] && [ "$$name" != "sf-base" ]; then \
            echo $$name; \
            echo "#!/bin/bash" > $$name; \
            echo "bindir=\$$(readlink -f \"\$${0%/*}\")" >> $$name; \
            echo "projectdir=\$$(readlink -f \"\$${bindir%/*}\")" >> $$name; \
            echo "LD_LIBRARY_PATH=$$LD_LIBRARY_PATH:\"\$$projectdir/lib/linux/x86_64\"" >> $$name; \
            echo "exec \"\$$projectdir/src/$$name\" \"\$$@\"" >> $$name; \
            chmod +x $$name; \
        fi; \
    done
	@echo "Creating wrapper script for sf-fs..."
	@echo "#!/bin/bash" > sf-fs; \
        echo "bindir=\$$(readlink -f \"\$${0%/*}\")" >> sf-fs; \
        echo "projectdir=\$$(readlink -f \"\$${bindir%/*}\")" >> sf-fs; \
        echo "LD_LIBRARY_PATH=$$LD_LIBRARY_PATH:\"\$$projectdir/lib/linux/x86_64\"" >> sf-fs; \
        echo "exec \"\$$projectdir/app/fuse/sf-fs\" \"\$$@\"" >> sf-fs; \
        chmod +x sf-fs
	@echo "Creating wrapper script for sf-gui..."
	@echo "#!/bin/bash" > sf-gui; \
        echo "bindir=\$$(readlink -f \"\$${0%/*}\")" >> sf-gui; \
        echo "projectdir=\$$(readlink -f \"\$${bindir%/*}\")" >> sf-gui; \
        echo "LD_LIBRARY_PATH=$$LD_LIBRARY_PATH:\"\$$projectdir/lib/linux/x86_64\"" >> sf-gui; \
        echo "exec \"\$$projectdir/app/gui/sf-gui\" \"\$$@\"" >> sf-gui; \
        chmod +x sf-gui

test:
	@echo $(projectdir)

