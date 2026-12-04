# Gliff

Gliff is Omarchy's native remote desktop over SSH. The Qt Quick client connects
to a Hyprland session served by `gliff-server`, forwards keyboard and pointer
input, and decodes the captured H.264 stream. SSH handles authentication and
host-key verification; Gliff stores no credentials.

The server captures the focused output and uses VA-API H.264 encoding when the
driver supports it, with OpenH264 software encoding as a fallback. The client
can select another output, request a headless output that follows its size, and
choose a lower-bandwidth 4:2:0 stream. Text and file clipboard transfers use
bounded chunks, acknowledgements, cancellation, and private staging; remote
symbolic links and non-local file URLs are rejected.

The current remote server transport is SSH standard input/output. Start the
client from the app launcher or run `gliff`. Use `gliff --help` for connection
and stream options. The remote host needs the matching `gliff-server` binary.

Build and run the clipboard protocol tests with:

```sh
cmake -S . -B build -DGLIFF_BUILD_TESTS=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure --no-tests=error
```

The project requires Qt 6 Quick, CMake, xkbcommon, Wayland, OpenH264, and
FFmpeg's libavcodec and libavutil. VA-API encoding also requires a working
driver. See `NOTICE` for OpenH264's license.
