This is the repo that builds Ampersand for Windows: an AllStarLink node on your PC, with your
microphone and speakers as the radio and a web page (with the PTT button) as the control panel.
It is a fork of [Ampersand-ASL/amp-win](https://github.com/Ampersand-ASL/amp-win), brought up
to date with the rest of Ampersand: G.722, Opus and 48K linear CODECs (Opus first by default,
with a CODEC priority list on the configuration page), ASL App
Authentication, and the current bridge and network code (from [amp-core](https://github.com/borris84/amp-core)).

[Most of the Ampersand project documentation is here](https://mackinnon.info/ampersand/).

> [!IMPORTANT]
> If you are using the AllStarLink system please [make a donation](https://www.allstarlink.org/about/donate.php) to support the network. 

# Download

| Your PC | Download |
|---|---|
| Most PCs (Intel or AMD), Windows 10 or 11 | [amp-win-x64.zip](https://github.com/borris84/amp-win/releases/latest/download/amp-win-x64.zip) |
| ARM PCs (Snapdragon, Surface Pro X), Windows 11 | [amp-win-arm64.zip](https://github.com/borris84/amp-win/releases/latest/download/amp-win-arm64.zip) |

These are always the newest release ([all releases](https://github.com/borris84/amp-win/releases),
with their SHA256SUMS). Unzip it, run Ampersand.exe, and open http://localhost:8080.
The [user guide](docs/user.md) has the rest.

# Building

Releases are built by GitHub Actions (.github/workflows/release.yml) on Windows, for x64 and
arm64: push a tag like `v2026.12.12` and the release, with both zips, is published. "Run
workflow" builds and tests without releasing.

## On Windows (MSYS2)

Install [MSYS2](https://www.msys2.org/) and open its **CLANG64** shell (on an ARM PC, **CLANGARM64**). Then:

        pacman -S --needed make zip vim curl $MINGW_PACKAGE_PREFIX-clang $MINGW_PACKAGE_PREFIX-cmake
        git clone --recursive https://github.com/borris84/amp-win.git
        cd amp-win
        # curl (with Windows' own TLS), Opus and libgsm, built once into deps/
        CC=clang AR=llvm-ar scripts/build-deps.sh deps
        cmake -S . -B build -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Release \
            -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++
        cmake --build build -j
        # build/Ampersand.exe; a quick check that it starts:
        scripts/smoke-test.sh build/Ampersand.exe

## From Linux (to check the build)

With Debian's MinGW-w64 cross compiler (x64 only):

        sudo apt install g++-mingw-w64-x86-64-posix cmake make xxd curl
        export AMP_WIN_HOST=x86_64-w64-mingw32
        CC=$AMP_WIN_HOST-gcc-posix AR=$AMP_WIN_HOST-ar scripts/build-deps.sh deps cmake/mingw-cross.cmake
        cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=cmake/mingw-cross.cmake -DCMAKE_BUILD_TYPE=Release
        cmake --build build -j

Ampersand.exe is linked statically: it needs nothing but Windows' own DLLs.

# Sound

After trying a few things I ended up using the Windows WASAPI interface.

[Samples From MSFT](https://learn.microsoft.com/en-us/samples/microsoft/windows-universal-samples/windowsaudiosession/)

https://medium.com/@shahidahmadkhan86/sound-in-windows-the-wasapi-in-c-23024cdac7c6

# WebSockets

https://pages.ably.com/hubfs/the-websocket-handbook.pdf
