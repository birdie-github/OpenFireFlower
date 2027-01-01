# OpenFireFlower on Windows x64

OpenFireFlower is an independent implementation of magna’s FireFlower. The desktop player needs a graphics driver with OpenGL 3.3 core and GLSL 330 support. The executable uses the Windows GUI subsystem. Run it directly with no installation. F or F11 toggles fullscreen, Space pauses, C holds the camera, R restarts the same scene and Esc quits. The first launch can take three seconds.

## Build from source

Use an x64 Developer PowerShell for Visual Studio 2022 with Desktop development with C++, a Windows SDK, Git and CMake 3.25 or newer. Run from the repository root. The commands use a sibling SDL source directory. Skip the clone if the checkout already exists.

```powershell
git clone --branch release-3.2.10 --depth 1 https://github.com/libsdl-org/SDL.git ../SDL3
cmake -S . -B ../off-win -G "Visual Studio 17 2022" -A x64 -DOPENFIREFLOWER_DESKTOP=ON -DOPENFIREFLOWER_SDL_SOURCE=../SDL3 '-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded$<$<CONFIG:Debug>:Debug>'
cmake --build ../off-win --config Release --parallel
ctest --test-dir ../off-win -C Release --output-on-failure
```

This configuration builds SDL3 statically and requests the static MSVC runtime for the project and SDL. The CMake runtime expression needs single quotes in PowerShell. Use a fresh build directory if switching toolchains or linkage. SDL3 is [zlib licensed](https://github.com/libsdl-org/SDL/blob/release-3.2.10/LICENSE.txt).

To use an installed shared SDL3 instead, omit `OPENFIREFLOWER_SDL_SOURCE` and point `CMAKE_PREFIX_PATH` at its x64 development package. The build copies SDL3.dll next to the executable when using the shared target. The shared library's own runtime dependencies depend on its distributor.

## Verify on Windows

```powershell
$exe = (Resolve-Path ../off-win/Release/openfireflower.exe).Path
dumpbin /dependents $exe
$check = Start-Process -FilePath $exe -ArgumentList '--smoke' -Wait -PassThru
if ($check.ExitCode -ne 0) { throw "Smoke test failed with exit code $($check.ExitCode)" }
Start-Process -FilePath $exe -ArgumentList '--fullscreen','2027'
```

Check for unexpected SDL, MSVC or debug runtime imports. GL functions load through SDL at runtime. A GUI application can return control to the shell before it exits, so use the process exit code above. A normal launch reports initialization errors in a dialog. The smoke test avoids blocking on dialogs.

For an optional portable ZIP, run `cpack --config ../off-win/CPackConfig.cmake -C Release -G ZIP -B ../off-win`. Extract the ZIP into an unrelated directory on a clean x64 system without development tools. Launch from Explorer, move between monitors at different DPI settings, switch fullscreen twice, minimize and restore, then check Esc and Alt+F4. Confirm a useful failure message where the GL context is unavailable. Do not redistribute Windows system DLLs.

## Verification status

C++ syntax was checked with Clang targeting Windows x64 (MinGW ABI) and SDL 3.2.10 headers. Native MSVC linking, DLL inspection, clean-system execution and display checks remain pending. No ZIP or executable was released.
