# GUI application build

# Find GTK+3 dependency
gtk3_dep = dependency('gtk+-3.0', required : false)

if gtk3_dep.found()
  # Vala sources
  gui_vala_sources = files(
    'sf-gui.vala',
    'DeviceBar.vala',
    'StorageTree.vala',
    'StorageFileList.vala',
    'SimpleTextEditor.vala',
    'StorageInputStream.vala',
    'StorageOutputStream.vala',
    'RandomPlayer.vala'
  )
  
  # Wrapper functions for Vala bindings (logging macros can't be bound directly)
  gui_wrapper_sources = files('sf-gui-wrappers.c')
  
  # Build GUI executable directly with Vala
  sf_gui = executable('sf-gui',
    gui_vala_sources,
    gui_wrapper_sources,
    common_sources,
    util_sources,
    include_directories : [inc_dirs, config_inc],
    vala_args : [
      '--pkg', 'gtk+-3.0',
      '--pkg', 'posix',
      '--disable-warnings',
      '--vapidir', meson.current_source_dir()
    ],
    c_args : common_cargs + [
      '-Wno-unused-variable',
      '-Wno-unused-but-set-variable',
      '-Wno-unused-function',
      '-Wno-unused-label',
      '-Wno-discarded-qualifiers',
      '-Wno-incompatible-pointer-types',
      '-Wno-deprecated-declarations',
      '-Wno-format',
      '-Wno-format-truncation'
    ],
    link_args : common_link_args,
    dependencies : common_exec_deps + [gtk3_dep],
    install : true
  )
else
  message('GTK+3.0 not found - skipping sf-gui build')
endif
