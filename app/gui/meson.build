# GUI application build

# Find GTK+3 dependency
gtk3_dep = dependency('gtk+-3.0', required: false)

if gtk3_dep.found()
    # Vala sources
    gui_vala_sources = files(
        'DeviceBar.vala',
        'RandomPlayer.vala',
        'SimpleTextEditor.vala',
        'StorageFileList.vala',
        'StorageInputStream.vala',
        'StorageOutputStream.vala',
        'StorageTree.vala',
        'sf-gui.vala',
    )

    # Wrapper functions for Vala bindings (logging macros can't be bound directly)
    gui_wrapper_sources = files('sf-gui-wrappers.c')

    # Build GUI executable directly with Vala
    executable(
        'sf-gui',
        gui_vala_sources,
        gui_wrapper_sources,
        c_sources,
        '../../src/module.c',
        vala_args: [
            '--pkg', 'gtk+-3.0',
            '--pkg', 'posix',
            '--disable-warnings',
            '--vapidir', meson.current_source_dir(),
        ],
        c_args: cflags
        + [
            '-DLOGGER_NAME=sf',
            '-Wno-unused-variable',
            '-Wno-unused-but-set-variable',
            '-Wno-unused-function',
            '-Wno-unused-label',
            '-Wno-discarded-qualifiers',
            '-Wno-incompatible-pointer-types',
            '-Wno-deprecated-declarations',
            '-Wno-format-truncation',
        ],
        link_args: ldflags,
        dependencies: exe_deps + [gtk3_dep, sf_dep],
        install: true,
    )
else
    message('GTK+3.0 not found - skipping sf-gui build')
endif