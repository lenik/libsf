# Burner application build

# Find GTK+3 dependency
gtk3_dep = dependency('gtk+-3.0', required: false)

if gtk3_dep.found()
    # Vala sources
    burner_vala_sources = files('sf-burner.vala')

    # C sources
    burner_c_sources = files('sf-burner-callback.c')

    # Compile Vala to C
    burner_c_from_vala = custom_target(
        'sf-burner-c',
        input: burner_vala_sources,
        output: 'sf-burner.c',
        command: [
            find_program('valac'),
            '--pkg', 'gtk+-3.0',
            '--pkg', 'posix',
            '--disable-warnings',
            '-C',
            '--directory', '@OUTDIR@',
            '@INPUT@',
        ],
        install: false,
    )

    # Build burner executable
    executable(
        'sf-burner',
        burner_c_from_vala,
        burner_c_sources,
        '../../src/module.c',
        c_args: cflags
        + [
            '-DLOGGER_NAME=burner',
            '-Wno-unused-variable',
            '-Wno-unused-but-set-variable',
            '-Wno-unused-function',
            '-Wno-unused-label',
            '-Wno-discarded-qualifiers',
            '-Wno-incompatible-pointer-types',
            '-Wno-deprecated-declarations',
            # Keep -Wformat enabled for Debian hardening (-Werror=format-security).
        ],
        link_args: ldflags,
        dependencies: exe_deps + [gtk3_dep, sf_dep],
        install: true,
    )
else
    message('GTK+3.0 not found - skipping sf-burner build')
endif