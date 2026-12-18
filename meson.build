project('atrium', 'c',
  version: '0.4.0',
  license: 'GPL-2.0-or-later',
  default_options: [
    'c_std=c11',
    'warning_level=2',
  ],
)

_version_conf = configuration_data()
_version_conf.set('VERSION', meson.project_version())
_version_h_tmp = configure_file(
  input: 'lib/version.h.in',
  output: 'version.h.tmp',
  configuration: _version_conf,
)
version_h = vcs_tag(
  command: ['git', 'rev-parse', '--short', 'HEAD'],
  input: _version_h_tmp,
  output: 'version.h',
  replace_string: '%VCS_TAG%',
  fallback: 'unknown',
)

add_project_arguments(
  '-D_GNU_SOURCE',
  '-Wcast-align',
  '-Werror=return-type',
  '-Wformat=2',
  '-Wmissing-prototypes',
  '-Wnull-dereference',
  '-Wshadow',
  '-Wstrict-prototypes',
  '-Wunused-parameter',
  '-Wvla',
  language: 'c',
)

# Build options

if get_option('dist') == 'unset'
  error('-Ddist is required. Choose one of: arch, debian, fedora')
endif
dist = get_option('dist')

if get_option('debug_logging')
  add_project_arguments('-DATRIUM_DEBUG', language: 'c')
endif

# Greeter install path: most distros follow the FHS convention /usr/libexec/,
# but Arch keeps internal helpers under lib/<pkg>/.
if dist == 'arch'
  greeter_install_dir = get_option('prefix') / 'lib' / 'atrium'
else
  greeter_install_dir = get_option('prefix') / get_option('libexecdir')
endif
add_project_arguments('-DATRIUM_GREETER_PATH="' + greeter_install_dir / 'atrium-gtk-greeter' + '"', language: 'c')

# Session wrapper: sourced before the session command is exec'd, so
# /etc/profile and ~/.profile are applied to the session environment.
session_wrapper_path = get_option('prefix') / get_option('datadir') / 'atrium' / 'session-wrapper'
add_project_arguments('-DATRIUM_SESSION_WRAPPER_PATH="' + session_wrapper_path + '"', language: 'c')

daemon_bin = get_option('prefix') / 'bin' / 'atrium'

# Dependencies

# Fall back onto libelogind for non-systemd setups.
dep_libsystemd = dependency('libsystemd', required: false)
if not dep_libsystemd.found()
  dep_libsystemd = dependency('libelogind')
endif
dep_libudev    = dependency('libudev')
dep_gtk4       = dependency('gtk4')
# Use find_library rather than dependency('pam') to avoid pkg-config pulling in
# unrelated transitive deps (e.g. pam.pc on Debian Testing requires audit.pc).
cc = meson.get_compiler('c')
dep_libpam     = cc.find_library('pam')

# Feature detection

# sd_journal_stream_fd is libsystemd-only.
have_sd_journal = cc.has_function('sd_journal_stream_fd', dependencies: dep_libsystemd)
if have_sd_journal
  add_project_arguments('-DHAVE_SD_JOURNAL=1', language: 'c')
endif

have_pam_start_confdir = cc.has_function('pam_start_confdir',dependencies: dep_libpam)
if have_pam_start_confdir
    add_project_arguments('-DHAVE_PAM_START_CONFDIR=1', language: 'c')
endif

# Third-party libraries

# inih INI parser. INI_MAX_LINE was raised to accommodate long exec strings.
inc_inih = include_directories('third_party/inih')
lib_inih = static_library('inih',
  'third_party/inih/ini.c',
  include_directories: inc_inih,
  c_args: ['-DINI_MAX_LINE=1024', '-DINI_ALLOW_MULTILINE=0'],
)
dep_inih = declare_dependency(
  link_with: lib_inih,
  include_directories: inc_inih
)

# Greeter CSS (compiled-in)

gnome = import('gnome')
greeter_resources = gnome.compile_resources(
  'greeter-resources',
  'greeter/greeter.gresource.xml',
  source_dir: 'greeter',
)

# Executables

executable('atrium',
  sources: [
    version_h,
    'daemon/core/bus.c',
    'daemon/core/drm.c',
    'daemon/core/main.c',
    'daemon/core/runner.c',
    'daemon/core/seat.c',
    'daemon/core/vt.c',
    'daemon/policy/config.c',
    'daemon/policy/policy.c',
    'daemon/session/auth.c',
    'daemon/session/compositor.c',
    'daemon/session/exec.c',
    'daemon/session/greeter.c',
    'daemon/session/lock.c',
    'daemon/session/session_runner.c',
    'daemon/session/sessions.c',
    'daemon/session/xdg_env.c',
    'lib/conf_helpers.c',
    'lib/ipc.c',
    'lib/log.c',
    'lib/proc.c',
  ],
  dependencies: [
    dep_inih,
    dep_libpam,
    dep_libsystemd,
    dep_libudev,
  ],
  install: true,
  install_tag: 'daemon',
)

executable('atrium-txt-greeter',
  sources: [
    'greeter/main-txt.c',
    'lib/ipc.c',
    'lib/log.c',
  ],
  dependencies: [
  ],
  install: true,
  install_dir: greeter_install_dir,
  install_tag: 'greeter',
)

executable('atrium-gtk-greeter',
  sources: [
    greeter_resources,
    'greeter/config.c',
    'greeter/glass.c',
    'greeter/ipc.c',
    'greeter/main-gtk.c',
    'greeter/theme.c',
    'greeter/ui-gtk.c',
    'greeter/users.c',
    'lib/conf_helpers.c',
    'lib/ipc.c',
    'lib/log.c',
  ],
  dependencies: [
    dep_gtk4,
    dep_inih,
  ],
  install: true,
  install_dir: greeter_install_dir,
  install_tag: 'greeter',
)

# Tools (not installed)

executable('atrium-auth-test',
  sources: [
    'daemon/session/auth.c',
    'lib/log.c',
    'tools/auth-test.c',
  ],
  dependencies: [
    dep_libpam,
  ],
  install: false,
)

executable('atrium-start-session',
  sources: [
    'daemon/core/bus.c',
    'daemon/core/vt.c',
    'daemon/policy/config.c',
    'daemon/session/auth.c',
    'daemon/session/compositor.c',
    'daemon/session/exec.c',
    'daemon/session/greeter.c',
    'daemon/session/lock.c',
    'daemon/session/session_runner.c',
    'daemon/session/sessions.c',
    'daemon/session/xdg_env.c',
    'lib/conf_helpers.c',
    'lib/ipc.c',
    'lib/log.c',
    'lib/proc.c',
    'tools/start-session.c',
  ],
  dependencies: [
    dep_inih,
    dep_libpam,
    dep_libsystemd,
  ],
  install: false,
)

executable('atrium-list-sessions',
  sources: [
    'daemon/session/sessions.c',
    'daemon/session/xdg_env.c',
    'lib/log.c',
    'tools/list-sessions.c',
  ],
  dependencies: [
    dep_inih,
  ],
  install: false,
)

executable('atrium-fake-compositor',
  sources: [
    'tools/fake-compositor.c',
  ],
  dependencies: [
  ],
  install: false,
)

executable('atrium-env-dump',
  sources: [
    'tools/env-dump.c',
  ],
  install: false,
)

executable('atrium-conf-helpers-test',
  sources: [
    'lib/conf_helpers.c',
    'lib/log.c',
    'tools/conf-helpers-test.c',
  ],
  install: false,
)

executable('atrium-config-test',
  sources: [
    'daemon/policy/config.c',
    'lib/conf_helpers.c',
    'lib/log.c',
    'tools/config-test.c',
  ],
  dependencies: [
    dep_inih,
  ],
  install: false,
)

executable('atrium-greeter-config-test',
  sources: [
    'greeter/config.c',
    'lib/conf_helpers.c',
    'lib/log.c',
    'tools/greeter-config-test.c',
  ],
  dependencies: [
    dep_inih,
  ],
  install: false,
)

executable('atrium-fake-greeter',
  sources: [
    'lib/ipc.c',
    'lib/log.c',
    'tools/fake-greeter.c',
  ],
  dependencies: [
  ],
  install: false,
)

executable('atrium-ipc-test',
  sources: [
    'lib/ipc.c',
    'lib/log.c',
    'tools/ipc-test.c',
  ],
  dependencies: [
  ],
  install: false,
)

executable('atrium-ipc-msg-test',
  sources: [
    'lib/ipc.c',
    'lib/log.c',
    'tools/ipc-msg-test.c',
  ],
  dependencies: [
  ],
  install: false,
)

executable('atrium-greeter-test',
  sources: [
    'lib/ipc.c',
    'lib/log.c',
    'lib/proc.c',
    'tools/greeter-test.c',
  ],
  dependencies: [
  ],
  install: false,
)

executable('atrium-drm-test',
  sources: [
    'daemon/core/bus.c',
    'daemon/core/drm.c',
    'daemon/core/seat.c',
    'lib/log.c',
    'tools/drm-test.c',
  ],
  dependencies: [
    dep_libsystemd,
    dep_libudev,
  ],
  install: false,
)

executable('atrium-version-test',
  sources: [
    version_h,
    'tools/version-test.c',
  ],
  install: false,
)

# Data

configure_file(
  input:         'data/atrium.service.in',
  output:        'atrium.service',
  configuration: {'daemon_bin': daemon_bin},
  install:       true,
  install_dir:   '/usr/lib/systemd/system',
  install_tag:   'daemon',
)

install_data(
  'data/pam.d/atrium.' + dist,
  rename: 'atrium',
  install_dir: '/etc/pam.d',
  install_tag: 'daemon',
)

configure_file(
  input: 'data/atrium.conf.in',
  output: 'atrium.conf',
  configuration: {
    'greeter_dir': greeter_install_dir,
    'session_wrapper': session_wrapper_path,
  },
  install: true,
  install_dir: '/etc',
)

install_data(
  'data/atrium-greeter.conf',
  install_dir: '/etc',
  install_tag: 'greeter',
)

# Read, not executed directly - the daemon runs this as "sh <path> <command>".
install_data(
  'data/session-wrapper',
  install_dir: get_option('datadir') / 'atrium',
  install_tag: 'daemon',
)

install_data(
  'data/themes/catppuccin-latte.css',
  'data/themes/catppuccin-mocha.css',
  'data/themes/example.css',
  'data/themes/ghibli.css',
  'data/themes/hacker.css',
  'data/themes/high-contrast.css',
  'data/themes/prism.css',
  'data/themes/solarized-dark.css',
  'data/themes/solarized-light.css',
  'data/themes/tokyo-night.css',
  'data/themes/tron.css',
  install_dir: get_option('prefix') / 'share' / 'atrium' / 'themes',
  install_tag: 'greeter',
)

# Create the atriumdm system user and home directory. These hooks are run by
# the package manager on supported distros.
install_data(
  'data/sysusers.d/atrium.conf',
  install_dir: '/usr/lib/sysusers.d',
  install_tag: 'daemon',
)
install_data(
  'data/tmpfiles.d/atrium.conf',
  install_dir: '/usr/lib/tmpfiles.d',
  install_tag: 'daemon',
)

# For source installs, create the atriumdm user and home directory directly.
systemd_sysusers = find_program('systemd-sysusers', required: false)
if systemd_sysusers.found()
  meson.add_install_script(systemd_sysusers, '/usr/lib/sysusers.d/atrium.conf',
    skip_if_destdir: true)
else
  atriumdm_user = run_command('id', '-u', 'atriumdm', check: false)
  if atriumdm_user.returncode() != 0
    warning('systemd-sysusers not found and the atriumdm user does not exist. Create the atriumdm system user manually (for example: useradd --system --home-dir /var/lib/atrium --create-home --shell /usr/sbin/nologin atriumdm).')
  endif
endif
systemd_tmpfiles = find_program('systemd-tmpfiles', required: false)
if systemd_tmpfiles.found()
  meson.add_install_script(systemd_tmpfiles, '--create', '/usr/lib/tmpfiles.d/atrium.conf',
    skip_if_destdir: true)
else
  atrium_home_dir = run_command('test', '-d', '/var/lib/atrium', check: false)
  if atrium_home_dir.returncode() != 0
    warning('systemd-tmpfiles not found and /var/lib/atrium does not exist. Create it manually with owner atriumdm:atriumdm and mode 0700 (for example: install -d -o atriumdm -g atriumdm -m 0700 /var/lib/atrium).')
  endif
endif

# SELinux setup (Fedora only). Must run after the tmpfiles script above so
# /var/lib/atrium exists when the setup script relabels it.
if dist == 'fedora'
  configure_file(
    input:         'data/selinux/atrium.fc.in',
    output:        'atrium.fc',
    configuration: {'daemon_bin': daemon_bin},
    install:       true,
    install_dir:   get_option('datadir') / 'atrium' / 'selinux',
    install_tag:   'daemon',
  )
  install_data(
    'data/selinux/atrium-local.te',
    install_dir: get_option('datadir') / 'atrium' / 'selinux',
    install_tag: 'daemon',
  )
  meson.add_install_script('tools/selinux-setup-fedora.sh', daemon_bin,
    skip_if_destdir: true)
endif
