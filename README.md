# ArctosConsole

Yakuake-style drop-down terminal for Ubuntu (Wayland-native).

## Build

```sh
cmake -B build -DCMAKE_BUILD_TYPE=RelWithDebInfo -G Ninja
cmake --build build
```

Requires `libvterm-dev` (libvterm 0.3.3), Qt 6 (Core, Gui, Quick), and
`qml6-module-org-kde-layershell` (provides the layer-shell interface library).
On compositors without wl-layer-shell (e.g. GNOME/Mutter) the layer-shell
settings are ignored and the window behaves as a normal frameless tool window.

## Debian package

```sh
packaging/build-deb.sh
```

The package is written to `dist/arctosconsole_<version>_<arch>.deb`.

## RPM package

```sh
packaging/build-rpm.sh
```

Builds from `packaging/arctosconsole.spec` (requires `rpmbuild` and the
build dependencies listed in the spec) and writes the package to
`dist/arctosconsole-<version>...rpm`. On Fedora, `rpmbuild -ba` can also
be run directly on the spec with the source tarball from `build-rpm.sh`
in the SOURCES directory.

## Flatpak package

```sh
packaging/build-flatpak.sh
```

Builds into a local Flatpak repo using `packaging/io.arctosweblabs.ArctosConsole.json`.
Requires `flatpak-builder` and the `org.kde.Platform` runtime/SDK
(`flatpak install org.kde.Platform org.kde.Gcc`). libvterm 0.3.3 is built
from source as a module; the layer-shell interface comes from the KDE
Platform runtime.

## Logging

Diagnostic logs and warnings are off by default. Turn them on with any of:

- `ARCTOS_LOG=1 arctosconsole`
- `arctosconsole --log`
- the `logging` key in `~/.config/ArctosWebLabs/arctosconsole.conf`

## Usage

- `arctosconsole` — start the daemon (hidden window, listens for toggles).
- `arctosconsole toggle` — show/hide the drop-down. If no daemon is running,
  this starts one and shows the window.

## Hotkey

Bind a compositor shortcut to `arctosconsole toggle`, e.g. F12:

- GNOME: Settings → Keyboard → Shortcuts → Custom Shortcuts, command
  `arctosconsole toggle`, key `F12`.
- Hyprland: `bind = F12, togglespecialwindow, class: arctosconsole` (or
  `execo` the toggle command).
- niri: `bind = F12 { arctosconsole toggle }` inside `input`/`output` layer context.

## Architecture

- `VTermBridge` wraps libvterm; PTY input feeds it, screen cells feed `TerminalView`.
- `Pty` forks a shell via forkpty; `SessionManager` owns tabs.
- Toggle client talks to the daemon over a `QLocalServer` named `arctosconsole`.
- Callback structs passed to libvterm must outlive the constructor that
  registers them — libvterm stores the pointer (see `VTermBridge` ctor).
