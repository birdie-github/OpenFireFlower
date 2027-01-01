#!/usr/bin/env bash
set -euo pipefail

mkdir dist verify
if [[ $RUNNER_OS == Windows ]]; then
    archive="$PACKAGE.zip"
    cmake -E tar cf "dist/$archive" --format=zip "$PACKAGE"
else
    archive="$PACKAGE.tar.gz"
    cmake -E tar czf "dist/$archive" "$PACKAGE"
fi
(cd verify && cmake -E tar xf "../dist/$archive")
root="verify/$PACKAGE"
cmp LICENSE "$root/LICENSE"
cmp SDL3/LICENSE.txt "$root/SDL-LICENSE.txt"
case "$RUNNER_OS" in
    Windows)
        exe="$root/openfireflower.exe"
        pwsh -NoProfile -File .github/check-windows.ps1 "$exe"
        ;;
    Linux)
        exe="$root/bin/openfireflower"
        file "$exe" | grep 'ELF 64-bit.*x86-64'
        ldd "$exe" | tee dependencies.txt
        if grep -E 'not found|libSDL3' dependencies.txt; then exit 1; fi
        SDL_VIDEO_DRIVER=offscreen EGL_PLATFORM=surfaceless LIBGL_ALWAYS_SOFTWARE=1 "$exe" --smoke
        ;;
    macOS)
        exe="$root/OpenFireFlower.app/Contents/MacOS/OpenFireFlower"
        plutil -lint "$root/OpenFireFlower.app/Contents/Info.plist"
        lipo "$exe" -verify_arch arm64 x86_64
        otool -L "$exe" | tee dependencies.txt
        if grep -E 'SDL3|/opt/homebrew|/usr/local' dependencies.txt; then exit 1; fi
        ;;
    *) exit 1 ;;
esac
cmp "$exe" "${exe#verify/}"
cd dist
cmake -E sha256sum "$archive" > "$archive.sha256"
echo "Archive bytes: $(wc -c < "$archive")" >> "$GITHUB_STEP_SUMMARY"
cat "$archive.sha256" >> "$GITHUB_STEP_SUMMARY"
