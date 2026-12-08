test_env = environment()
test_env.set('G_TEST_SRCDIR', meson.current_source_dir())
test_env.set('G_TEST_BUILDDIR', meson.current_build_dir())
test_env.set('GSETTINGS_BACKEND', 'memory')
test_env.set('GTK_A11Y', 'none')
test_env.set('NO_AT_BRIDGE', '1')

tests = [
  'address-entry',
]

foreach name : tests
  test_exe = executable(
    'test-' + name,
    'test-@0@.c'.format(name),
    dependencies: libgig_dep,
  )

  test(
    name,
    test_exe,
    env: test_env,
    protocol: 'tap',
    suite: 'gig',
  )
endforeach
