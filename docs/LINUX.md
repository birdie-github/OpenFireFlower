# OpenFireFlower for Linux

An independent implementation of magna’s FireFlower. This is an unofficial development build. It opens a normal application window and leaves desktop screensaver and power settings alone.

## Run

Extract the entire archive to a writable directory. From inside the extracted folder run

```sh
./bin/openfireflower
./bin/openfireflower --fullscreen 2027
```

The second command starts fullscreen with a replay seed. The default seed is 2027. Allow up to three seconds for the first launch. No installation, network access or external textures are needed.

| Key | Action |
| --- | --- |
| F or F11 | Toggle desktop fullscreen without changing the monitor mode |
| Esc | Quit, including from fullscreen |
| Space | Pause or resume |
| C | Hold or release the camera |
| R | Restart the current scene |
| G | Toggle lens reflections |
| L | Switch Medium and Low detail and restart |
| 0 | Automatic show |
| 1 through 6 | Sphere, ring, band, carriers, glitter, comet |

The player uses the drawable size in physical pixels. Changing keyboard focus alone leaves a visible show running. Hidden and minimized windows wait for events and rebase the clock on return. The desktop may minimize fullscreen windows when focus changes.

## Dependencies

Use a matching CPU architecture, an X11 or Wayland desktop and a graphics driver supporting OpenGL 3.3 core. The Ubuntu 22.04 CI archive links SDL3 statically. For a build linked against system SDL3, install the SDL3 runtime (3.2 or newer) and its dependencies from your distribution. The player uses SDL3 to load GL functions. It needs no separate GL loader package.

The Debian 13 x86-64 Release build with GCC 14.2 directly requires `libSDL3.so.0`, `libstdc++.so.6`, `libgcc_s.so.1`, `libm.so.6` and `libc.so.6`. Its highest referenced GLIBC and GLIBCXX symbol versions are 2.35 and 3.4.32. SDL3 and the driver can have additional requirements. On older systems build from source against local libraries. Inspect your installation with

```sh
readelf -d bin/openfireflower
ldd bin/openfireflower
```

## Verify

Run the appropriate command in each supported session. The smoke test opens a temporary window, compares seeded frames, checks controls and resizes to portrait before exiting.

```sh
SDL_VIDEO_DRIVER=x11 ./bin/openfireflower --smoke
SDL_VIDEO_DRIVER=wayland ./bin/openfireflower --smoke
```

For window manager checks, start normally, resize, switch fullscreen twice and check the original window size. Pause and resume, switch to another application and back, minimize and restore. Check the reported display scale at launch and move between displays of different scales where available. Repeat with `--fullscreen`. Check Esc and the window manager close action separately.

Source and build instructions are in [OpenFireFlower](https://github.com/birdie-github/OpenFireFlower).
