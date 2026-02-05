project('libsf', ['c', 'vala'],
  version : '1.0.0',
  license : 'GPL-3.0-or-later',
  default_options : [
    'warning_level=1',
    'c_std=c99',
  ]
)

# Configuration
conf_data = configuration_data()
conf_data.set_quoted('VERSION', meson.project_version())
conf_data.set_quoted('PACKAGE_NAME', meson.project_name())

# Get prefix from options
prefix = get_option('prefix')
bindir = get_option('bindir')
libdir = get_option('libdir')
includedir = get_option('includedir')
mandir = get_option('mandir')

conf_data.set_quoted('PREFIX', prefix)
conf_data.set_quoted('BINDIR', prefix / bindir)
conf_data.set_quoted('LIBDIR', prefix / libdir)
conf_data.set_quoted('INCLUDEDIR', prefix / includedir)
conf_data.set_quoted('MANDIR', prefix / mandir)
conf_data.set_quoted('SF_MANDIR', prefix / mandir / 'sf-cmd')

# Generate config.h
configure_file(
  output : 'config.h',
  configuration : conf_data
)

# Add config directory to include path
config_inc = include_directories('.')

# Dependencies
cc = meson.get_compiler('c')
dl_dep = cc.find_library('dl')
pthread_dep = dependency('threads')
magic_dep = cc.find_library('magic')
glib_dep = dependency('glib-2.0')

# Check for architecture-specific library directory
arch = host_machine.cpu_family()
if arch == 'x86_64'
  lib_arch_dir = 'lib/linux/x86_64'
elif arch == 'aarch64'
  lib_arch_dir = 'lib/linux/aarch64'
elif arch == 'loongarch64'
  lib_arch_dir = 'lib/linux/loongarch64'
else
  lib_arch_dir = 'lib/linux/' + arch
endif

# Find fsshellc library
fsshellc_lib_path = meson.current_source_dir() / lib_arch_dir
fsshellc_dep = cc.find_library('fsshellc', dirs : fsshellc_lib_path)

# Find fsshell library (provides SH functions like SHInit, SHGetDriveList, etc.)
fsshell_dep = cc.find_library('fsshell', dirs : fsshellc_lib_path)

# Common dependencies for executables that use fsshelllib.c
common_exec_deps = [fsshellc_dep, dl_dep, pthread_dep]
if fsshell_dep.found()
  common_exec_deps += [fsshell_dep]
endif

# Include directories
inc_dirs = include_directories('include')

# Common compile arguments
common_cargs = [
  '-D_FILE_OFFSET_BITS=64',
  '-D_GNU_SOURCE',
  '-Wno-format-truncation',
  '-Wa,--noexecstack'
]

# Common link arguments
common_link_args = [
  '-Wl,-z,noexecstack'
]

# Common source files
common_sources = files(
  'src/logger.c',
  'src/logging.c',
  'src/sf-api.c',
  'src/sf-base.c',
  'src/sf-fsshellc.c',
  'src/fsshell.c',
  'src/fsshellx.c',
  'src/file_type.c',
  'src/util/wstring_list.c',
  'src/util/wstring.c',
  'src/util/string_list.c',
  'src/util/fileent_list.c',
  'src/util/wfileent_list.c'
)

# Utility sources
util_sources = files(
  'src/util/prefix_map.c',
  'src/util/args.c',
  'src/util/opt_parser.c',
  'src/cli_parser.c'
)

# Command sources
cmd_sources = files(
  'src/cmd/cmd_ls.c',
  'src/cmd/cmd_cd.c',
  'src/cmd/cmd_mkdir.c',
  'src/cmd/cmd_rm.c',
  'src/cmd/cmd_rmdir.c',
  'src/cmd/cmd_mv.c',
  'src/cmd/cmd_cp.c',
  'src/cmd/cmd_cat.c',
  'src/cmd/cmd_echo.c',
  'src/cmd/cmd_printf.c',
  'src/cmd/cmd_println.c',
  'src/cmd/cmd_echoli.c',
  'src/cmd/cmd_echoln.c',
  'src/cmd/cmd_sort.c',
  'src/cmd/cmd_mktemp.c',
  'src/cmd/cmd_pwd.c',
  'src/cmd/cmd_format.c',
  'src/cmd/cmd_help.c',
  'src/cmd/cmd_label.c',
  'src/cmd/cmd_df.c',
  'src/cmd/cmd_tree.c',
  'src/cmd/cmd_du.c',
  'src/cmd/cmd_find.c',
  'src/cmd/cmd_alias.c',
  'src/cmd/cmd_touch.c',
  'src/cmd/cmd_status.c',
  'src/cmd/cmd_hd.c',
  'src/cmd/cmd_strings.c',
  'src/cmd/cmd_head.c',
  'src/cmd/cmd_tail.c',
  'src/cmd/completion.c',
  'src/cmd/cmd_sysvar.c',
  'src/cmd/cmd_file.c',
  'src/cmd/cmd_wc.c',
  'src/cmd/cmd_perf.c',
  'src/cmd/cmd_stat.c',
  'src/cmd/cmd_man.c',
  'src/cmd/cmd_sn.c',
  'src/cmd/cmd_cdinfo.c',
  'src/cmd/cmd_probe.c',
  'src/cmd/cmd_fix.c',
  'src/cmd/cmd_car.c',
  'src/cmd/cmd_caw.c',
  'src/cdrom.c'
)

# Build sf-cmd (main interactive command)
# sf-cmd needs libfsshell for SH functions (SHInit, SHGetDriveList, etc.)
sf_cmd_deps = common_exec_deps + [magic_dep, glib_dep]
sf_cmd = executable('sf-cmd',
  ['src/sf-cmd.c'] + util_sources + cmd_sources + common_sources,
  include_directories : [inc_dirs, config_inc],
  c_args : common_cargs,
  link_args : common_link_args,
  dependencies : sf_cmd_deps,
  install : true
)

# Common dependencies for executables that use fsshelllib.c
common_exec_deps = [fsshellc_dep, dl_dep, pthread_dep]
if fsshell_dep.found()
  common_exec_deps += [fsshell_dep]
endif

# Build other command line tools
sf_ls = executable('sf-ls',
  ['src/sf-ls.c'] + common_sources + util_sources,
  include_directories : [inc_dirs, config_inc],
  c_args : common_cargs,
  link_args : common_link_args,
  dependencies : common_exec_deps,
  install : true
)

sf_tree = executable('sf-tree',
  ['src/sf-tree.c'] + common_sources + util_sources,
  include_directories : [inc_dirs, config_inc],
  c_args : common_cargs,
  link_args : common_link_args,
  dependencies : common_exec_deps,
  install : true
)

sf_push = executable('sf-push',
  ['src/sf-push.c'] + common_sources + util_sources,
  include_directories : [inc_dirs, config_inc],
  c_args : common_cargs,
  link_args : common_link_args,
  dependencies : common_exec_deps,
  install : true
)

sf_pull = executable('sf-pull',
  ['src/sf-pull.c'] + common_sources + util_sources,
  include_directories : [inc_dirs, config_inc],
  c_args : common_cargs,
  link_args : common_link_args,
  dependencies : common_exec_deps,
  install : true
)

sf_format = executable('sf-format',
  ['src/sf-format.c'] + common_sources + util_sources,
  include_directories : [inc_dirs, config_inc],
  c_args : common_cargs,
  link_args : common_link_args,
  dependencies : common_exec_deps,
  install : true
)

sf_burn = executable('sf-burn',
  ['src/sf-burn.c'] + common_sources + util_sources,
  include_directories : [inc_dirs, config_inc],
  c_args : common_cargs,
  link_args : common_link_args,
  dependencies : common_exec_deps,
  install : true
)

sf_rsync = executable('sf-rsync',
  ['src/sf-rsync.c'] + common_sources + util_sources,
  include_directories : [inc_dirs, config_inc],
  c_args : common_cargs,
  link_args : common_link_args,
  dependencies : common_exec_deps,
  install : true
)

sf_du = executable('sf-du',
  ['src/sf-du.c'] + common_sources + util_sources,
  include_directories : [inc_dirs, config_inc],
  c_args : common_cargs,
  link_args : common_link_args,
  dependencies : common_exec_deps,
  install : true
)

# Install headers
install_headers(
  'include/sf-api.h',
  'include/sf-base.h',
  'include/sf-cmd.h',
  'include/fsshellc_lib.h',
  'include/logger.h',
  'include/logging-sf.h',
  'include/prefix_map.h',
  'include/args.h',
  'include/opt_parser.h',
  'include/cli_parser.h',
  'include/string_list.h',
  'include/wstring_list.h',
  'include/fileent_list.h',
  'include/wfileent_list.h',
  subdir : 'libsf'
)

# Install man pages - cmd-specific man pages are now in src/cmd/ directly
sf_cmd_mandir = mandir / 'sf-cmd'

# Install any .1 files from src/cmd/ as man pages
install_data(
  sources : [],  # Will be populated by glob if needed
  install_dir : sf_cmd_mandir
)

# Subdirectories
subdir('app')
subdir('test')
