# Linux Snap Assist

Windows-inspired window suggestions for Linux desktops running X11. Linux Snap Assist complements your existing window manager's native tiling: after you snap a window to the left or right half of the screen, select another window to fill the opposite half.

**License:** MIT

## Editions

- **ZZZ-Snap v0.6 (antiX / IceWM):** A lightweight native C/X11 window snapping and assist utility designed for low RAM usage. [Download and installation instructions](antix/README.md).
- **Linux Snap Assist v0.3 (XFCE):** Python-based window suggestions for X11. See the instructions below.

## XFCE edition v0.3

[Turkish documentation / Türkçe](README.tr.md)

## Features

- Detects left/right half-screen tiling without modifying the window manager settings.
- Shows open windows on the current workspace, with local thumbnails when X11 Composite is available and application icons as a fallback.
- Click a window to fill the opposite half; click blank space or press Esc to dismiss.
- Captures previews only when the chooser opens, rather than continuously. No network access or telemetry in the application.
- Supports automatic startup with a standard desktop entry.

## Compatibility

| Desktop | Status |
| --- | --- |
| Linux Mint XFCE (X11) | Manually tested by the project user |
| Cinnamon (X11) | Untested; potential compatibility |
| MATE / IceWM (X11) | Untested; potential compatibility |
| Wayland | Not supported |

This is an early release. The application UI is currently in Turkish. It requires an X11 session and an EWMH-compatible window manager. It detects half-screen geometry, not a native tiling event, so some manually resized windows may also trigger it. Preview availability depends on the compositor. Some applications impose minimum sizes or resize increments; multi-monitor setups have not been manually tested.

## Install and run (Linux Mint / Ubuntu / Debian)

Install dependencies:

```bash
sudo apt install python3-gi gir1.2-gtk-3.0 gir1.2-wnck-3.0 python3-xlib python3-pil
```

Download or clone this repository, open a terminal in its directory, and run:

```bash
/usr/bin/python3 snap-assist.py
```

Open multiple applications and snap one window to the left or right using your desktop's native tiling. Choose a window from the panel. Press Ctrl+C in the terminal to stop the program.

## Start automatically on login

From the repository directory:

```bash
mkdir -p "$HOME/.local/bin" "$HOME/.config/autostart"
cp snap-assist.py "$HOME/.local/bin/snap-assist.py"
cat > "$HOME/.config/autostart/snap-assist.desktop" <<EOF_DESKTOP
[Desktop Entry]
Type=Application
Name=Snap Assist
Comment=Window suggestions for X11
Exec=/usr/bin/python3 "$HOME/.local/bin/snap-assist.py"
Terminal=false
StartupNotify=false
X-GNOME-Autostart-enabled=true
EOF_DESKTOP
```

Log out and back in. To stop automatic startup, disable Snap Assist in your desktop's session settings or run:

```bash
rm -f "$HOME/.config/autostart/snap-assist.desktop"
```

To uninstall, stop the running process and delete the installed script:

```bash
pkill -f '[s]nap-assist\.py' || true
rm -f "$HOME/.config/autostart/snap-assist.desktop" "$HOME/.local/bin/snap-assist.py"
```

## Test

```bash
python3 snap-assist.py --self-test
python3 -m py_compile snap-assist.py
```

The built-in self-test checks geometry and transition detection; it does not replace desktop integration tests.

## Contributing

Bug reports and pull requests are welcome. Please include your distribution, desktop environment, X11 session status, monitor layout, and reproduction steps. Do not include sensitive information in screenshots or logs.

## License

MIT — see [LICENSE](LICENSE). This independent project is not affiliated with Microsoft or Linux Mint.
