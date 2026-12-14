# Doshin the Giant Decompilation

Byte-matching decompilation of **Doshin the Giant** (GameCube). It covers the European release (`GKDP01`) and the Japanese release, *Kyojin no Doshin* (`GKDJ01`). Also builds a native PC port for Windows, macOS and Linux. Supply your own disc image to build the GameCube version or play the PC port.

All functions are 100% matched and every translation unit is linked from source in both versions. That includes the Dolphin SDK, MusyX, MSL, MetroTRK, libjpeg and charPipeline.

[![Progress map](docs/progress-map.svg)](docs/progress-map.svg)

## Building

Requires Python 3 and [Ninja](https://ninja-build.org/). Configuring downloads and verifies the CodeWarrior compilers, [decomp-toolkit](https://github.com/encounter/decomp-toolkit), [objdiff](https://github.com/encounter/objdiff), binutils and [wibo](https://github.com/decompals/wibo).

Copy your disc image into `orig/GKDP01/` (PAL) or `orig/GKDJ01/` (JP). Any file name works. Supported formats are ISO, RVZ, WIA, WBFS, CISO, NFS, GCZ and TGC.

### macOS

```sh
brew install ninja
python3 configure.py
ninja
```

*(CodeWarrior runs through `wibo`, including on Apple Silicon.)*

### Windows

```powershell
winget install Python.Python.3.13 Ninja-build.Ninja
python configure.py
ninja
```

*(CodeWarrior runs natively on Windows.)*

### Linux

```sh
sudo apt install python3 ninja-build
python3 configure.py
ninja
```

### Japanese version

```sh
python3 configure.py --version GKDJ01
ninja
```

Each build links `build/<version>/DolphinDefault.dol` and checks its SHA-1 against the retail `main.dol`. A successful build prints `build/GKDP01/DolphinDefault.dol: OK` (or `GKDJ01`).

## Native PC port

**Repo setup**

```sh
git clone https://github.com/retro-meister/doshin-decomp.git
cd doshin-decomp
git submodule update --init --recursive
```

**macOS Terminal Build**

```sh
brew install cmake ninja
cmake -S pc -B build/pc -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/pc
./build/pc/doshin
```

Select your disc image on first launch. The port remembers its path.

**Windows PowerShell Build**

Install [Visual Studio](https://visualstudio.microsoft.com/) with the *Desktop development with C++* workload, plus the build tools below. Then open *Developer PowerShell for VS* in the repository root:

```powershell
winget install --exact --id Kitware.CMake
winget install --exact --id Ninja-build.Ninja
```

```powershell
cmake -S pc -B build/pc -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/pc
.\build\pc\doshin.exe
```

**Linux Terminal Build**

Install Clang or GCC, CMake, Ninja and [SDL's build dependencies for your distribution](https://wiki.libsdl.org/SDL3/README-linux#build-dependencies).

```sh
cmake -S pc -B build/pc -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/pc
./build/pc/doshin
```

**Japanese version**

Add `-DDOSHIN_VERSION=GKDJ01` and use a separate build directory, e.g. `build/pc-jp`.

## PC Port Controls

- Move: `W` `A` `S` `D`
- C-stick: `T` `F` `G` `H`
- D-pad: arrow keys
- A: `Space` or `J`, B: `Backspace` or `K`, X: `L`, Y: `I`, Z: `U`
- L / R: `Q` / `E`
- Start: `Enter`

Game controllers work through SDL.
