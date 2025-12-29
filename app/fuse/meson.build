# FUSE filesystem build

fuse_sources = files(
  'sf-fs.c',
  'sf-fs-main.c'
)

sf_fuse = executable('sf-fuse',
  fuse_sources + common_sources + util_sources,
  include_directories : [inc_dirs, config_inc],
  c_args : common_cargs,
  link_args : common_link_args,
  dependencies : [fsshellc_dep, dl_dep, pthread_dep, fuse_dep],
  install : true
)
