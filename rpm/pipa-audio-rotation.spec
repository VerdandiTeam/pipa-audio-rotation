Name:       pipa-audio-rotation

Summary:    Xiaomi Pad 6 audio rotation service
Version:    2.0
Release:    1
License:    WTFPL
URL:        http://example.org/
Source0:    %{name}-%{version}.tar.bz2
BuildRequires:  pkgconfig(Qt5Core)
BuildRequires:  pkgconfig(Qt5Gui)
BuildRequires:  cmake
BuildRequires:  alsa-lib-devel

%description
%{Summary}: swaps the speaker channels to follow the screen
orientation using the aw88261 "Slot Select" controls (mainline kernel).

%prep
%setup -q -n %{name}-%{version}

%build
%cmake

%make_build

%install
%make_install

mkdir -p %{buildroot}/usr/lib/systemd/user/user-session.target.wants/
ln -s ../pipa-audio-rotation.service %{buildroot}/usr/lib/systemd/user/user-session.target.wants/

%files
%defattr(-,root,root,-)
%{_bindir}/%{name}
%{_prefix}/lib/systemd/user/pipa-audio-rotation.service
%{_prefix}/lib/systemd/user/user-session.target.wants/pipa-audio-rotation.service
