project(
    'sfsdk',
    ['c', 'vala'],
    version: run_command(
        'sh',
        '-c', '''
        v=$(
            command -v zfr >/dev/null 2>&1 && zfr version 2>/dev/null || true
        )
        if [ -z "$v" ] && [ -f VERSION ]; then
            v=$(head -n1 VERSION | tr -d '\r')
            v=${v#v}
        fi
        if [ -z "$v" ]; then
            v="0.0.0" # FIXED TO 0.0.0, DO NOT MODIFY
        fi
        printf '%s' "$v"
        ''',
        check: false,
    ).stdout().strip(),
    license: 'AGPL-3.0-or-later',
    default_options: [
        'warning_level=1',
        'c_std=c99',
    ],
)
project_author = 'Lenik'
project_email = 'sfsdk@bodz.net'
project_year = 2026

asciidoctor = find_program('asciidoctor', required: true)

# Configuration
conf_data = configuration_data()
conf_data.set_quoted('VERSION', meson.project_version())
conf_data.set_quoted('PACKAGE_NAME', meson.project_name())

# Get prefix from options
prefix = get_option('prefix')
bindir = get_option('bindir')
libdir = get_option('libdir')
includedir = get_option('includedir')
datadir = prefix / get_option('datadir')
mandir = get_option('mandir')
localedir = prefix / get_option('localedir')
pkgdatadir = get_option('datadir') / meson.project_name()
pkgdocdir = datadir / 'doc' / meson.project_name()

conf_data.set_quoted('PREFIX', prefix)
conf_data.set_quoted('BINDIR', prefix / bindir)
conf_data.set_quoted('LIBDIR', prefix / libdir)
conf_data.set_quoted('INCLUDEDIR', prefix / includedir)
conf_data.set_quoted('MANDIR', prefix / mandir)
conf_data.set_quoted('SF_MANDIR', prefix / mandir / 'sf-cmd')
conf_data.set_quoted('LOCALEDIR', localedir)

# Generate config.h
configure_file(output: 'config.h', configuration: conf_data)

fs = import('fs')
cc = meson.get_compiler('c')

if fs.is_dir('subprojects/bas-c')
    subproject('bas-c') #, default_options: ['icu-config:icu_major=auto'])
endif

bas_c_dep = dependency('bas-c', required : true)
bas_args = ['-DLOGGER_NAME=' + meson.project_name(), '-DTEXT_DOMAIN=' + meson.project_name()]
c_args_bas = bas_args

bas_c_static_dep = dependency('bas-c-static', required : true)

dl_dep = dependency('dl', required : true)
glib_dep = dependency('glib-2.0', required : true)

magic_lib = cc.find_library('magic', required : true)
magic_static_lib = cc.find_library('magic', required : true, static : true)
magic_dep = declare_dependency(
    include_directories: [],
    dependencies: [magic_lib]
)
magic_static_dep = declare_dependency(
    include_directories: [],
    dependencies: [magic_static_lib]
)

pthread_dep = dependency('threads', required : true)

# SDK libraries - detect architecture and use appropriate library directory
target_cpu = build_machine.cpu_family()

# Map Meson CPU family to SDK directory names
arch_map = {
    'x86': 'x86',
    'x86_64': 'x86_64',
    'arm': 'arm/arm-linux-gnueabihf',
    'aarch64': 'arm64/aarch64-linux',
    'loongarch64': 'loongarch64',
    'mips64': 'mips64el',
    'mips': 'mipsel',
}

# Get architecture-specific SDK library directory
if arch_map.has_key(target_cpu)
    arch_dirname = arch_map[target_cpu]
else
    # Fallback: try to use target_cpu directly
    arch_dirname = target_cpu
endif

sdklibdir = meson.project_source_root() / 'lib' / 'linux' / arch_dirname

# install sdklibdir/* to libdir
install_subdir(
    sdklibdir,
    install_dir: libdir,
    strip_directory: true,
)

# Find fsshellc library
fsshellc_dep = cc.find_library('fsshellc', dirs: sdklibdir)

# Find fsshell library (provides SH functions like SHInit, SHGetDriveList, etc.)
fsshell_dep = cc.find_library('fsshell', dirs: sdklibdir)

# Common dependencies for executables that use fsshelllib.c
exe_deps = [
    bas_c_dep, 
    dl_dep, 
    fsshellc_dep, 
    magic_dep,
    pthread_dep, 
    ]
    
exe_static_deps = [
    bas_c_static_dep, 
    dl_dep, 
    fsshellc_dep, 
    magic_static_dep,
    pthread_dep, 
    ]

if fsshell_dep.found()
    exe_deps += [fsshell_dep]
endif

# Include directories
exe_inc = include_directories(
    'src',
    '.',
)

# Common compile arguments
cflags = [
    '-D_FILE_OFFSET_BITS=64',
    '-D_GNU_SOURCE',
    '-Wno-format-truncation',
    '-Wa,--noexecstack',
]

# Common link arguments
ldflags = ['-Wl,-z,noexecstack']

# Meson library() rejects git describe suffixes like -dirty.
lib_version = meson.project_version().split('-')[0]

c_args = cflags + ['-DLOGGER_NAME=sf']
c_sources = files(
    'src/file_type.c',
    'src/fsshell.c',
    'src/fsshellx.c',
    'src/sf-api.c',
    'src/sf-base.c',
    'src/sf-fsshellc.c',
)

libsf = library(
    'sf',
    c_sources,
    'src/module.c',
    dependencies: exe_deps,
    include_directories: exe_inc,
    c_args: c_args,
    version: lib_version,
    soversion: lib_version.split('.')[0],
    install: true,
    install_rpath: libdir,
    build_rpath: sdklibdir,
)

libsf_static = static_library(
    'sf',
    c_sources,
    'src/module.c',
    dependencies: exe_static_deps,
    include_directories: exe_inc,
    c_args: c_args,
    install: true,
    install_rpath: libdir,
    build_rpath: sdklibdir,
)

sf_dep = declare_dependency(
    link_with: libsf, 
    include_directories: exe_inc,
    dependencies: exe_deps,
)
sf_static_dep = declare_dependency(
    link_with: libsf_static, 
    include_directories: exe_inc,
    dependencies: exe_static_deps,
)

meson.override_dependency('sf', sf_dep)
meson.override_dependency('sf-static', sf_static_dep)

# ---- pkg-config ----
pkgconfig = import('pkgconfig')
pkgconfig.generate(
    libsf,
    name: 'sf',
    description: 'libsf',
    version: meson.project_version(),
    subdirs: 'sf',
    requires: ['bas-c', 'glib-2.0'],
)

# Static .pc: explicit .a path; chain bas-c-static.
pkgconfig.generate(
    name: 'sf-static',
    filebase: 'sf-static',
    description: 'libsf',
    version: meson.project_version(),
    subdirs: 'sf',
    install_dir: get_option('libdir') / 'pkgconfig',
    requires: ['bas-c-static', 'glib-2.0'],
    libraries: ['${sf_static_lib}'],
    variables: ['sf_static_lib=${libdir}/libsf.a'],
    uninstalled_variables: ['sf_static_lib=${prefix}/libsf.a'],
)

# ---- Applications (install to bindir) ----
# Auto-discover all app/*.c files and build each as a standalone program.
# Each app links with libsf and defines LOGGER_NAME to the program name.
app_find = run_command(
    'find',
    'app',
    '-maxdepth', '1',
    '-type', 'f',
    '-name', '*.c',
    check: false,
)
app_sources = []
if app_find.returncode() == 0 and app_find.stdout().strip() != ''
    app_sources = app_find.stdout().strip().split('\n')
endif

foreach app_src : app_sources
    app_name = fs.replace_suffix(app_src.split('/')[-1], '')

    app_sources = [app_src]
    app_deps = exe_deps + [sf_dep]

    if app_name == 'sf-cmd'
        app_sources += files('src/cdrom.c')
        # app_sources += files('app/cmd/*.c')
        find_cmd = run_command('find', 'app/cmd', '-name', '*.c', check: false)
        if find_cmd.returncode() == 0
            app_sources += find_cmd.stdout().strip().split('\n')
        endif
        app_deps += [magic_dep, glib_dep, fsshell_dep]
    endif

    stem=app_name.startswith('sf-') ? app_name.substring(3) : app_name
    executable(
        app_name,
        app_sources,
        'src/module.c',
        dependencies: app_deps,
        c_args: cflags + ['-DLOGGER_NAME=' + stem],
        install: true,
    )
endforeach

# ---- Bash completion (install to datadir/bash-completion/completions) ----
# Only ship completions for installed sf-* binaries (not sf-cmd builtins).
bash_completions_dir = get_option('datadir') / 'bash-completion' / 'completions'
find_bash = run_command(
    'find', 'app', 'completions', '-maxdepth', '1', '-name', 'sf-*.bash',
    check: false,
)
if find_bash.returncode() == 0
    foreach line : find_bash.stdout().strip().split('\n')
        if line == ''
            continue
        endif
        completion_name = fs.replace_suffix(line.split('/')[-1], '')
        install_data(
            line,
            rename: completion_name,
            install_dir: bash_completions_dir,
            install_mode: 'rw-r--r--',
        )
    endforeach
endif

# ---- Headers for libsf package (includedir/sf) ----
find_other_cmd = run_command(
    'find',
    'src',
    '-name', '*.h',
    '-o',
    '-name', '*.hpp',
    '-o',
    '-type', 'd',
    '-o',
    '-print',
    check: true,
)
other_files = find_other_cmd.stdout().strip().split('\n')

other_list = []
foreach f : other_files
    other_list += f.substring(4)
endforeach

install_subdir(
    'src',
    install_dir: get_option('includedir') / 'sf',
    exclude_files: other_list,
    strip_directory: true,
)

# Unit tests generator
# Find all *_test.c files and build them automatically using the 'includes' utility
# Similar to Makefile pattern rule: %_test: %_test.c
#   sources: %_test.c $(includes -e -c %_test.c)
#   cmdline: $(CC) $(CFLAGS) -o $@ $*_test.c `includes -c $*_test.c` -licuuc -licui18n

# List of all test source files (manually enumerated since Meson lacks fs module)
# This list is automatically generated from: find src -name '*_test.c' | sort
all_test_files = []

# Build each test using the 'includes' utility to get source dependencies
foreach test_rel_path : all_test_files
    test_c = 'src/' + test_rel_path

    # Extract test name (e.g., ByteBuffer_test from src/io/ByteBuffer_test.c)
    path_parts = test_rel_path.split('/')
    test_file = path_parts[path_parts.length() - 1]
    test_name = fs.replace_suffix(test_file, '')

    # Use 'includes' utility to get implementation dependencies
    # 'includes -e -c test.c' returns source files, one per line (not -I include paths)
    includes_result = run_command('includes', '-e', '-c', test_c, check: false)

    impl_deps = []
    if includes_result.returncode() == 0
        # Parse the output: each line is a .c/.c file path
        output = includes_result.stdout()
        lines = output.split('\n')
        foreach line : lines
            line = line.strip()
            # Keep non-empty lines that are .c/.c files
            if line.endswith('.c') or line.endswith('.c')
                impl_deps += line
            endif
        endforeach
    endif

    # Combine test file with implementation dependencies from 'includes'
    all_sources = [test_c] + impl_deps

    # Create the executable (LOGGER_NAME so program.h and logger.c work in tests)
    test_exe = executable(
        test_name,
        all_sources,
        'src/module.c',
        dependencies: exe_deps + [sf_dep],
        c_args: cflags + ['-DLOGGER_NAME=test'],
    )

    # Register the test with meson
    test(test_name, test_exe)
endforeach

# subdir('app')

run_target(
    'look',
    command: [
        'bash',
        '-euc', '''
            tmpdir=$(mktemp -d)
            DESTDIR=$tmpdir meson install -C "@BUILD_ROOT@"
            tree "$tmpdir"
            rm -fr "$tmpdir"
        ''',
    ],
)

install_data(
    [
        'LICENSE',
        'README.md',
        'README-zh_CN.md',
    ],
    install_dir: pkgdocdir,
)

puffs = [
    'alias',
    'car',
    'cat',
    'caw',
    'cd',
    'cdinfo',
    'cp',
    'df',
    'du',
    'echo',
    'echoli',
    'echoln',
    'file',
    'find',
    'fix',
    'format',
    'hd',
    'head',
    'help',
    'label',
    'ls',
    'man',
    'mkdir',
    'mktemp',
    'mv',
    'perf',
    'printf',
    'println',
    'probe',
    'pwd',
    'rm',
    'rmdir',
    'sf-burn',
    'sf-cmd',
    'sf-du',
    'sf-format',
    'sf-ls',
    'sf-pull',
    'sf-push',
    'sf-rsync',
    'sf-tree',
    'sn',
    'sort',
    'stat',
    'status',
    'strings',
    'sysvar',
    'tail',
    'touch',
    'tree',
    'wc',
]
foreach puff : puffs
  # sf-* tools install to the system man1 section; sf-cmd builtins go under
  # share/man/sf-cmd (see SF_MANDIR / app/cmd/cmd_man.c).
  man_install_dir = puff.startswith('sf-') ? (mandir / 'man1') : (mandir / 'sf-cmd')
  custom_target(
    puff + '-man',
    input: 'man' / (puff + '.adoc'),
    output: puff + '.1',
    command: [
      asciidoctor,
      '-b', 'manpage',
      '-a', 'project-version=' + meson.project_version(),
      '-a', 'project-year=@0@'.format(project_year),
      '-a', 'project-author=' + project_author,
      '-a', 'project-email=' + project_email,
      '-o', '@OUTPUT@',
      '@INPUT@',
    ],
    build_by_default: true,
    install: true,
    install_dir: man_install_dir,
  )
endforeach
