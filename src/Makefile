# Include common settings
include ../Makefile.inc

# All command line tool targets
TARGETS = sf-ls sf-tree sf-push sf-pull sf-format sf-burn sf-cmd sf-rsync sf-du

# Command source files for sf-cmd
CMD_SRCS = util/prefix_map.c util/string_list.c util/args.c \
           cmd/cmd_ls.c cmd/cmd_cd.c cmd/cmd_mkdir.c cmd/cmd_rm.c cmd/cmd_rmdir.c \
           cmd/cmd_mv.c cmd/cmd_cp.c cmd/cmd_cat.c cmd/cmd_echo.c cmd/cmd_printf.c cmd/cmd_println.c cmd/cmd_echoli.c cmd/cmd_echoln.c cmd/cmd_sort.c cmd/cmd_mktemp.c \
           cmd/cmd_pwd.c cmd/cmd_format.c \
           cmd/cmd_help.c cmd/cmd_df.c cmd/cmd_tree.c cmd/cmd_du.c cmd/cmd_find.c cmd/cmd_alias.c \
           cmd/cmd_touch.c cmd/cmd_status.c cmd/cmd_hd.c cmd/cmd_strings.c cmd/cmd_head.c cmd/cmd_tail.c cmd/completion.c cmd/cmd_sysvar.c cmd/cmd_file.c cmd/cmd_wc.c cmd/cmd_perf.c cmd/cmd_stat.c cmd/cmd_sn.c cmd/cmd_cdinfo.c cmd/cmd_man.c cdrom.c

# Default target
all: $(TARGETS)

debug:
	@echo libdir = $(libdir)
	@echo includedir = $(includedir)
	@echo srcdir = $(srcdir)
	@echo PROJECT_ROOT = $(PROJECT_ROOT)

# Special rule for sf-cmd (includes command modules)
sf-cmd: sf-cmd.c ../include/sf-cmd.h $(CMD_SRCS) $(COMMON_SRCS)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $^ $(LIBS) -lmagic

# Command line tools - build from .c files in this directory
%: %.c $(COMMON_SRCS) util/string_list.c
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $^ $(LIBS)

%.o: %.c
	$(CC) -fPIC -I$(includedir) $(CFLAGS) -c -o $@ $<

lib%.a: %.o
	ar rcs $@ $<

# Legacy demo target
fsshelldemo: fsshelldemo.c fsshell_c.c
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $^ $(LIBS)

# Clean target
clean:
	rm -f $(TARGETS) *.o *.a

.PHONY: all clean debug
