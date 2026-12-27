```bash
#!/bin/bash
set -e
cd "$(dirname "$(readlink -f "$0")")"

apt update

LIBC=$(dpkg-query -W -f='${Version}' libc6:amd64)
DBUS=$(dpkg-query -W -f='${Version}' libdbus-1-3:amd64)

apt install -y libdbus-1-dev="$DBUS" libgtk-3-dev g++ pkgconf

apt install -y --reinstall libc6-dev="$LIBC" libc-dev-bin="$LIBC" linux-libc-dev libstdc++-14-dev

mkdir -p ~/.fonts
wget -O ~/.fonts/AtkinsonHyperlegibleMono-Light.ttf https://github.com/googlefonts/atkinson-hyperlegible-next-mono/raw/refs/heads/main/fonts/ttf/AtkinsonHyperlegibleMono-Light.ttf
fc-cache -f

g++ -std=c++17 -O2 fullscreendigitalclockfortrixiepup64.cpp -o fullscreendigitalclockfortrixiepup64 $(pkg-config --cflags --libs gtk+-3.0)
exec ./fullscreendigitalclockfortrixiepup64```
