# Omarchy Apps

A single source repository for Omarchy's desktop apps. Every app stays a separate program and package target.

## Imported C++ apps

- Fantasi
- Flowtunes
- Folio
- Hype
- Monologue
- Omadoc
- Omadisk
- Omacalc
- Omacut
- Omasnap
- Omaview
- Omawrite
- Plain
- Signed

Omadoc is the native C++ PDF reader intended to replace Papers, and Omadisk is the native C++ disk utility intended to replace GNOME Disks. Gliff's rewrite from Rust to C++ remains incomplete, and the GNOME Keyring replacement remains to be built. GTK applications and freedesktop portal protocols remain supported, with no KDE components.

Gliff's C++ port is in progress under `apps/gliff/`. Its protocol library now has AVC444 and BT.709 conversions, frame headers, CBOR message envelopes, constructors and parsers for all current wire-message variants, incompatible-version greetings, and clipboard file path and size caps. `ServerHandshake` validates the initial hello, reports protocol mismatches and setup failures, holds client traffic until setup is acknowledged, then routes typed control and clipboard messages. `ServerSession` handles resize bounds, caps headless modes to 4096 pixels per side and 3840×2160 total pixels, frame acknowledgements, keyframe requests, ping/pong, clipboard routing, and clean session shutdown. `ClientInput` applies remote key, keymap, pointer, button, and scroll events to Wayland virtual devices and releases held inputs when the session ends. The input foundation compiles XKB maps, tracks key and modifier state, carries held keys and lock state across keymap changes, and follows `wl_keyboard` keymap events without polling. `OutputCapture` keeps an `ext-image-copy-capture` session and bounded `wl_shm` buffer alive for repeated frame requests. It times out if the first frame takes over five seconds; later requests wait for content changes or a display error, as the protocol permits. The vendored protocol XML files retain their upstream license notices. An event-driven QIODevice transport, SSH process wrapper, and Hyprland IPC cover instance discovery, monitor control, options, DPMS, and scale-aware modes. Cursor capture, session streaming, and the hardware codec pipeline remain to be ported.

The imported projects retain their upstream Git histories and license files. This local repository is not published or pushed.

## Build one app

Configure exactly one app at a time from the repository root:

```bash
cmake -S . -B build/folio -DOMARCHY_APP=folio
cmake --build build/folio
cmake --install build/folio --prefix /usr
```

Each app's `bin/build` script selects itself through the same root CMake project.
