# arctosconsole.spec
# Build with: rpmbuild -ba arctosconsole.spec
# Source tarball: arctosconsole-<version>.tar.gz (see build-rpm.sh)

%define version      0.1.0

Name:           arctosconsole
Version:       %{version}
Sources:       %{name}-%{version}.tar.gz
Release:       1%{?distro}
Summary:       Yakuake-style drop-down terminal for Wayland
License:       GPLv3+
URL:           https://github.com/ArctosWebLabs/ArctosConsole
Description:   ArctosConsole is a drop-down terminal for Wayland desktops,
               modelled on Yakuake. It runs as a single-instance daemon and
               is toggled with 'arctosconsole toggle'. It supports tabs,
               splits, global hotkeys, and a settings drawer.

BuildRequires: cmake
BuildRequires: gcc-c++
BuildRequires: qt6-qtbase-devel
BuildRequires: qt6-qtquick-devel
BuildRequires: qt6-svg-devel
BuildRequires: qt6-qtwayland-devel
BuildRequires: libvterm-devel
BuildRequires: layer-shell-qt-devel

Requires:       qt6-qtbase
Requires:       qt6-qtquick
Requires:       qt6-svg
Requires:       qt6-qtwayland
Requires:       libvterm
Requires:       layer-shell-qt
Recommends:     zsh

%prep
%{?tar_install}
%setup

%build
cmake -B build -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_INSTALL_PREFIX=%{_prefix} \
      -DCPACK_GENERATOR="NONE"
cmake --build build -j%{mprec}

%install
cmake --install build --strip-all

%post
if -x /usr/bin/update-desktop-cache; then
  /usr/bin/update-desktop-cache
fi

%files
%{_bindir}/arctosconsole
%{_datadir}/applications/io.arctosweblabs.ArctosConsole.desktop
%{_datadir}/arctosconsole/fonts/*.ttf
%{_docdir}/arctosconsole/MesloLGS-NF-License.txt
%{_docdir}/arctosconsole/README.md

%clean
rm -rf %{_builddir}/%{name}-%{version}-%{release}
