Name: sailjail-manager
Summary: Review SailJail permissions on Sailfish OS
Version: 0.2.0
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
Requires: polkit
Requires: pulseaudio
Requires: dbus

%description
Inspect per-user SailJail grants and review changes before applying them.

%prep
%setup -q

%build
%cmake
make %{?_smp_mflags}

%install
%cmake_install
mkdir -p %{buildroot}/usr/lib/systemd/user/user-session.target.wants
ln -s ../%{name}-activity.service %{buildroot}/usr/lib/systemd/user/user-session.target.wants/

%files
/usr/libexec/%{name}-activity
/usr/lib/systemd/user/%{name}-activity.service
/usr/lib/systemd/user/user-session.target.wants/%{name}-activity.service
%{_datadir}/dbus-1/services/org.sailjailmanager.Activity.service
%{_bindir}/%{name}
/usr/libexec/sailjail-manager-editor
%{_datadir}/dbus-1/system-services/org.sailjailmanager.Editor.service
%{_datadir}/dbus-1/system.d/org.sailjailmanager.Editor.conf
%{_datadir}/polkit-1/actions/org.sailjailmanager.policy
%{_datadir}/applications/%{name}.desktop
%{_datadir}/icons/hicolor/*x*/apps/%{name}.png
%{_sysconfdir}/sailjail/permissions/%{name}.profile

%changelog
* Sun Dec 27 2026 SailJail Manager contributors - 0.2.0-2
- Add opt-in camera preview, TCP and open file observations and native cover actions.

* Sun Dec 27 2026 SailJail Manager contributors - 0.2.0-1
- Add opt-in stream and location request history with a live cover.

* Sun Dec 27 2026 SailJail Manager contributors - 0.1.0-9
- Offer native Silica undo before requesting permission changes.

* Sun Dec 27 2026 SailJail Manager contributors - 0.1.0-8
- Use native Silica browsing, search, menus, permission switches and page navigation.

* Sun Dec 27 2026 SailJail Manager contributors - 0.1.0-7
- Use the supported pkcheck detail flag and distinguish invocation errors.

* Sun Dec 27 2026 SailJail Manager contributors - 0.1.0-6
- Improve navigation, review labels, icon resolution and cover.

* Sun Dec 27 2026 SailJail Manager contributors - 0.1.0-5
- Preserve permission searches and distinguish unavailable sandbox data.

* Sun Dec 27 2026 SailJail Manager contributors - 0.1.0-4
- Browse applications by icon, permission and high-risk grants.

* Sun Dec 27 2026 SailJail Manager contributors - 0.1.0-3
- Require Polkit authorization for per-user grant changes.

* Sun Dec 27 2026 SailJail Manager contributors - 0.1.0-2
- Add launcher icon sizes and sandbox access to permission queries.
