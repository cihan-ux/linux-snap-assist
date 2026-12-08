#!/bin/sh
set -eu
cd "$(dirname "$0")"
command -v icesh >/dev/null || { echo 'icesh bulunamadi; IceWM oturumunda deneyin.'; exit 1; }
mkdir -p "$HOME/.local/bin" "$HOME/.cache" "$HOME/.desktop-session"
bin="$HOME/.local/bin/zzz-snap"
startup="$HOME/.desktop-session/startup"
if [ -f "$bin" ] && ! cmp -s "$bin" zzz-snap; then
    cp -p "$bin" "$bin.previous"
fi
pkill -u "$(id -u)" -x zzz-snap 2>/dev/null || true
sleep 1
install -m 755 zzz-snap "$bin"
nohup "$bin" --debug > "$HOME/.cache/zzz-snap.log" 2>&1 </dev/null &
sleep 1
if ! pgrep -u "$(id -u)" -x zzz-snap >/dev/null; then
    cat "$HOME/.cache/zzz-snap.log"
    if [ -f "$bin.previous" ]; then
        cp -p "$bin.previous" "$bin"
        nohup "$bin" --debug > "$HOME/.cache/zzz-snap.log" 2>&1 </dev/null &
    fi
    exit 1
fi
if [ -f "$startup" ]; then
    if ! grep -qF 'zzz-snap' "$startup"; then
        cp -p "$startup" "$startup.zzz-snap.bak"
        printf '\n# ZZZ Snap\n"$HOME/.local/bin/zzz-snap" &\n' >> "$startup"
    fi
else
    mkdir -p "$HOME/.config/autostart"
    printf '[Desktop Entry]\nType=Application\nName=ZZZ Snap\nExec=%s\nTerminal=false\n' "$bin" > "$HOME/.config/autostart/zzz-snap.desktop"
fi
echo 'ZZZ Snap 1.0 calisiyor. Snap Assist aktif.'
