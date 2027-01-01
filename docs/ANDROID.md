# Android arm64 player

The single Gradle application in `platform/android` targets API 35. It requires
an arm64-v8a device with Android 7.0 (API 24) or newer and OpenGL ES 3.0.
The activity uses Android's GLSurfaceView and dialogs. One native library
contains playback, the shared renderer and static libc++. No SDL, additional
Java dependencies, runtime permissions or signing credentials are required
to compile it.

## Compile without packaging

Use JDK 17 and Gradle 8.10.2 on PATH. There is no wrapper. Set ANDROID_HOME
to your SDK and install these components with the SDK Manager. Run from the
repository root with access to Google Maven and Maven Central.

```sh
sdkmanager "platform-tools" "platforms;android-35" "build-tools;35.0.0" "ndk;28.2.13676358" "cmake;3.22.1"
gradle -p platform/android compileDebugJavaWithJavac externalNativeBuildDebug
```

The build directory and CMake staging area are under
`../build-openfireflower-android/` relative to the repository root.
To check the native target alone on Linux with the same SDK components, run

```sh
tools="$ANDROID_HOME/cmake/3.22.1/bin"
"$tools/cmake" -S . -B ../android-arm64 -G Ninja \
  -DCMAKE_MAKE_PROGRAM="$tools/ninja" \
  -DCMAKE_TOOLCHAIN_FILE="$ANDROID_HOME/ndk/28.2.13676358/build/cmake/android.toolchain.cmake" \
  -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-24 \
  -DANDROID_STL=c++_static -DBUILD_TESTING=OFF -DCMAKE_BUILD_TYPE=Release
"$tools/cmake" --build ../android-arm64 --target fireflower_android
```

## Device checks still required

For a future installation test, open `platform/android` in Android Studio
with the local Gradle version above and use Run with a compatible device
or arm64 emulator. Keep the debug keystore in your user profile.

1. Record the model or emulator image, Android version, GPU, resolution and refresh rate. Check that playback starts automatically.
2. Tap the sky. Try pause and resume, replay, each scene, camera hold, both detail levels and lens ghosts. Replay, scene and detail changes restart playback and release the camera.
3. Rotate during playback and while paused. Check the aspect ratio and verify that rotation preserves the scene and pause state.
4. Background and restore repeatedly, then lock and unlock. Check for a restored image without a time jump. Verify that frame requests stop while hidden. A new activity after process death starts a fresh show.
5. Use Back to dismiss each dialog and again to leave the player using Android's default behavior. Reopen and choose Exit to finish the activity.
6. Follow the [validation protocol](VALIDATION.md). Capture frame intervals in a sustained system trace for both detail levels and record dropped frames and thermal changes.
