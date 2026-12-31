```bash
apt update &&
apt install -y --no-remove libc6 libc-bin libc-dev-bin libc6-dev linux-libc-dev &&
apt install -y --no-remove libdbus-1-dev="$(dpkg-query -W -f='${Version}' libdbus-1-3:amd64)" libgtk-3-dev g++ pkgconf &&
apt install -y --no-remove --reinstall libc6-dev libc-dev-bin linux-libc-dev libstdc++-14-dev &&
mkdir -p ~/.fonts &&
wget -O ~/.fonts/AtkinsonHyperlegibleMono-Light.ttf https://github.com/googlefonts/atkinson-hyperlegible-next-mono/raw/refs/heads/main/fonts/ttf/AtkinsonHyperlegibleMono-Light.ttf &&
fc-cache -f &&
g++ -std=c++17 -O2 fullscreendigitalclockfortrixiepup64.cpp -o fullscreendigitalclockfortrixiepup64 $(pkg-config --cflags --libs gtk+-3.0) &&
./fullscreendigitalclockfortrixiepup64
```
<img width="1366" height="768" alt="image" src="https://github.com/user-attachments/assets/386aa172-5422-4be7-8c7e-ff4fc6abe04d" />
