project(
  'OpenPID',
  'c',
  version : '0.1.0',
  license : 'MIT',
  default_options : ['warning_level=3', 'c_std=c99', 'default_library=shared'],
)

cc = meson.get_compiler('c')
math_dep = cc.find_library('m', required : false)

openpid_inc = include_directories('src')
openpid_lib = library(
  'OpenPID',
  'src/open_pid.c',
  include_directories : openpid_inc,
  c_args : ['-DOPENPID_SHARED', '-DBUILD_LIB_SHARED'],
  install : true,
)

openpid_dep = declare_dependency(
  include_directories : openpid_inc,
  link_with : openpid_lib,
  compile_args : ['-DOPENPID_SHARED'],
  dependencies : math_dep,
  version : meson.project_version(),
)

meson.override_dependency('OpenPID', openpid_dep)

if get_option('build_tests')
  executable('test_pid', 'tests/test_pid.c', dependencies : [openpid_dep], install : false)
endif

if get_option('build_examples')
  foreach example : [
    'basic',
    'adaptive_tunings',
    'light_regulator',
    'p_on_measurement',
    'rc',
    'rc_ladder_2nd_order',
    'rlc_2nd_order',
    'relay_output',
  ]
    executable(example, 'examples-gnuplot/' + example + '.c', dependencies : [openpid_dep], install : false)
  endforeach
endif

install_headers('src/open_pid.h', 'src/open_pid_version.h', subdir : 'OpenPID')
