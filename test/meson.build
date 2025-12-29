# Test build file

test_sf_base = executable('test_sf_base',
  ['test_sf_base.c'] + common_sources,
  include_directories : [inc_dirs, config_inc],
  c_args : common_cargs,
  link_args : common_link_args,
  dependencies : [fsshellc_dep, dl_dep, pthread_dep],
  install : false
)

test_filelist = executable('test_filelist',
  ['test_filelist.c'] + common_sources,
  include_directories : [inc_dirs, config_inc],
  c_args : common_cargs,
  link_args : common_link_args,
  dependencies : [fsshellc_dep, dl_dep, pthread_dep],
  install : false
)

test_args = executable('test_args',
  ['test_args.c', '../src/util/args.c', '../src/util/string_list.c'],
  include_directories : [inc_dirs, config_inc],
  c_args : common_cargs,
  link_args : common_link_args,
  dependencies : [fsshellc_dep, dl_dep, pthread_dep],
  install : false
)

# Register tests
test('sf_base_test', test_sf_base)
test('filelist_test', test_filelist)
test('args_test', test_args)
