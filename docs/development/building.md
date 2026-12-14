# Building from Source

The tool needs CMake, a C++20 compiler and Qt 5.15 or Qt 6 (only the Widgets module).
zlib and bzip2 are used to read repacked MPQs and to pack mods for DevilutionX, the system's are used if there are any,
otherwise they are downloaded.
The MPQ library [mpqfs](https://github.com/diasurgical/mpqfs) is downloaded when configuring. To build offline, download its archive (the URL is in `CMakeLists.txt`), extract it and pass `-DFETCHCONTENT_SOURCE_DIR_MPQFS=<folder>` (and `-DFETCHCONTENT_SOURCE_DIR_ZLIB=<folder>` / `-DFETCHCONTENT_SOURCE_DIR_BZIP2=<folder>` for the ones the system doesn't have).

Install the dependencies:

```sh
# Debian / Ubuntu
sudo apt install cmake g++ qt6-base-dev
# Fedora
sudo dnf install cmake gcc-c++ qt6-qtbase-devel
# macOS (Homebrew)
brew install cmake qt
```

On Windows, install Qt with the [Qt online installer](https://www.qt.io/download-qt-installer) and use Visual Studio 2019 or newer with CMake.

Then build:

```sh
cmake -S. -Bbuild -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release -j
```

The executable is `build/D1GraphicsTool` (`build/D1GraphicsTool.app` on macOS, `build\Release\D1GraphicsTool.exe` on Windows).

## Building the documentation

The documentation site is built with [Zensical](https://zensical.org/). The only dependency you need is
[uv](https://docs.astral.sh/uv/getting-started/installation/), which installs the rest on first use.

```sh
uv run zensical serve
```

This serves the site at <http://127.0.0.1:8000> and reloads when `docs/` or `zensical.toml` change. To build a static
copy into `site/`:

```sh
uv run zensical build
```
