#!/usr/bin/env python3

###
# Generates build files for the project.
# This file also includes the project configuration,
# such as compiler flags and the object matching status.
#
# Usage:
#   python3 configure.py
#   ninja
#
# Append --help to see available options.
###

import argparse
import sys
from pathlib import Path
from typing import Any, Dict, List

from tools.project import (
    Object,
    ProgressCategory,
    ProjectConfig,
    calculate_progress,
    generate_build,
    is_windows,
)

# Game versions
DEFAULT_VERSION = 0
VERSIONS = [
    "GKDP01",  # 0  Doshin the Giant (Europe, Rev 0)
    "GKDJ01",  # 1  Kyojin no Doshin (Japan, Rev 0)
]
VERSION_DEFINES = {
    "GKDP01": "VERSION_PAL",
    "GKDJ01": "VERSION_JP",
}

parser = argparse.ArgumentParser()
parser.add_argument(
    "mode",
    choices=["configure", "progress"],
    default="configure",
    help="script mode (default: configure)",
    nargs="?",
)
parser.add_argument(
    "-v",
    "--version",
    choices=VERSIONS,
    type=str.upper,
    default=VERSIONS[DEFAULT_VERSION],
    help="version to build",
)
parser.add_argument(
    "--build-dir",
    metavar="DIR",
    type=Path,
    default=Path("build"),
    help="base build directory (default: build)",
)
parser.add_argument(
    "--binutils",
    metavar="BINARY",
    type=Path,
    help="path to binutils (optional)",
)
parser.add_argument(
    "--compilers",
    metavar="DIR",
    type=Path,
    help="path to compilers (optional)",
)
parser.add_argument(
    "--map",
    action="store_true",
    help="generate map file(s)",
)
parser.add_argument(
    "--debug",
    action="store_true",
    help="build with debug info (non-matching)",
)
if not is_windows():
    parser.add_argument(
        "--wrapper",
        metavar="BINARY",
        type=Path,
        help="path to wibo or wine (optional)",
    )
parser.add_argument(
    "--dtk",
    metavar="BINARY | DIR",
    type=Path,
    help="path to decomp-toolkit binary or source (optional)",
)
parser.add_argument(
    "--objdiff",
    metavar="BINARY | DIR",
    type=Path,
    help="path to objdiff-cli binary or source (optional)",
)
parser.add_argument(
    "--sjiswrap",
    metavar="EXE",
    type=Path,
    help="path to sjiswrap.exe (optional)",
)
parser.add_argument(
    "--ninja",
    metavar="BINARY",
    type=Path,
    help="path to ninja binary (optional)",
)
parser.add_argument(
    "--verbose",
    action="store_true",
    help="print verbose output",
)
parser.add_argument(
    "--non-matching",
    dest="non_matching",
    action="store_true",
    help="builds equivalent (but non-matching) or modded objects",
)
parser.add_argument(
    "--warn",
    dest="warn",
    type=str,
    choices=["all", "off", "error"],
    help="how to handle warnings",
)
parser.add_argument(
    "--no-progress",
    dest="progress",
    action="store_false",
    help="disable progress calculation",
)
args = parser.parse_args()

config = ProjectConfig()
config.version = str(args.version)
version_num = VERSIONS.index(config.version)

# Apply arguments
config.build_dir = args.build_dir
config.dtk_path = args.dtk
config.objdiff_path = args.objdiff
config.binutils_path = args.binutils
config.compilers_path = args.compilers
config.generate_map = args.map
config.non_matching = args.non_matching
config.sjiswrap_path = args.sjiswrap
config.ninja_path = args.ninja
config.progress = args.progress
if not is_windows():
    config.wrapper = args.wrapper
# Don't build asm unless we're --non-matching
if not config.non_matching:
    config.asm_dir = None

# Tool versions
config.binutils_tag = "2.42-2"
config.compilers_tag = "20251118"
config.dtk_tag = "v1.9.0"
config.objdiff_tag = "v3.8.3"
config.sjiswrap_tag = "v1.2.2"
config.wibo_tag = "1.0.3"

LIB_DIRS = ["dolphin", "PowerPC_EABI_Support", "TRK_MINNOW_DOLPHIN", "OdemuExi2"]
MSL_INCLUDE = "libs/PowerPC_EABI_Support/include/PowerPC_EABI_Support/Msl"

# Project
config.config_path = Path("config") / config.version / "config.yml"
config.check_sha_path = Path("config") / config.version / "build.sha1"
config.asflags = [
    "-mgekko",
    "--strip-local-absolute",
    "-I include",
    *[f"-I libs/{lib}/include" for lib in LIB_DIRS],
    f"-I {MSL_INCLUDE}/MSL_C/MSL_Common",
    f"-I {MSL_INCLUDE}/MSL_C++/MSL_Common",
    f"-I build/{config.version}/include",
    f"--defsym BUILD_VERSION={version_num}",
    f"--defsym {VERSION_DEFINES[config.version]}=1",
]
config.ldflags = [
    "-fp hardware",
    "-nodefaults",
]
if args.debug:
    config.ldflags.append("-g")  # Or -gdwarf-2 for Wii linkers
if args.map:
    config.ldflags.append("-mapunused")
    # config.ldflags.append("-listclosure") # For Wii linkers

# Use for any additional files that should cause a re-configure when modified
config.reconfig_deps = []

# Optional numeric ID for decomp.me preset
# Can be overridden in libraries or objects
config.scratch_preset_id = None

# Base flags, common to most GC/Wii games.
# Generally leave untouched, with overrides added below.
cflags_base = [
    "-nodefaults",
    "-proc gekko",
    "-align powerpc",
    "-enum int",
    "-fp hardware",
    "-Cpp_exceptions off",
    '-pragma "cats off"',
    '-pragma "warn_notinlined off"',
    "-maxerrors 1",
    "-nosyspath",
    "-RTTI off",
    "-str reuse",
    "-multibyte",  # For Wii compilers, replace with `-enc SJIS`
    "-cwd source",
    "-i include",
    *[f"-i libs/{lib}/include" for lib in LIB_DIRS],
    f"-i {MSL_INCLUDE}/MSL_C/MSL_Common",
    f"-i {MSL_INCLUDE}/MSL_C++/MSL_Common",
    f"-i build/{config.version}/include",
    f"-DBUILD_VERSION={version_num}",
    "-Dnullptr=0",
    "-Dalignof=__builtin_align",
    f"-D{VERSION_DEFINES[config.version]}",
    "-DGEKKO",
]

# Debug flags
if args.debug:
    # Or -sym dwarf-2 for Wii compilers
    cflags_base.extend(["-sym on", "-DDEBUG=1"])
else:
    cflags_base.append("-DNDEBUG=1")

# Warning flags
if args.warn == "all":
    cflags_base.append("-W all")
elif args.warn == "off":
    cflags_base.append("-W off")
elif args.warn == "error":
    cflags_base.append("-W error")

# Metrowerks library flags
cflags_runtime = [
    *cflags_base,
    "-O4,p",
    "-inline auto",
    "-fp_contract on",
    "-str reuse,pool,readonly",
    "-inline deferred,auto",
]

# MetroTRK
cflags_trk = [
    *cflags_base,
    "-O4,p",
    "-pool off",
    "-str readonly",
    "-enum min",
    "-sdatathreshold 0",
]

# Dolphin SDK (December 2001, same as Super Mario Sunshine)
cflags_dolphin = [
    *cflags_base,
    "-O4,p",
    "-inline auto",
    "-fp_contract off",
]

# Game code
cflags_game = [
    *cflags_base,
    "-lang=c++",
    "-O4,p",
    "-inline deferred,auto",
    "-RTTI on",
    "-Cpp_exceptions on",
    "-fp_contract on",
    "-str reuse,readonly",
]

config.linker_version = "GC/1.2.5"


# Most of the SDK was built with the 1.2.5n patch
def DolphinLib(lib_name: str, objects: List[Object]) -> Dict[str, Any]:
    return {
        "lib": lib_name,
        "mw_version": "GC/1.2.5n",
        "cflags": cflags_dolphin,
        "progress_category": "sdk",
        "objects": objects,
    }


# mtx and thp were not
def DolphinLibUnpatched(lib_name: str, objects: List[Object]) -> Dict[str, Any]:
    return {
        "lib": lib_name,
        "mw_version": "GC/1.2.5",
        "cflags": cflags_dolphin,
        "progress_category": "sdk",
        "objects": objects,
    }


Matching = True                   # Object matches and should be linked
NonMatching = False               # Object does not match and should not be linked
Equivalent = config.non_matching  # Object should be linked when configured with --non-matching


# Object is only matching for specific versions
def MatchingFor(*versions):
    return config.version in versions


# Object whose source lives under libs/<lib>/src instead of src/
def LibObject(completed: bool, name: str, lib: str, source: str, **options: Any) -> Object:
    return Object(completed, name, src_dir=f"libs/{lib}/src", source=source, **options)


config.warn_missing_config = True
config.warn_missing_source = False
config.libs = [
    {
        "lib": "Kyojin",
        "mw_version": config.linker_version,
        "cflags": cflags_game,
        "progress_category": "game",
        "objects": [
            Object(MatchingFor("GKDP01"), "Kyojin/main.cpp"),
            Object(Matching, "Kyojin/hiodev.cpp"),
            Object(Matching, "Kyojin/txtstream.cpp"),
            Object(MatchingFor("GKDP01"), "Kyojin/gfx.cpp"),
            Object(Matching, "Kyojin/node.cpp"),
            Object(MatchingFor("GKDP01"), "Kyojin/stream.cpp"),
            Object(MatchingFor("GKDP01"), "Kyojin/sys.cpp", extab_padding=[0x01, 0x05] * 11),
            Object(MatchingFor("GKDP01"), "Kyojin/cubesys.cpp"),
            Object(MatchingFor("GKDP01"), "Kyojin/cubegfx.cpp"),
            Object(MatchingFor("GKDP01"), "Kyojin/map.cpp", extab_padding=[0x03, 0x04] * 4),
            Object(MatchingFor("GKDP01"), "Kyojin/dosh.cpp"),
            Object(Matching, "Kyojin/anim.cpp"),
            Object(MatchingFor("GKDP01"), "Kyojin/human.cpp"),
            Object(Matching, "Kyojin/biped.cpp"),
            Object(Matching, "Kyojin/water.cpp"),
            Object(MatchingFor("GKDP01"), "Kyojin/debug.cpp"),
            Object(MatchingFor("GKDP01"), "Kyojin/object.cpp"),
            Object(MatchingFor("GKDP01"), "Kyojin/shapes.cpp"),
            Object(MatchingFor("GKDP01"), "Kyojin/sky.cpp"),
            Object(MatchingFor("GKDP01"), "Kyojin/town.cpp"),
            Object(MatchingFor("GKDP01"), "Kyojin/game.cpp"),
            Object(Matching, "Kyojin/shadow.cpp"),
            Object(MatchingFor("GKDP01"), "Kyojin/doshfx.cpp"),
            Object(Matching, "Kyojin/lod.cpp"),
            Object(Matching, "Kyojin/norty.cpp"),
            Object(Matching, "Kyojin/disaster.cpp"),
            Object(Matching, "Kyojin/effect.cpp"),
            Object(MatchingFor("GKDP01"), "Kyojin/flock.cpp"),
            Object(MatchingFor("GKDP01"), "Kyojin/sound.cpp", extra_cflags=[
                "-i libs/musyx/include",
                "-DMUSY_TARGET=1",
                "-DMUSY_VERSION_MAJOR=1",
                "-DMUSY_VERSION_MINOR=5",
                "-DMUSY_VERSION_PATCH=3",
            ]),
            Object(MatchingFor("GKDP01"), "Kyojin/overlay.cpp"),
            Object(MatchingFor("GKDP01"), "Kyojin/titles.cpp"),
            Object(MatchingFor("GKDP01"), "Kyojin/THPSimple.c", source="Kyojin/THPSimple.cpp", extra_cflags=["-inline noauto"]),
            Object(Matching, "Kyojin/THPDraw.c", source="Kyojin/THPDraw.cpp", extra_cflags=["-inline noauto"]),
            Object(MatchingFor("GKDP01"), "Kyojin/THPPlay.c", source="Kyojin/THPPlay.cpp", extra_cflags=["-inline noauto"]),
            Object(MatchingFor("GKDP01"), "Kyojin/monscreen.cpp"),
            Object(MatchingFor("GKDP01"), "Kyojin/phoscreen.cpp"),
            Object(MatchingFor("GKDP01"), "Kyojin/showmsg.cpp"),
            Object(MatchingFor("GKDP01"), "Kyojin/stats.cpp"),
            Object(MatchingFor("GKDP01"), "Kyojin/sodoru.cpp"),
            Object(MatchingFor("GKDP01"), "Kyojin/chart.cpp"),
            Object(MatchingFor("GKDP01"), "Kyojin/comments.cpp"),
            Object(MatchingFor("GKDP01"), "Kyojin/msgdata.cpp"),
            Object(MatchingFor("GKDP01"), "Kyojin/msgdataEU.cpp"),
        ],
    },
    {
        "lib": "TRK_MINNOW_DOLPHIN",
        "mw_version": "GC/1.1p1",
        "cflags": cflags_trk,
        "progress_category": "sdk",
        "objects": [
            LibObject(Matching, "TRK_MINNOW_DOLPHIN/mainloop.c", "TRK_MINNOW_DOLPHIN", "debugger/embedded/MetroTRK/Portable/mainloop.c"),
            LibObject(Matching, "TRK_MINNOW_DOLPHIN/nubevent.c", "TRK_MINNOW_DOLPHIN", "debugger/embedded/MetroTRK/Portable/nubevent.c"),
            LibObject(Matching, "TRK_MINNOW_DOLPHIN/nubinit.c", "TRK_MINNOW_DOLPHIN", "debugger/embedded/MetroTRK/Portable/nubinit.c"),
            LibObject(Matching, "TRK_MINNOW_DOLPHIN/msg.c", "TRK_MINNOW_DOLPHIN", "debugger/embedded/MetroTRK/Portable/msg.c"),
            LibObject(Matching, "TRK_MINNOW_DOLPHIN/msgbuf.c", "TRK_MINNOW_DOLPHIN", "debugger/embedded/MetroTRK/Portable/msgbuf.c"),
            LibObject(Matching, "TRK_MINNOW_DOLPHIN/serpoll.c", "TRK_MINNOW_DOLPHIN", "debugger/embedded/MetroTRK/Portable/serpoll.c"),
            LibObject(Matching, "TRK_MINNOW_DOLPHIN/usr_put.c", "TRK_MINNOW_DOLPHIN", "debugger/embedded/MetroTRK/Os/dolphin/usr_put.c"),
            LibObject(Matching, "TRK_MINNOW_DOLPHIN/dispatch.c", "TRK_MINNOW_DOLPHIN", "debugger/embedded/MetroTRK/Portable/dispatch.c"),
            LibObject(Matching, "TRK_MINNOW_DOLPHIN/msghndlr.c", "TRK_MINNOW_DOLPHIN", "debugger/embedded/MetroTRK/Portable/msghndlr.c"),
            LibObject(Matching, "TRK_MINNOW_DOLPHIN/support.c", "TRK_MINNOW_DOLPHIN", "debugger/embedded/MetroTRK/Portable/support.c"),
            LibObject(Matching, "TRK_MINNOW_DOLPHIN/mutex_TRK.c", "TRK_MINNOW_DOLPHIN", "debugger/embedded/MetroTRK/Portable/mutex_TRK.c"),
            LibObject(Matching, "TRK_MINNOW_DOLPHIN/notify.c", "TRK_MINNOW_DOLPHIN", "debugger/embedded/MetroTRK/Portable/notify.c"),
            LibObject(Matching, "TRK_MINNOW_DOLPHIN/flush_cache.c", "TRK_MINNOW_DOLPHIN", "debugger/embedded/MetroTRK/Processor/ppc/Generic/flush_cache.c"),
            LibObject(Matching, "TRK_MINNOW_DOLPHIN/mem_TRK.c", "TRK_MINNOW_DOLPHIN", "debugger/embedded/MetroTRK/Portable/mem_TRK.c"),
            LibObject(Matching, "TRK_MINNOW_DOLPHIN/targimpl.c", "TRK_MINNOW_DOLPHIN", "debugger/embedded/MetroTRK/Processor/ppc/Generic/targimpl.c"),
            LibObject(Matching, "TRK_MINNOW_DOLPHIN/dolphin_trk.c", "TRK_MINNOW_DOLPHIN", "debugger/embedded/MetroTRK/Os/dolphin/dolphin_trk.c"),
            LibObject(Matching, "TRK_MINNOW_DOLPHIN/mpc_7xx_603e.c", "TRK_MINNOW_DOLPHIN", "debugger/embedded/MetroTRK/Processor/ppc/Generic/mpc_7xx_603e.c"),
            LibObject(Matching, "TRK_MINNOW_DOLPHIN/main_TRK.c", "TRK_MINNOW_DOLPHIN", "debugger/embedded/MetroTRK/Portable/main_TRK.c"),
            LibObject(Matching, "TRK_MINNOW_DOLPHIN/dolphin_trk_glue.c", "TRK_MINNOW_DOLPHIN", "debugger/embedded/MetroTRK/Os/dolphin/dolphin_trk_glue.c"),
            LibObject(Matching, "TRK_MINNOW_DOLPHIN/targcont.c", "TRK_MINNOW_DOLPHIN", "debugger/embedded/MetroTRK/Os/dolphin/targcont.c"),
            LibObject(Matching, "TRK_MINNOW_DOLPHIN/__exception.s", "TRK_MINNOW_DOLPHIN", "__exception.s"),
        ],
    },
    {
        "lib": "Runtime.PPCEABI.H",
        "mw_version": "GC/1.2.5",
        "cflags": cflags_runtime,
        "progress_category": "sdk",
        "objects": [
            LibObject(Matching, "Runtime.PPCEABI.H/__va_arg.c", "PowerPC_EABI_Support", "Runtime/__va_arg.c"),
            LibObject(Matching, "Runtime.PPCEABI.H/global_destructor_chain.c", "PowerPC_EABI_Support", "Runtime/global_destructor_chain.c"),
            LibObject(Matching, "Runtime.PPCEABI.H/NewMore.cp", "PowerPC_EABI_Support", "Runtime/NewMore.cp", extra_cflags=["-RTTI on", "-str nopool"]),
            LibObject(Matching, "Runtime.PPCEABI.H/NMWException.cp", "PowerPC_EABI_Support", "Runtime/NMWException.cp"),
            LibObject(Matching, "Runtime.PPCEABI.H/ptmf.c", "PowerPC_EABI_Support", "Runtime/ptmf.c"),
            LibObject(Matching, "Runtime.PPCEABI.H/ExceptionPPC.cp", "PowerPC_EABI_Support", "Runtime/ExceptionPPC.cp", extra_cflags=["-RTTI on", "-str nopool"], extab_padding=[0x01, 0x05]),
            LibObject(Matching, "Runtime.PPCEABI.H/setjmp.c", "PowerPC_EABI_Support", "Runtime/setjmp.c"),
            LibObject(Matching, "Runtime.PPCEABI.H/runtime.c", "PowerPC_EABI_Support", "Runtime/runtime.c"),
            LibObject(Matching, "Runtime.PPCEABI.H/__init_cpp_exceptions.cpp", "PowerPC_EABI_Support", "Runtime/__init_cpp_exceptions.cpp"),
            LibObject(Matching, "Runtime.PPCEABI.H/__mem.c", "PowerPC_EABI_Support", "Runtime/__mem.c"),
        ],
    },
    {
        "lib": "MSL_C",
        "mw_version": "GC/1.2.5",
        "cflags": cflags_runtime,
        "progress_category": "sdk",
        "objects": [
            LibObject(Matching, "MSL_C/ansi_files.c", "PowerPC_EABI_Support", "Msl/MSL_C/MSL_Common/ansi_files.c"),
            LibObject(Matching, "MSL_C/abort_exit.c", "PowerPC_EABI_Support", "Msl/MSL_C/MSL_Common/abort_exit.c", extra_cflags=["-inline noauto"]),
            LibObject(Matching, "MSL_C/errno.c", "PowerPC_EABI_Support", "Msl/MSL_C/MSL_Common/errno.c"),
            LibObject(Matching, "MSL_C/ansi_fp.c", "PowerPC_EABI_Support", "Msl/MSL_C/MSL_Common_Embedded/ansi_fp.c"),
            LibObject(Matching, "MSL_C/arith.c", "PowerPC_EABI_Support", "Msl/MSL_C/MSL_Common/arith.c"),
            LibObject(Matching, "MSL_C/buffer_io.c", "PowerPC_EABI_Support", "Msl/MSL_C/MSL_Common/buffer_io.c"),
            LibObject(Matching, "MSL_C/critical_regions.ppc_eabi.c", "PowerPC_EABI_Support", "Msl/MSL_C/PPC_EABI/critical_regions.ppc_eabi.c"),
            LibObject(Matching, "MSL_C/ctype.c", "PowerPC_EABI_Support", "Msl/MSL_C/MSL_Common/ctype.c"),
            LibObject(Matching, "MSL_C/direct_io.c", "PowerPC_EABI_Support", "Msl/MSL_C/MSL_Common/direct_io.c"),
            LibObject(Matching, "MSL_C/mbstring.c", "PowerPC_EABI_Support", "Msl/MSL_C/MSL_Common/mbstring.c"),
            LibObject(Matching, "MSL_C/mem.c", "PowerPC_EABI_Support", "Msl/MSL_C/MSL_Common/mem.c"),
            LibObject(Matching, "MSL_C/mem_funcs.c", "PowerPC_EABI_Support", "Msl/MSL_C/MSL_Common/mem_funcs.c"),
            LibObject(Matching, "MSL_C/misc_io.c", "PowerPC_EABI_Support", "Msl/MSL_C/MSL_Common/misc_io.c"),
            LibObject(Matching, "MSL_C/locale.c", "PowerPC_EABI_Support", "Msl/MSL_C/MSL_Common/locale.c"),
            LibObject(MatchingFor("GKDP01"), "MSL_C/printf.c", "PowerPC_EABI_Support", "Msl/MSL_C/MSL_Common/printf.c"),
            LibObject(Matching, "MSL_C/rand.c", "PowerPC_EABI_Support", "Msl/MSL_C/MSL_Common/rand.c"),
            LibObject(Matching, "MSL_C/scanf.c", "PowerPC_EABI_Support", "Msl/MSL_C/MSL_Common/scanf.c"),
            LibObject(Matching, "MSL_C/signal.c", "PowerPC_EABI_Support", "Msl/MSL_C/MSL_Common/signal.c"),
            LibObject(Matching, "MSL_C/string.c", "PowerPC_EABI_Support", "Msl/MSL_C/MSL_Common/string.c"),
            LibObject(Matching, "MSL_C/strtold.c", "PowerPC_EABI_Support", "Msl/MSL_C/MSL_Common/strtold.c"),
            LibObject(Matching, "MSL_C/strtoul.c", "PowerPC_EABI_Support", "Msl/MSL_C/MSL_Common/strtoul.c"),
            LibObject(Matching, "MSL_C/float.c", "PowerPC_EABI_Support", "Msl/MSL_C/MSL_Common/float.c"),
            LibObject(Matching, "MSL_C/sysenv.c", "PowerPC_EABI_Support", "Msl/MSL_C/MSL_Common/sysenv.c"),
            LibObject(Matching, "MSL_C/uart_console_io.c", "PowerPC_EABI_Support", "Msl/MSL_C/MSL_Common_Embedded/uart_console_io.c"),
            LibObject(Matching, "MSL_C/wchar_io.c", "PowerPC_EABI_Support", "Msl/MSL_C/MSL_Common/wchar_io.c"),
            LibObject(Matching, "MSL_C/e_asin.c", "PowerPC_EABI_Support", "Msl/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_asin.c"),
            LibObject(Matching, "MSL_C/e_pow.c", "PowerPC_EABI_Support", "Msl/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_pow.c"),
            LibObject(Matching, "MSL_C/fminmaxdim.c", "PowerPC_EABI_Support", "Msl/MSL_C/MSL_Common_Embedded/Math/Double_precision/fminmaxdim.c"),
            LibObject(Matching, "MSL_C/s_copysign.c", "PowerPC_EABI_Support", "Msl/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_copysign.c"),
            LibObject(Matching, "MSL_C/s_frexp.c", "PowerPC_EABI_Support", "Msl/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_frexp.c"),
            LibObject(Matching, "MSL_C/s_ldexp.c", "PowerPC_EABI_Support", "Msl/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_ldexp.c"),
            LibObject(Matching, "MSL_C/w_pow.c", "PowerPC_EABI_Support", "Msl/MSL_C/MSL_Common_Embedded/Math/Double_precision/w_pow.c"),
            LibObject(Matching, "MSL_C/hyperbolicsf.c", "PowerPC_EABI_Support", "Msl/MSL_C/MSL_Common_Embedded/Math/Single_precision/hyperbolicsf.c"),
            LibObject(Matching, "MSL_C/inverse_trig.c", "PowerPC_EABI_Support", "Msl/MSL_C/MSL_Common_Embedded/Math/Single_precision/inverse_trig.c"),
            LibObject(MatchingFor("GKDP01"), "MSL_C/roundingf.c", "PowerPC_EABI_Support", "Msl/MSL_C/MSL_Common_Embedded/Math/Single_precision/roundingf.c"),
            LibObject(Matching, "MSL_C/trigf.c", "PowerPC_EABI_Support", "Msl/MSL_C/MSL_Common_Embedded/Math/Single_precision/trigf.c"),
            LibObject(Matching, "MSL_C/common_float_tables.c", "PowerPC_EABI_Support", "Msl/MSL_C/MSL_Common_Embedded/Math/Single_precision/common_float_tables.c"),
            LibObject(Matching, "MSL_C/math_inlines.c", "PowerPC_EABI_Support", "Msl/MSL_C/MSL_Common_Embedded/Math/Double_precision/math_inlines.c"),
            LibObject(Matching, "MSL_C/exponentialsf.c", "PowerPC_EABI_Support", "Msl/MSL_C/MSL_Common_Embedded/Math/Single_precision/exponentialsf.c"),
        ],
    },
    {
        "lib": "musyx",
        "mw_version": "GC/1.2.5n",
        "cflags": [
            *cflags_dolphin,
            "-i libs/musyx/include",
            "-Cpp_exceptions on",
            "-DMUSY_VERSION_MAJOR=1",
            "-DMUSY_VERSION_MINOR=5",
            "-DMUSY_VERSION_PATCH=3",
        ],
        "progress_category": "lib",
        "objects": [
            LibObject(MatchingFor("GKDP01"), "musyx/runtime/seq.c", "musyx", "runtime/seq.c"),
            LibObject(MatchingFor("GKDP01"), "musyx/runtime/synth.c", "musyx", "runtime/synth.c"),
            LibObject(MatchingFor("GKDP01"), "musyx/runtime/seq_api.c", "musyx", "runtime/seq_api.c"),
            LibObject(MatchingFor("GKDP01"), "musyx/runtime/snd_synthapi.c", "musyx", "runtime/snd_synthapi.c"),
            LibObject(MatchingFor("GKDP01"), "musyx/runtime/stream.c", "musyx", "runtime/stream.c"),
            LibObject(MatchingFor("GKDP01"), "musyx/runtime/synthdata.c", "musyx", "runtime/synthdata.c"),
            LibObject(MatchingFor("GKDP01"), "musyx/runtime/synthmacros.c", "musyx", "runtime/synthmacros.c"),
            LibObject(MatchingFor("GKDP01"), "musyx/runtime/synthvoice.c", "musyx", "runtime/synthvoice.c"),
            LibObject(Matching, "musyx/runtime/synth_ac.c", "musyx", "runtime/synth_ac.c"),
            LibObject(Matching, "musyx/runtime/synth_dbtab.c", "musyx", "runtime/synth_dbtab.c"),
            LibObject(MatchingFor("GKDP01"), "musyx/runtime/synth_adsr.c", "musyx", "runtime/synth_adsr.c"),
            LibObject(MatchingFor("GKDP01"), "musyx/runtime/synth_vsamples.c", "musyx", "runtime/synth_vsamples.c"),
            LibObject(Matching, "musyx/runtime/s_data.c", "musyx", "runtime/s_data.c"),
            LibObject(MatchingFor("GKDP01"), "musyx/runtime/hw_dspctrl.c", "musyx", "runtime/hw_dspctrl.c"),
            LibObject(MatchingFor("GKDP01"), "musyx/runtime/hw_volconv.c", "musyx", "runtime/hw_volconv.c"),
            LibObject(MatchingFor("GKDP01"), "musyx/runtime/snd3d.c", "musyx", "runtime/snd3d.c"),
            LibObject(MatchingFor("GKDP01"), "musyx/runtime/snd_init.c", "musyx", "runtime/snd_init.c"),
            LibObject(MatchingFor("GKDP01"), "musyx/runtime/snd_math.c", "musyx", "runtime/snd_math.c"),
            LibObject(MatchingFor("GKDP01"), "musyx/runtime/snd_midictrl.c", "musyx", "runtime/snd_midictrl.c"),
            LibObject(Matching, "musyx/runtime/snd_service.c", "musyx", "runtime/snd_service.c"),
            LibObject(MatchingFor("GKDP01"), "musyx/runtime/hardware.c", "musyx", "runtime/hardware.c"),
            LibObject(Matching, "musyx/runtime/dsp_import.c", "musyx", "runtime/dsp_import.c"),
            LibObject(MatchingFor("GKDP01"), "musyx/runtime/hw_aramdma.c", "musyx", "runtime/hw_aramdma.c"),
            LibObject(MatchingFor("GKDP01"), "musyx/runtime/hw_dolphin.c", "musyx", "runtime/hw_dolphin.c"),
            LibObject(Matching, "musyx/runtime/hw_memory.c", "musyx", "runtime/hw_memory.c"),
        ],
    },
    DolphinLibUnpatched("thp", [
        LibObject(MatchingFor("GKDP01"), "dolphin/thp/THPDec.c", "dolphin", "thp/THPDec.c"),
        LibObject(Matching, "dolphin/thp/THPAudio.c", "dolphin", "thp/THPAudio.c"),
    ]),
    DolphinLib("vi", [
        LibObject(Matching, "dolphin/vi/vi.c", "dolphin", "vi/vi.c"),
    ]),
    DolphinLib("ai", [
        LibObject(Matching, "dolphin/ai/ai.c", "dolphin", "ai/ai.c"),
    ]),
    DolphinLib("ar", [
        LibObject(Matching, "dolphin/ar/ar.c", "dolphin", "ar/ar.c"),
        LibObject(Matching, "dolphin/ar/arq.c", "dolphin", "ar/arq.c"),
    ]),
    DolphinLib("base", [
        LibObject(Matching, "dolphin/base/PPCArch.c", "dolphin", "base/PPCArch.c"),
    ]),
    DolphinLib("card", [
        LibObject(MatchingFor("GKDP01"), "dolphin/card/CARDBios.c", "dolphin", "card/CARDBios.c"),
        LibObject(MatchingFor("GKDP01"), "dolphin/card/CARDUnlock.c", "dolphin", "card/CARDUnlock.c"),
        LibObject(Matching, "dolphin/card/CARDRdwr.c", "dolphin", "card/CARDRdwr.c"),
        LibObject(Matching, "dolphin/card/CARDBlock.c", "dolphin", "card/CARDBlock.c"),
        LibObject(Matching, "dolphin/card/CARDDir.c", "dolphin", "card/CARDDir.c"),
        LibObject(Matching, "dolphin/card/CARDCheck.c", "dolphin", "card/CARDCheck.c"),
        LibObject(MatchingFor("GKDP01"), "dolphin/card/CARDMount.c", "dolphin", "card/CARDMount.c"),
        LibObject(MatchingFor("GKDP01"), "dolphin/card/CARDFormat.c", "dolphin", "card/CARDFormat.c"),
        LibObject(Matching, "dolphin/card/CARDOpen.c", "dolphin", "card/CARDOpen.c"),
        LibObject(Matching, "dolphin/card/CARDCreate.c", "dolphin", "card/CARDCreate.c"),
        LibObject(Matching, "dolphin/card/CARDRead.c", "dolphin", "card/CARDRead.c"),
        LibObject(Matching, "dolphin/card/CARDWrite.c", "dolphin", "card/CARDWrite.c"),
        LibObject(Matching, "dolphin/card/CARDDelete.c", "dolphin", "card/CARDDelete.c"),
        LibObject(Matching, "dolphin/card/CARDStat.c", "dolphin", "card/CARDStat.c"),
        LibObject(Matching, "dolphin/card/CARDRename.c", "dolphin", "card/CARDRename.c"),
        LibObject(Matching, "dolphin/card/CARDNet.c", "dolphin", "card/CARDNet.c"),
    ]),
    DolphinLib("db", [
        LibObject(Matching, "dolphin/db/db.c", "dolphin", "db/db.c"),
    ]),
    DolphinLib("dsp", [
        LibObject(Matching, "dolphin/dsp/dsp.c", "dolphin", "dsp/dsp.c"),
        LibObject(Matching, "dolphin/dsp/dsp_debug.c", "dolphin", "dsp/dsp_debug.c"),
        LibObject(Matching, "dolphin/dsp/dsp_task.c", "dolphin", "dsp/dsp_task.c"),
    ]),
    DolphinLib("dvd", [
        LibObject(Matching, "dolphin/dvd/dvdlow.c", "dolphin", "dvd/dvdlow.c"),
        LibObject(Matching, "dolphin/dvd/dvdfs.c", "dolphin", "dvd/dvdfs.c"),
        LibObject(MatchingFor("GKDP01"), "dolphin/dvd/dvd.c", "dolphin", "dvd/dvd.c"),
        LibObject(Matching, "dolphin/dvd/dvdqueue.c", "dolphin", "dvd/dvdqueue.c"),
        LibObject(Matching, "dolphin/dvd/dvderror.c", "dolphin", "dvd/dvderror.c"),
        LibObject(Matching, "dolphin/dvd/fstload.c", "dolphin", "dvd/fstload.c"),
    ]),
    DolphinLib("gx", [
        LibObject(Matching, "dolphin/gx/GXInit.c", "dolphin", "gx/GXInit.c"),
        LibObject(Matching, "dolphin/gx/GXFifo.c", "dolphin", "gx/GXFifo.c"),
        LibObject(Matching, "dolphin/gx/GXAttr.c", "dolphin", "gx/GXAttr.c"),
        LibObject(Matching, "dolphin/gx/GXMisc.c", "dolphin", "gx/GXMisc.c"),
        LibObject(Matching, "dolphin/gx/GXGeometry.c", "dolphin", "gx/GXGeometry.c"),
        LibObject(Matching, "dolphin/gx/GXFrameBuf.c", "dolphin", "gx/GXFrameBuf.c"),
        LibObject(Matching, "dolphin/gx/GXLight.c", "dolphin", "gx/GXLight.c"),
        LibObject(Matching, "dolphin/gx/GXTexture.c", "dolphin", "gx/GXTexture.c"),
        LibObject(Matching, "dolphin/gx/GXBump.c", "dolphin", "gx/GXBump.c"),
        LibObject(Matching, "dolphin/gx/GXTev.c", "dolphin", "gx/GXTev.c"),
        LibObject(Matching, "dolphin/gx/GXPixel.c", "dolphin", "gx/GXPixel.c"),
        LibObject(Matching, "dolphin/gx/GXDraw.c", "dolphin", "gx/GXDraw.c"),
        LibObject(Matching, "dolphin/gx/GXStubs.c", "dolphin", "gx/GXStubs.c"),
        LibObject(Matching, "dolphin/gx/GXDisplayList.c", "dolphin", "gx/GXDisplayList.c"),
        LibObject(Matching, "dolphin/gx/GXTransform.c", "dolphin", "gx/GXTransform.c"),
        LibObject(Matching, "dolphin/gx/GXPerf.c", "dolphin", "gx/GXPerf.c"),
    ]),
    DolphinLib("hio", [
        LibObject(MatchingFor("GKDP01"), "dolphin/hio/hio.c", "dolphin", "hio/hio.c"),
    ]),
    DolphinLibUnpatched("mtx", [
        LibObject(MatchingFor("GKDP01"), "dolphin/mtx/mtx.c", "dolphin", "mtx/mtx.c"),
        LibObject(Matching, "dolphin/mtx/mtxvec.c", "dolphin", "mtx/mtxvec.c"),
        LibObject(Matching, "dolphin/mtx/mtx44.c", "dolphin", "mtx/mtx44.c"),
        LibObject(Matching, "dolphin/mtx/vec.c", "dolphin", "mtx/vec.c"),
        LibObject(Matching, "dolphin/mtx/quat.c", "dolphin", "mtx/quat.c"),
        LibObject(Matching, "dolphin/mtx/psmtx.c", "dolphin", "mtx/psmtx.c"),
    ]),
    DolphinLib("os", [
        LibObject(MatchingFor("GKDP01"), "dolphin/os/OS.c", "dolphin", "os/OS.c"),
        LibObject(Matching, "dolphin/os/OSAlarm.c", "dolphin", "os/OSAlarm.c"),
        LibObject(Matching, "dolphin/os/OSAlloc.c", "dolphin", "os/OSAlloc.c"),
        LibObject(Matching, "dolphin/os/OSArena.c", "dolphin", "os/OSArena.c"),
        LibObject(Matching, "dolphin/os/OSAudioSystem.c", "dolphin", "os/OSAudioSystem.c"),
        LibObject(Matching, "dolphin/os/OSCache.c", "dolphin", "os/OSCache.c"),
        LibObject(Matching, "dolphin/os/OSContext.c", "dolphin", "os/OSContext.c"),
        LibObject(Matching, "dolphin/os/OSError.c", "dolphin", "os/OSError.c"),
        LibObject(Matching, "dolphin/os/OSFont.c", "dolphin", "os/OSFont.c"),
        LibObject(MatchingFor("GKDP01"), "dolphin/os/OSInterrupt.c", "dolphin", "os/OSInterrupt.c"),
        LibObject(Matching, "dolphin/os/OSLink.c", "dolphin", "os/OSLink.c"),
        LibObject(Matching, "dolphin/os/OSMemory.c", "dolphin", "os/OSMemory.c"),
        LibObject(Matching, "dolphin/os/OSMutex.c", "dolphin", "os/OSMutex.c"),
        LibObject(MatchingFor("GKDP01"), "dolphin/os/OSReboot.c", "dolphin", "os/OSReboot.c"),
        LibObject(MatchingFor("GKDP01"), "dolphin/os/OSReset.c", "dolphin", "os/OSReset.c"),
        LibObject(Matching, "dolphin/os/OSResetSW.c", "dolphin", "os/OSResetSW.c"),
        LibObject(Matching, "dolphin/os/OSRtc.c", "dolphin", "os/OSRtc.c"),
        LibObject(Matching, "dolphin/os/OSStopwatch.c", "dolphin", "os/OSStopwatch.c"),
        LibObject(Matching, "dolphin/os/OSSync.c", "dolphin", "os/OSSync.c"),
        LibObject(Matching, "dolphin/os/OSThread.c", "dolphin", "os/OSThread.c"),
        LibObject(Matching, "dolphin/os/OSTime.c", "dolphin", "os/OSTime.c"),
        LibObject(MatchingFor("GKDP01"), "dolphin/os/__start.c", "dolphin", "os/__start.c"),
        LibObject(Matching, "dolphin/os/__ppc_eabi_init.cpp", "dolphin", "os/__ppc_eabi_init.cpp"),
    ]),
    DolphinLib("pad", [
        LibObject(Matching, "dolphin/pad/Padclamp.c", "dolphin", "pad/Padclamp.c"),
        LibObject(Matching, "dolphin/pad/Pad.c", "dolphin", "pad/Pad.c"),
    ]),
    {
        "lib": "charPipeline",
        "mw_version": "GC/1.2.5",
        "cflags": [*cflags_dolphin, "-str reuse,readonly"],
        "progress_category": "lib",
        "objects": [
            LibObject(Matching, "charPipeline/shader/shaderResManage.c", "dolphin", "charPipeline/shader/shaderResManage.c"),
            LibObject(Matching, "charPipeline/shader/shaderExecute.c", "dolphin", "charPipeline/shader/shaderExecute.c", extra_cflags=["-inline deferred"]),
            LibObject(Matching, "charPipeline/shader/shaderSetTEV.c", "dolphin", "charPipeline/shader/shaderSetTEV.c", extra_cflags=["-opt nolifetimes"]),
            LibObject(Matching, "charPipeline/shader/shaderTCInternals.c", "dolphin", "charPipeline/shader/shaderTCInternals.c", extra_cflags=["-opt level=3"]),
            LibObject(Matching, "charPipeline/shader/shader.c", "dolphin", "charPipeline/shader/shader.c"),
            LibObject(Matching, "charPipeline/geoPalette/normalTable.c", "dolphin", "charPipeline/geoPalette/normalTable.c"),
            LibObject(Matching, "charPipeline/texPalette/texPalette.c", "dolphin", "charPipeline/texPalette/texPalette.c"),
            LibObject(Matching, "charPipeline/lighting/light.c", "dolphin", "charPipeline/lighting/light.c"),
            LibObject(Matching, "charPipeline/geoPalette/geoPalette.c", "dolphin", "charPipeline/geoPalette/geoPalette.c"),
            LibObject(Matching, "charPipeline/geoPalette/displayObject.c", "dolphin", "charPipeline/geoPalette/displayObject.c"),
            LibObject(Matching, "charPipeline/skinning/SKNControl.c", "dolphin", "charPipeline/skinning/SKNControl.c", extra_cflags=["-inline deferred"]),
            LibObject(Matching, "charPipeline/skinning/SKNMath.c", "dolphin", "charPipeline/skinning/SKNMath.c"),
            LibObject(Matching, "charPipeline/skinning/SKNStats.c", "dolphin", "charPipeline/skinning/SKNStats.c"),
            LibObject(Matching, "charPipeline/skinning/GQRSetup.c", "dolphin", "charPipeline/skinning/GQRSetup.c"),
            LibObject(Matching, "charPipeline/control/control.c", "dolphin", "charPipeline/control/control.c", extra_cflags=["-fp_contract on", "-opt level=3"]),
            LibObject(Matching, "charPipeline/anim/animPipe.c", "dolphin", "charPipeline/anim/animPipe.c", extra_cflags=["-fp_contract on", "-inline deferred"]),
            LibObject(Matching, "charPipeline/actor/actorAnim.c", "dolphin", "charPipeline/actor/actorAnim.c"),
            LibObject(Matching, "charPipeline/actor/boneAnim.c", "dolphin", "charPipeline/actor/boneAnim.c"),
            LibObject(Matching, "charPipeline/actor/actor.c", "dolphin", "charPipeline/actor/actor.c"),
            LibObject(Matching, "charPipeline/anim/animBank.c", "dolphin", "charPipeline/anim/animBank.c"),
            LibObject(Matching, "charPipeline/fileCache/fileCache.c", "dolphin", "charPipeline/fileCache/fileCache.c"),
        ],
    },
    DolphinLib("support", [
        LibObject(Matching, "dolphin/support/List.c", "dolphin", "support/List.c"),
        LibObject(Matching, "dolphin/support/string.c", "dolphin", "support/string.c"),
        LibObject(Matching, "dolphin/support/Tree.c", "dolphin", "support/Tree.c"),
    ]),
    {
        "lib": "libjpeg",
        "mw_version": config.linker_version,
        "cflags": [*cflags_base, "-O4,p", "-inline deferred,auto", "-fp_contract on", "-str reuse,readonly", "-i libs/libjpeg/include"],
        "progress_category": "lib",
        "objects": [
            LibObject(Matching, "libjpeg/jcapimin.c", "libjpeg", "jcapimin.c"),
            LibObject(Matching, "libjpeg/jcapistd.c", "libjpeg", "jcapistd.c"),
            LibObject(Matching, "libjpeg/jccoefct.c", "libjpeg", "jccoefct.c"),
            LibObject(Matching, "libjpeg/jccolor.c", "libjpeg", "jccolor.c"),
            LibObject(Matching, "libjpeg/jcdctmgr.c", "libjpeg", "jcdctmgr.c"),
            LibObject(Matching, "libjpeg/jcinit.c", "libjpeg", "jcinit.c"),
            LibObject(Matching, "libjpeg/jcmainct.c", "libjpeg", "jcmainct.c"),
            LibObject(Matching, "libjpeg/jcmarker.c", "libjpeg", "jcmarker.c"),
            LibObject(Matching, "libjpeg/jcmaster.c", "libjpeg", "jcmaster.c"),
            LibObject(Matching, "libjpeg/jcomapi.c", "libjpeg", "jcomapi.c"),
            LibObject(Matching, "libjpeg/jcparam.c", "libjpeg", "jcparam.c"),
            LibObject(MatchingFor("GKDP01"), "libjpeg/jcphuff.c", "libjpeg", "jcphuff.c"),
            LibObject(Matching, "libjpeg/jcprepct.c", "libjpeg", "jcprepct.c"),
            LibObject(Matching, "libjpeg/jcsample.c", "libjpeg", "jcsample.c"),
            LibObject(Matching, "libjpeg/jdapimin.c", "libjpeg", "jdapimin.c"),
            LibObject(Matching, "libjpeg/jdapistd.c", "libjpeg", "jdapistd.c"),
            LibObject(Matching, "libjpeg/jdcoefct.c", "libjpeg", "jdcoefct.c"),
            LibObject(Matching, "libjpeg/jdcolor.c", "libjpeg", "jdcolor.c"),
            LibObject(Matching, "libjpeg/jddctmgr.c", "libjpeg", "jddctmgr.c"),
            LibObject(Matching, "libjpeg/jdinput.c", "libjpeg", "jdinput.c"),
            LibObject(Matching, "libjpeg/jdmainct.c", "libjpeg", "jdmainct.c"),
            LibObject(Matching, "libjpeg/jdmarker.c", "libjpeg", "jdmarker.c"),
            LibObject(Matching, "libjpeg/jdmaster.c", "libjpeg", "jdmaster.c"),
            LibObject(Matching, "libjpeg/jdmerge.c", "libjpeg", "jdmerge.c"),
            LibObject(Matching, "libjpeg/jdphuff.c", "libjpeg", "jdphuff.c"),
            LibObject(Matching, "libjpeg/jdpostct.c", "libjpeg", "jdpostct.c"),
            LibObject(Matching, "libjpeg/jdsample.c", "libjpeg", "jdsample.c"),
            LibObject(Matching, "libjpeg/jerror.c", "libjpeg", "jerror.c"),
            LibObject(Matching, "libjpeg/jfdctflt.c", "libjpeg", "jfdctflt.c"),
            LibObject(Matching, "libjpeg/jfdctfst.c", "libjpeg", "jfdctfst.c"),
            LibObject(Matching, "libjpeg/jfdctint.c", "libjpeg", "jfdctint.c"),
            LibObject(Matching, "libjpeg/jidctflt.c", "libjpeg", "jidctflt.c"),
            LibObject(Matching, "libjpeg/jidctfst.c", "libjpeg", "jidctfst.c"),
            LibObject(Matching, "libjpeg/jidctint.c", "libjpeg", "jidctint.c"),
            LibObject(Matching, "libjpeg/jidctred.c", "libjpeg", "jidctred.c"),
            LibObject(Matching, "libjpeg/jmemmgr.c", "libjpeg", "jmemmgr.c"),
            LibObject(Matching, "libjpeg/jquant1.c", "libjpeg", "jquant1.c"),
            LibObject(Matching, "libjpeg/jquant2.c", "libjpeg", "jquant2.c"),
            LibObject(Matching, "libjpeg/jutils.c", "libjpeg", "jutils.c"),
            LibObject(Matching, "libjpeg/jmemcpp.c", "libjpeg", "jmemcpp.c"),
            LibObject(Matching, "libjpeg/example.c", "libjpeg", "example.c"),
            LibObject(Matching, "libjpeg/jdhuff-nin.c", "libjpeg", "jdhuff-nin.c"),
            LibObject(Matching, "libjpeg/jchuff-nin.c", "libjpeg", "jchuff-nin.c"),
        ],
    },
    {
        "lib": "OdemuExi2",
        "mw_version": "GC/1.2.5",
        "cflags": cflags_dolphin,
        "progress_category": "sdk",
        "objects": [
            LibObject(Matching, "OdemuExi2/DebuggerDriver.c", "OdemuExi2", "DebuggerDriver.c"),
        ],
    },
    DolphinLib("amcstubs", [
        LibObject(Matching, "dolphin/amcstubs/AmcExi2Stubs.c", "dolphin", "amcstubs/AmcExi2Stubs.c"),
    ]),
    DolphinLib("odenotstub", [
        LibObject(Matching, "dolphin/odenotstub/odenotstub.c", "dolphin", "odenotstub/odenotstub.c"),
    ]),
    DolphinLib("exi", [
        LibObject(MatchingFor("GKDP01"), "dolphin/exi/EXIBios.c", "dolphin", "exi/EXIBios.c"),
        LibObject(Matching, "dolphin/exi/EXIUart.c", "dolphin", "exi/EXIUart.c"),
    ]),
    DolphinLib("si", [
        LibObject(Matching, "dolphin/si/SIBios.c", "dolphin", "si/SIBios.c"),
        LibObject(Matching, "dolphin/si/SISamplingRate.c", "dolphin", "si/SISamplingRate.c"),
    ]),
]



# Optional callback to adjust link order. This can be used to add, remove, or reorder objects.
# This is called once per module, with the module ID and the current link order.
#
# For example, this adds "dummy.c" to the end of the DOL link order if configured with --non-matching.
# "dummy.c" *must* be configured as a Matching (or Equivalent) object in order to be linked.
def link_order_callback(module_id: int, objects: List[str]) -> List[str]:
    # Don't modify the link order for matching builds
    if not config.non_matching:
        return objects
    if module_id == 0:  # DOL
        return objects + ["dummy.c"]
    return objects


# Uncomment to enable the link order callback.
# config.link_order_callback = link_order_callback


# Optional extra categories for progress tracking
# Adjust as desired for your project
config.progress_categories = [
    ProgressCategory("game", "Game Code"),
    ProgressCategory("sdk", "SDK Code"),
    ProgressCategory("lib", "Middleware (MusyX, libjpeg, charPipeline)"),
]
config.progress_each_module = args.verbose
# Optional extra arguments to `objdiff-cli report generate`
config.progress_report_args = [
    # Marks relocations as mismatching if the target value is different
    # Default is "functionRelocDiffs=none", which is most lenient
    # "--config functionRelocDiffs=data_value",
]

if args.mode == "configure":
    # Write build.ninja and objdiff.json
    generate_build(config)
elif args.mode == "progress":
    # Print progress information
    calculate_progress(config)
else:
    sys.exit("Unknown mode: " + args.mode)
