# OpenFireFlower on macOS

Use a Mac with the Xcode command line tools, Git and CMake 3.25 or newer. The desktop player requests a forward-compatible OpenGL 4.1 core context on macOS. The shared shaders use GLSL 330 core. The app loads GL functions through SDL and uses drawable pixels for Retina displays.

## Build from source

Run from the repository root. Skip the clone if the sibling SDL checkout already exists.

```sh
git clone --branch release-3.2.10 --depth 1 https://github.com/libsdl-org/SDL.git ../SDL3
cmake -S . -B ../off-mac -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Release \
  -DOPENFIREFLOWER_DESKTOP=ON -DOPENFIREFLOWER_SDL_SOURCE=../SDL3
cmake --build ../off-mac --parallel
ctest --test-dir ../off-mac --output-on-failure
```

The default architecture follows the compiler. To target one architecture explicitly, configure a fresh directory with `-DCMAKE_OSX_ARCHITECTURES=arm64` or `-DCMAKE_OSX_ARCHITECTURES=x86_64`. Use an SDK and compiler that support the selected target. No universal build is assumed.

The source configuration links [SDL3](https://github.com/libsdl-org/SDL/blob/release-3.2.10/LICENSE.txt) statically under its zlib license. No separate SDL framework needs to be installed on the destination Mac. If omitting the SDL checkout, supply a CMake package that exports `SDL3::SDL3-static`. A shared-only installation does not satisfy this build.

## Verify on macOS

```sh
app=../off-mac/OpenFireFlower.app
exe="$app/Contents/MacOS/OpenFireFlower"
plutil -lint "$app/Contents/Info.plist"
lipo -archs "$exe"
otool -L "$exe"
"$exe" --smoke
open "$app"
```

Check the architecture and ensure the dependencies do not point into the build directory or a local SDL installation. The smoke run prints the display scale, OpenGL version, renderer and supported GLSL version. Successful shader compilation and linking are required before it can compare frames.

With the window visible, check the backing size on a Retina screen and after moving to another display. Use the green window button and F to enter and leave native fullscreen. Check Space, minimize and restore, sleep and wake, the window close button and Command-Q. A hidden window should stop rendering. Resume should preserve the show without a burst of overdue launches.

## Verification status

C++ syntax was checked with Clang targeting both arm64 and x86_64 using SDL 3.2.10 headers. Neither architecture has been linked or run on macOS in this check. The bundle metadata requests high-resolution rendering. Native context creation, display scaling and lifecycle checks remain pending. The project configures no distribution identity, signing credentials or notarization. Local toolchains may apply ad hoc signatures. No app bundle was released.
