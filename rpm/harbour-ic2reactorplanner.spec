Name:       harbour-ic2reactorplanner

Summary:    IC2 Reactor Planner
Version:    0.1
Release:    2
License:    MIT
URL:        https://example.org/
Source0:    %{name}-%{version}.tar.bz2
Requires:   sailfishsilica-qt5 >= 0.10.9
BuildRequires:  pkgconfig(sailfishapp) >= 1.0.2
BuildRequires:  pkgconfig(Qt5Core)
BuildRequires:  pkgconfig(Qt5Qml)
BuildRequires:  pkgconfig(Qt5Quick)
BuildRequires:  desktop-file-utils

%description
IC2 Reactor Planner for IC2 1.4.7+, IC2 Exp 1.6.4+, IC2 Classic 1.6.4+


%prep
%setup -q -n %{name}-%{version}

%build

%qmake5 

%make_build


%install
%qmake5_install

mkdir -p %{buildroot}%{_datadir}/%{name}
install -m 0644 LICENSE %{buildroot}%{_datadir}/%{name}/LICENSE
%{__strip} %{buildroot}%{_bindir}/%{name} 2>/dev/null || :

desktop-file-install --delete-original \
  --dir %{buildroot}%{_datadir}/applications \
  %{buildroot}%{_datadir}/applications/*.desktop

%files
%defattr(-,root,root,-)
%{_bindir}/%{name}
%{_datadir}/%{name}
%{_datadir}/applications/%{name}.desktop
%{_datadir}/icons/hicolor/*/apps/%{name}.png
