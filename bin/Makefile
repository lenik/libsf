MKWRAPPER = ./mkwrapper

update:
	@echo "Creating wrapper scripts for command line tools..."
	@for c in ../src/sf-*.c ../test/test_*.c; do \
            base=$${c##*/}; \
            dir=$${c%/*}; \
            name=$${base%.c}; \
            if [ "$$name" != "sf-fsshellc" ] && [ "$$name" != "sf-api" ] && [ "$$name" != "sf-base" ]; then \
                echo $$name; \
                echo $(MKWRAPPER) $$name $${dir#../}/$$name; \
                $(MKWRAPPER) $$name $${dir#../}/$$name; \
            fi; \
        done
	@echo "Creating wrapper script for sf-fs..."
	@$(MKWRAPPER) sf-fs app/fuse/sf-fs
	@echo "Creating wrapper script for sf-gui..."
	@$(MKWRAPPER) sf-gui app/gui/sf-gui
	@echo "Creating wrapper script for sf-burner..."
	@$(MKWRAPPER) sf-burner app/burner/sf-burner

test:
	@echo $(projectdir)

