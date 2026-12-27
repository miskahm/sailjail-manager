Name: sailjail-manager
Summary: Review SailJail permissions on Sailfish OS
Version: 0.1.0
Release: 2
License: Proprietary
Source0: %{name}-%{version}.tar.bz2
BuildRequires: cmake
BuildRequires: gcc-c++
BuildRequires: pkgconfig(sailfishapp)
BuildRequires: pkgconfig(Qt5DBus)
BuildRequires: pkgconfig(Qt5Quick)
BuildRequires: pkgconfig(Qt5Concurrent)
Requires: sailfishsilica-qt5

%description
Inspect per-user SailJail grants and review changes before applying them.

%prep
%setup -q

%build
%cmake
make %{?_smp_mflags}

%install
%cmake_install

%files
%{_bindir}/%{name}
%{_datadir}/applications/%{name}.desktop
%{_datadir}/icons/hicolor/*x*/apps/%{name}.png
%{_sysconfdir}/sailjail/permissions/%{name}.profile

%changelog
* Sun Dec 27 2026 SailJail Manager contributors - 0.1.0-2
- Add launcher icon sizes and sandbox access to permission queries.
