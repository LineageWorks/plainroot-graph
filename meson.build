project(
  'plainroot-graph',
  ['c', 'cpp'],
  version: '0.1.0',
  license: 'LGPL-3.0-or-later',
  license_files: ['LICENSE', 'COPYING'],
  meson_version: '>= 1.3.0',
  default_options: [
    'warning_level=3',
    'cpp_std=c++23',
    'default_library=shared',
  ],
)

graph_library = library(
  'plainroot-graph',
  'src/graph.cpp',
  'src/cartesian_layout.cpp',
  'src/polar_layout.cpp',
  'src/hit_test.cpp',
  include_directories: include_directories('include'),
  cpp_args: ['-DPLAINROOT_GRAPH_BUILD', '-fvisibility-inlines-hidden'],
  version: meson.project_version(),
  soversion: '0',
  gnu_symbol_visibility: 'hidden',
  install: true,
)

install_headers(
  'include/plainroot/graph/graph.h',
  'include/plainroot/graph/graph.hpp',
  subdir: 'plainroot/graph',
)

pkg = import('pkgconfig')
pkg.generate(
  graph_library,
  name: 'plainroot-graph',
  description: 'Renderer-neutral graph scales and coordinates for PlainrootDE',
  version: meson.project_version(),
  subdirs: '.',
)

graph_c_tests = executable(
  'plainroot-graph-c-tests',
  'tests/graph_c_test.c',
  dependencies: declare_dependency(
    link_with: graph_library,
    include_directories: include_directories('include'),
  ),
  build_by_default: get_option('build_tests'),
)
test('graph versioned C scale and coordinate API', graph_c_tests)

graph_cpp_tests = executable(
  'plainroot-graph-cpp-tests',
  'tests/graph_cpp_test.cpp',
  dependencies: declare_dependency(
    link_with: graph_library,
    include_directories: include_directories('include'),
  ),
  build_by_default: get_option('build_tests'),
)
test('graph idiomatic C++ scale and coordinate API', graph_cpp_tests)

graph_layout_tests = executable(
  'plainroot-graph-layout-tests',
  'tests/layout_test.c',
  dependencies: declare_dependency(
    link_with: graph_library,
    include_directories: include_directories('include'),
  ),
  build_by_default: get_option('build_tests'),
)
test('graph renderer-neutral layout, gaps, polar sectors, and hit testing',
     graph_layout_tests)

graph_layout_cpp_tests = executable(
  'plainroot-graph-layout-cpp-tests',
  'tests/layout_cpp_test.cpp',
  dependencies: declare_dependency(
    link_with: graph_library,
    include_directories: include_directories('include'),
  ),
  build_by_default: get_option('build_tests'),
)
test('graph C++ layout adapters and contract parity', graph_layout_cpp_tests)

graph_resource_limits_tests = executable(
  'plainroot-graph-resource-limits-tests',
  'tests/resource_limits_test.cpp',
  dependencies: declare_dependency(
    link_with: graph_library,
    include_directories: include_directories('include'),
  ),
  build_by_default: get_option('build_tests'),
)
test('graph sample and geometry resource limits', graph_resource_limits_tests)
