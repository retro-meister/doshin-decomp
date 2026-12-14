# Doshin the Giant Decompilation

Byte-matching decompilation of **Doshin the Giant** (GameCube). It covers the European release (`GKDP01`) and the Japanese release, *Kyojin no Doshin* (`GKDJ01`). Supply your own disc image to build.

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
