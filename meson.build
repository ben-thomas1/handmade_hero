project('handmade_hero', 'cpp', 'c',
  meson_version : '>=1.3.0',
  default_options : [
    'cpp_std=c++26', # Use C++26.
    'warning_level=2', # Enable common and extra warnings.
    'werror=false', # Allow warnings without failing the build.
    'buildtype=debug', # Default to a debug build.
  ],
)

cpp_args = [
  '-fno-exceptions', # Disable C++ exception handling.
  '-fno-rtti', # Disable runtime type information.
]
link_args = []
target_options = []

if get_option('buildtype') == 'debug'
  cpp_args += [
    '-O0', # Disable optimization; -Og breaks raddebugger.
    '-g3', # Emit full debug information.
    '-gdwarf-5', # Use DWARF 5 debug information.

    '-Wcast-align', # Warn about casts increasing alignment requirements.
    '-Wconversion', # Warn about implicit value conversions.
    '-Wdouble-promotion', # Warn about implicit float-to-double promotion.
    '-Wformat=2', # Enable extra printf-style format checks.
    '-Wimplicit-fallthrough', # Warn about unmarked switch fallthrough.
    '-Wmissing-declarations', # Warn about missing prior declarations.
    '-Wmissing-prototypes', # Warn about missing function prototypes.
    '-Wnull-dereference', # Warn about detected null dereferences.
    '-Wpointer-arith', # Warn about nonstandard pointer arithmetic.
    '-Wsign-conversion', # Warn about implicit signedness changes.
    '-Wvla', # Warn about variable-length arrays.
    '-Wwrite-strings', # Warn about mutable pointers to string literals.

    '-fno-omit-frame-pointer', # Keep frame pointers for stack traces.
    '-fno-sanitize-recover=all', # Stop on the first sanitizer error.
    '-fsanitize-address-use-after-scope', # Detect access after local scope ends.
    '-fstack-protector-all', # Check every function for stack corruption.
    '-ftrivial-auto-var-init=pattern', # Fill uninitialized locals with a pattern.
  ]
elif get_option('buildtype') == 'release'
  cpp_args += [
    '-march=native', # Use instructions supported by this CPU.
    '-mtune=native', # Tune instruction scheduling for this CPU.
    '-ffast-math', # Allow relaxed floating-point optimizations.
    '-fomit-frame-pointer', # Free the frame-pointer register when possible.
    '-fno-stack-protector', # Disable stack-corruption checks.
  ]
  target_options += [
    'b_lto=true', # Enable link-time optimization.
    'b_ndebug=true', # Disable assert checks.
  ]

  if host_machine.system() == 'linux'
    cpp_args += [
      '-fcf-protection=full', # Enable x86 control-flow protection.
    ]
    link_args += [
      '-Wl,-z,relro', # Protect relocation data after loading.
      '-Wl,-z,now', # Resolve dynamic symbols at startup.
      '-Wl,-z,noexecstack', # Mark the stack as non-executable.
    ]
  elif host_machine.system() == 'darwin' and host_machine.cpu_family() == 'aarch64'
    cpp_args += [
      '-mbranch-protection=standard', # Enable ARM return and branch protection.
    ]
  endif

  if host_machine.system() == 'linux'
    cpp_args += [
      '-fveclib=libmvec', # Use libmvec for vectorized math calls.
    ]
    link_args += [
      '-fveclib=libmvec', # Use libmvec during link-time optimization.
      '-lmvec', # Link the vector math library.
    ]
  elif host_machine.system() == 'darwin'
    cpp_args += [
      '-fveclib=Accelerate', # Use Accelerate for vectorized math calls.
    ]
    link_args += [
      '-fveclib=Accelerate', # Use Accelerate during link-time optimization.
      '-framework', # Link the following Apple framework.
      'Accelerate', # Apple's optimized math framework.
    ]
  endif
endif

if host_machine.system() == 'linux' and meson.get_compiler('cpp').get_id() == 'clang'
  link_args += [
    '-fuse-ld=lld', # Use lld; avoids the LLVMgold plugin for LTO.
  ]
endif

if host_machine.system() == 'linux'
  wayland_scanner = find_program('wayland-scanner')
  xdg_shell_xml = dependency('wayland-protocols').get_variable(pkgconfig : 'pkgdatadir') / 'stable/xdg-shell/xdg-shell.xml'
  xdg_shell_header = custom_target('xdg-shell-header',
    input : xdg_shell_xml,
    output : 'xdg-shell-client-protocol.h',
    command : [wayland_scanner, 'client-header', '@INPUT@', '@OUTPUT@'],
  )
  xdg_shell_code = custom_target('xdg-shell-code',
    input : xdg_shell_xml,
    output : 'xdg-shell-protocol.c',
    command : [wayland_scanner, 'private-code', '@INPUT@', '@OUTPUT@'],
  )
  sources = files('src/handmade.cpp', 'src/file.cpp', 'src/linux/main.cpp', 'src/linux/wayland.cpp', 'src/linux/pipewire.cpp')
  sources += [xdg_shell_header, xdg_shell_code]
  deps = [
    dependency('wayland-client', include_type : 'system'),
    dependency('libpipewire-0.3', include_type : 'system'),
  ]
elif host_machine.system() == 'darwin'
  add_languages('objcpp', native : false)
  target_options += [
    'objcpp_std=c++26', # Use C++26 for Objective-C++.
  ]
  sources = files('src/handmade.cpp', 'src/file.cpp', 'src/macos/main.mm', 'src/macos/cocoa.mm', 'src/macos/coreaudio.cpp')
  deps = [dependency('appleframeworks', modules : ['Cocoa', 'QuartzCore', 'AudioToolbox'])]
else
  error('Unsupported platform: ' + host_machine.system())
endif

executable('handmade_hero', sources,
  include_directories : include_directories('src'),
  dependencies : deps,
  cpp_args : cpp_args,
  objcpp_args : cpp_args,
  link_args : link_args,
  override_options : target_options,
  install : true,
)
