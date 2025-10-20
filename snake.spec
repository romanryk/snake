Name:           snake
Version:        1
Release:        alt2
Summary:        A simple Snake game
Group:          Games/Arcade

License:        GPLv3+
URL:            https://github.com/aeevs/MyGitProject/Lab3
Source0:        snake-1.tar

BuildRequires:  gcc-c++
BuildRequires:  ncurses-devel
Requires:       ncurses

%description
A simple Snake game implemented in C++.

%prep
%setup -q

%build
make %{?_smp_mflags}

%install
mkdir -p %{buildroot}/usr/bin
install -m 755 snake %{buildroot}/usr/bin/snake

%files
/usr/bin/snake

%changelog
* Sat Mar 01 2025 Alexey Evseev <aeevs.mail@ru> - 1-alt2
- Initial package.
