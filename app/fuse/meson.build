# FUSE filesystem build

# Find FUSE dependency

fuse_dep = dependency('fuse', required : false)
if not fuse_dep.found()
  fuse_dep = dependency('fuse', required : false)
endif

fuse3_dep = dependency('fuse3', required : false)
if not fuse3_dep.found()
  fuse3_dep = dependency('fuse', required : false)
endif

if fuse_dep.found()
  fuse_sources = files(
    'sf-fuse.c',
    'sf-fuse-impl.c'
  )

  sf_fuse = executable('sf-fuse',
    fuse_sources + common_sources + util_sources,
    include_directories : [inc_dirs, config_inc],
    c_args : common_cargs,
    link_args : common_link_args,
    dependencies : [fsshellc_dep, dl_dep, pthread_dep, fuse_dep],
    install : true
  )
else
  message('FUSE library not found - skipping sf-fuse build')
endif

if fuse3_dep.found()
  fuse_sources = files(
    'sf-fuse3.c',
    'sf-fuse3-impl.c'
  )

  sf_fuse = executable('sf-fuse3',
    fuse_sources + common_sources + util_sources,
    include_directories : [inc_dirs, config_inc],
    c_args : common_cargs,
    link_args : common_link_args,
    dependencies : [fsshellc_dep, dl_dep, pthread_dep, fuse3_dep],
    install : true
  )
else
  message('FUSE3 library not found - skipping sf-fuse3 build')
endif
