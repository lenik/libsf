# FUSE filesystem build

# Find FUSE dependency

fuse_dep = dependency('fuse', required: false)
if not fuse_dep.found()
    fuse_dep = dependency('fuse', required: false)
endif

fuse3_dep = dependency('fuse3', required: false)
if not fuse3_dep.found()
    fuse3_dep = dependency('fuse3', required: false)
endif

if fuse_dep.found()
    fuse_sources = [
        'sf-fuse-impl.c', #
        'sf-fuse.c', #
        '../../src/module.c', #
    ]

    # build target in build/, not build/app/.
    executable(
        'sf-fuse',
        fuse_sources,
        c_args: cflags + ['-DLOGGER_NAME=fuse'],
        link_args: ldflags,
        dependencies: exe_deps + [fuse_dep, sf_dep],
        install: true,
    )
else
    message('FUSE library not found - skipping sf-fuse build')
endif

if fuse3_dep.found()
    fuse_sources = [
        'sf-fuse3-impl.c', #
        'sf-fuse3.c', #
        '../../src/module.c', #
    ]

    executable(
        'sf-fuse3',
        fuse_sources,
        c_args: cflags + ['-DLOGGER_NAME=fuse3'],
        link_args: ldflags,
        dependencies: exe_deps + [fuse3_dep, sf_dep],
        install: true,
    )
else
    message('FUSE3 library not found - skipping sf-fuse3 build')
endif