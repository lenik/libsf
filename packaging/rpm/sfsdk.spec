# Version is injected by packaging/rpm/Makefile via `zfr version`.
# RPM Version cannot contain '-'; use `zfr version -r` (hyphens → '_').
# srcversion is the unsanitized Meson/git version and names the tarball.
%{!?version:%global version 0.0.0}
%{!?srcversion:%global srcversion %{version}}

Name:           sfsdk
Version:        %{version}
Release:        1%{?dist}
Summary:        SF Storage Device runtime library

License:        AGPL-3.0-or-later
URL:            https://github.com/lenik/libsf
Packager:       Lenik <sfsdk@bodz.net>
Source0:        %{name}-%{srcversion}.tar.xz

BuildRequires:  gcc
BuildRequires:  meson
BuildRequires:  ninja-build
BuildRequires:  pkg-config
BuildRequires:  valac
BuildRequires:  libbas-c-dev
BuildRequires:  libglib2.0-dev
BuildRequires:  libgtk-3-dev
BuildRequires:  libfuse3-dev
BuildRequires:  libmagic-dev
BuildRequires:  asciidoctor

%description
Shared library for interacting with SF (seczure) storage devices.
.

%prep
%setup -q -n %{name}-%{srcversion}

%build
meson setup build \
    --prefix=%{_prefix} \
    --bindir=%{_bindir} \
    --datadir=%{_datadir} \
    --mandir=%{_mandir} \
    --sysconfdir=%{_sysconfdir} \
    --localstatedir=%{_localstatedir} \
    --buildtype=plain
meson compile -C build

%install
meson install -C build --destdir=%{buildroot}

%files
%{_mandir}/man1/alias.1*
%{_mandir}/man1/car.1*
%{_mandir}/man1/cat.1*
%{_mandir}/man1/caw.1*
%{_mandir}/man1/cd.1*
%{_mandir}/man1/cdinfo.1*
%{_mandir}/man1/cp.1*
%{_mandir}/man1/df.1*
%{_mandir}/man1/du.1*
%{_mandir}/man1/echo.1*
%{_mandir}/man1/echoli.1*
%{_mandir}/man1/echoln.1*
%{_mandir}/man1/file.1*
%{_mandir}/man1/find.1*
%{_mandir}/man1/fix.1*
%{_mandir}/man1/format.1*
%{_mandir}/man1/hd.1*
%{_mandir}/man1/head.1*
%{_mandir}/man1/help.1*
%{_mandir}/man1/label.1*
%{_mandir}/man1/ls.1*
%{_mandir}/man1/man.1*
%{_mandir}/man1/mkdir.1*
%{_mandir}/man1/mktemp.1*
%{_mandir}/man1/mv.1*
%{_mandir}/man1/perf.1*
%{_mandir}/man1/printf.1*
%{_mandir}/man1/println.1*
%{_mandir}/man1/probe.1*
%{_mandir}/man1/pwd.1*
%{_mandir}/man1/rm.1*
%{_mandir}/man1/rmdir.1*
%{_mandir}/man1/sf-burn.1*
%{_mandir}/man1/sf-cmd.1*
%{_mandir}/man1/sf-du.1*
%{_mandir}/man1/sf-format.1*
%{_mandir}/man1/sf-ls.1*
%{_mandir}/man1/sf-pull.1*
%{_mandir}/man1/sf-push.1*
%{_mandir}/man1/sf-rsync.1*
%{_mandir}/man1/sf-tree.1*
%{_mandir}/man1/sn.1*
%{_mandir}/man1/sort.1*
%{_mandir}/man1/stat.1*
%{_mandir}/man1/status.1*
%{_mandir}/man1/strings.1*
%{_mandir}/man1/sysvar.1*
%{_mandir}/man1/tail.1*
%{_mandir}/man1/touch.1*
%{_mandir}/man1/tree.1*
%{_mandir}/man1/wc.1*
%{_includedir}/*
%{_datadir}/doc/sf/

%changelog
* Thu Aug 20 2026 Lenik <sfsdk@bodz.net>
- Align spec with debian/control (Meson, AGPL-3.0-or-later).
- Version comes from `zfr version`, the same method meson.build uses.
