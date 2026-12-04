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

Omadoc is the native C++ PDF reader intended to replace Papers, and Omadisk is the native C++ disk utility intended to replace GNOME Disks. Gliff remains to be rewritten from Rust in C++, and the GNOME Keyring replacement remains to be built. GTK applications and freedesktop portal protocols remain supported, with no KDE components.

Gliff's C++ port is in progress under `apps/gliff/`. Its protocol library now has AVC444 and BT.709 conversions, frame headers, CBOR message envelopes, typed handshake messages, client control-message construction and parsing, server stream/cursor/error message construction and parsing, and clipboard message construction and parsing with file path and size caps. It also has an event-driven QIODevice transport, an SSH process wrapper, and Hyprland IPC for instance discovery, monitor control, options, DPMS, and scale-aware modes. The client/server session logic, remaining inbound message decoding, and hardware codec pipeline have not yet been replaced.

The imported projects retain their upstream Git histories and license files. This local repository is not published or pushed.

## Build one app

Configure exactly one app at a time from the repository root:

```bash
cmake -S . -B build/folio -DOMARCHY_APP=folio
cmake --build build/folio
cmake --install build/folio --prefix /usr
```

Each app's `bin/build` script selects itself through the same root CMake project.
