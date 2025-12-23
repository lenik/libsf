
projectdir_=$(dir $(PWD))
projectdir=$(projectdir_:/=)

update:
	@for c in ../sf-*.c; do \
        base=$${c##*/}; \
        name=$${base%.c}; \
        echo $$name; \
        echo "#!/bin/bash" > $$name; \
        echo "bindir=\$$(readlink -f \"\$${0%/*}\")" >> $$name; \
        echo "projectdir=\$$(readlink -f \"\$${bindir%/*}\")" >> $$name; \
        echo "LD_LIBRARY_PATH=$$LD_LIBRARY_PATH:\"\$$projectdir/lib/linux/x86_64\"" >> $$name; \
        echo "exec \"\$$projectdir/$$name\" \"\$$@\"" >> $$name; \
        chmod +x $$name; \
    done

test:
	@echo $(projectdir)

