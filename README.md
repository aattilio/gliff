# Omarchy Apps

A single source repository for Omarchy's desktop apps. Every app stays a separate program and package target.

## Imported C++ apps

- Fantasi
- Flowtunes
- Folio
- Hype
- Monologue
- Omacalc
- Omacut
- Omasnap
- Omaview
- Omawrite
- Plain
- Signed

Gliff is being rewritten from Rust in C++. Native Omarchy replacements for Papers, GNOME Disks, and GNOME Keyring will be added here as separate apps. GTK applications and freedesktop portal protocols remain supported; this repository does not include KDE components or Rosec.

The imported projects retain their upstream Git histories and license files. This local repository is not published or pushed.

## Build one app

Configure exactly one app at a time from the repository root:

```bash
cmake -S . -B build/folio -DOMARCHY_APP=folio
cmake --build build/folio
cmake --install build/folio --prefix /usr
```

Each app's `bin/build` script selects itself through the same root CMake project.
