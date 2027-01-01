# Desktop test builds

The [workflow](../.github/workflows/desktop.yml) runs on pushes, pull requests
and manual dispatch. Each job checks out the revision and SDL 3.2.10 at
`877399b2b2cf21e67554ed9046410f268ce1d1b2`, builds Release, runs all six
headless CTest tests and installs into a fresh directory. It extracts the
archive and compares the executable and both licenses before upload.

| Runner | Archive contents and runtime | Additional checks |
| --- | --- | --- |
| Windows Server 2022 | ZIP with x64 GUI EXE targeting Windows 10 or newer, static MSVC runtime, system Windows DLLs and OpenGL 3.3 driver | PE headers and DLL imports |
| Ubuntu 22.04 x86-64 | tar.gz with `bin/openfireflower`, system glibc, libstdc++, X11 or Wayland and OpenGL 3.3 driver | ELF architecture, resolved libraries and extracted player smoke test on Mesa |
| macOS 15 | tar.gz with OpenFireFlower.app containing a universal arm64 and x86_64 Mach-O executable, Apple system frameworks and OpenGL 4.1 | plist, both CPU slices and linked libraries |

All three embed SDL3 under its zlib license and include SDL-LICENSE.txt
alongside the project's MIT LICENSE. These are development builds. Windows
10 compatibility, macOS launch on both architectures and native GPU behavior
need manual checks. No distribution signing, notarization, publication or
deployment is configured.

## Download and verify

Choose the desired commit in [Actions](https://github.com/birdie-github/OpenFireFlower/actions/workflows/desktop.yml).
Check its job summary for the exact compressed archive size in bytes and
SHA-256. Extract the outer Actions download once. Its size includes the
wrapper and checksum file. In the extracted directory run one of

```sh
sha256sum -c *.sha256             # Linux
shasum -a 256 -c *.sha256         # macOS
```

On Windows compare `(Get-FileHash *.zip -Algorithm SHA256).Hash` in PowerShell
with the job summary. Verify the revision and workflow source before running
a downloaded build. A checksum alone cannot authenticate a publisher.

## Build locally

Use the [Windows](WINDOWS.md), [Linux](../README.md#linux-desktop-build) or
[macOS](MACOS.md) instructions. For CI linkage on Linux use the same SDL source
checkout as on Windows and set `-DOPENFIREFLOWER_SDL_SOURCE=../SDL3`.
For both Mac slices add `'-DCMAKE_OSX_ARCHITECTURES=arm64;x86_64'`.
The workflow lists the exact Ubuntu development packages. Visual Studio
2022 with Windows SDK and Xcode tools are specific to their respective jobs.
Emscripten, browser testing tools and the [Android toolchain](ANDROID.md)
remain optional and outside this workflow.
