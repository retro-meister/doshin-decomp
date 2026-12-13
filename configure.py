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
]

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

# Project
config.config_path = Path("config") / config.version / "config.yml"
config.check_sha_path = Path("config") / config.version / "build.sha1"
config.asflags = [
    "-mgekko",
    "--strip-local-absolute",
    "-I include",
    f"-I build/{config.version}/include",
    f"--defsym BUILD_VERSION={version_num}",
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
    "-fp_contract on",
    "-str reuse",
    "-multibyte",  # For Wii compilers, replace with `-enc SJIS`
    "-i include",
    "-i include/PowerPC_EABI_Support/Msl/MSL_C/MSL_Common",
    "-i include/PowerPC_EABI_Support/Msl/MSL_C++/MSL_Common",
    f"-i build/{config.version}/include",
    f"-DBUILD_VERSION={version_num}",
    f"-DVERSION_{config.version}",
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
    "-str reuse,pool,readonly",
    "-inline deferred,auto",
]

# Dolphin SDK (December 2001, same as Super Mario Sunshine)
cflags_dolphin = [
    *cflags_base,
    "-O4,p",
    "-inline auto",
    "-fp_contract off",
]

# Game code
cflags_doshin = [
    *cflags_base,
    "-lang=c++",
    "-O4,p",
    "-inline deferred",
    "-RTTI on",
    "-str reuse,readonly",
]

# REL flags
cflags_rel = [
    *cflags_base,
    "-sdata 0",
    "-sdata2 0",
]

config.linker_version = "GC/1.2.5"


# Helper function for Dolphin libraries
def DolphinLib(lib_name: str, objects: List[Object]) -> Dict[str, Any]:
    return {
        "lib": lib_name,
        "mw_version": "GC/1.2.5n",
        "cflags": cflags_dolphin,
        "progress_category": "sdk",
        "objects": objects,
    }


# mtx was built with 1.2.5 rather than 1.2.5n (same as SMS)
def DolphinLibNP(lib_name: str, objects: List[Object]) -> Dict[str, Any]:
    return {
        "lib": lib_name,
        "mw_version": "GC/1.2.5",
        "cflags": cflags_dolphin,
        "progress_category": "sdk",
        "objects": objects,
    }


# Helper function for REL script objects
def Rel(lib_name: str, objects: List[Object]) -> Dict[str, Any]:
    return {
        "lib": lib_name,
        "mw_version": "GC/1.3.2",
        "cflags": cflags_rel,
        "progress_category": "game",
        "objects": objects,
    }


Matching = True                   # Object matches and should be linked
NonMatching = False               # Object does not match and should not be linked
Equivalent = config.non_matching  # Object should be linked when configured with --non-matching


# Object is only matching for specific versions
def MatchingFor(*versions):
    return config.version in versions


config.warn_missing_config = True
config.warn_missing_source = False
config.libs = [
    {
        "lib": "Kyojin",
        "mw_version": config.linker_version,
        "cflags": cflags_doshin,
        "progress_category": "game",
        "objects": [
            Object(NonMatching, "Kyojin/main.cpp"),
            Object(NonMatching, "Kyojin/hiodev.cpp"),
            Object(NonMatching, "Kyojin/txtstream.cpp"),
            Object(NonMatching, "Kyojin/gfx.cpp"),
            Object(NonMatching, "Kyojin/node.cpp"),
            Object(NonMatching, "Kyojin/stream.cpp"),
            Object(NonMatching, "Kyojin/sys.cpp"),
            Object(NonMatching, "Kyojin/cubesys.cpp"),
            Object(NonMatching, "Kyojin/cubegfx.cpp"),
            Object(NonMatching, "Kyojin/map.cpp"),
            Object(NonMatching, "Kyojin/dosh.cpp"),
            Object(NonMatching, "Kyojin/anim.cpp"),
            Object(NonMatching, "Kyojin/human.cpp"),
            Object(NonMatching, "Kyojin/biped.cpp"),
            Object(NonMatching, "Kyojin/water.cpp"),
            Object(NonMatching, "Kyojin/debug.cpp"),
            Object(NonMatching, "Kyojin/object.cpp"),
            Object(NonMatching, "Kyojin/shapes.cpp"),
            Object(NonMatching, "Kyojin/sky.cpp"),
            Object(NonMatching, "Kyojin/town.cpp"),
            Object(NonMatching, "Kyojin/game.cpp"),
            Object(NonMatching, "Kyojin/shadow.cpp"),
            Object(NonMatching, "Kyojin/doshfx.cpp"),
            Object(NonMatching, "Kyojin/lod.cpp"),
            Object(NonMatching, "Kyojin/norty.cpp"),
            Object(NonMatching, "Kyojin/disaster.cpp"),
            Object(NonMatching, "Kyojin/effect.cpp"),
            Object(NonMatching, "Kyojin/flock.cpp"),
            Object(NonMatching, "Kyojin/sound.cpp"),
            Object(NonMatching, "Kyojin/overlay.cpp"),
            Object(NonMatching, "Kyojin/titles.cpp"),
            Object(NonMatching, "Kyojin/THPSimple.c"),
            Object(NonMatching, "Kyojin/THPDraw.c"),
            Object(NonMatching, "Kyojin/THPPlay.c"),
            Object(NonMatching, "Kyojin/monscreen.cpp"),
            Object(NonMatching, "Kyojin/phoscreen.cpp"),
            Object(NonMatching, "Kyojin/showmsg.cpp"),
            Object(NonMatching, "Kyojin/stats.cpp"),
            Object(NonMatching, "Kyojin/sodoru.cpp"),
            Object(NonMatching, "Kyojin/chart.cpp"),
            Object(NonMatching, "Kyojin/comments.cpp"),
            Object(NonMatching, "Kyojin/msgdata.cpp"),
            Object(NonMatching, "Kyojin/msgdataEU.cpp"),
        ],
    },
    {
        "lib": "TRK_MINNOW_DOLPHIN",
        "mw_version": config.linker_version,
        "cflags": cflags_runtime,
        "progress_category": "sdk",
        "objects": [
            Object(NonMatching, "TRK_MINNOW_DOLPHIN/mainloop.c"),
            Object(NonMatching, "TRK_MINNOW_DOLPHIN/nubevent.c"),
            Object(NonMatching, "TRK_MINNOW_DOLPHIN/nubinit.c"),
            Object(NonMatching, "TRK_MINNOW_DOLPHIN/msg.c"),
            Object(NonMatching, "TRK_MINNOW_DOLPHIN/msgbuf.c"),
            Object(NonMatching, "TRK_MINNOW_DOLPHIN/serpoll.c"),
            Object(NonMatching, "TRK_MINNOW_DOLPHIN/usr_put.c"),
            Object(NonMatching, "TRK_MINNOW_DOLPHIN/dispatch.c"),
            Object(NonMatching, "TRK_MINNOW_DOLPHIN/msghndlr.c"),
            Object(NonMatching, "TRK_MINNOW_DOLPHIN/support.c"),
            Object(NonMatching, "TRK_MINNOW_DOLPHIN/mutex_TRK.c"),
            Object(NonMatching, "TRK_MINNOW_DOLPHIN/notify.c"),
            Object(NonMatching, "TRK_MINNOW_DOLPHIN/flush_cache.c"),
            Object(NonMatching, "TRK_MINNOW_DOLPHIN/mem_TRK.c"),
            Object(NonMatching, "TRK_MINNOW_DOLPHIN/targimpl.c"),
            Object(NonMatching, "TRK_MINNOW_DOLPHIN/dolphin_trk.c"),
            Object(NonMatching, "TRK_MINNOW_DOLPHIN/mpc_7xx_603e.c"),
            Object(NonMatching, "TRK_MINNOW_DOLPHIN/main_TRK.c"),
            Object(NonMatching, "TRK_MINNOW_DOLPHIN/dolphin_trk_glue.c"),
            Object(NonMatching, "TRK_MINNOW_DOLPHIN/targcont.c"),
            Object(NonMatching, "TRK_MINNOW_DOLPHIN/__exception.s"),
        ],
    },
    {
        "lib": "Runtime.PPCEABI.H",
        "mw_version": config.linker_version,
        "cflags": cflags_runtime,
        "progress_category": "sdk",
        "objects": [
            Object(NonMatching, "Runtime.PPCEABI.H/__va_arg.c"),
            Object(NonMatching, "Runtime.PPCEABI.H/global_destructor_chain.c"),
            Object(NonMatching, "Runtime.PPCEABI.H/NewMore.cp"),
            Object(NonMatching, "Runtime.PPCEABI.H/NMWException.cp"),
            Object(NonMatching, "Runtime.PPCEABI.H/ptmf.c"),
            Object(NonMatching, "Runtime.PPCEABI.H/ExceptionPPC.cp"),
            Object(NonMatching, "Runtime.PPCEABI.H/setjmp.c"),
            Object(NonMatching, "Runtime.PPCEABI.H/runtime.c"),
            Object(NonMatching, "Runtime.PPCEABI.H/__init_cpp_exceptions.cpp"),
            Object(NonMatching, "Runtime.PPCEABI.H/__mem.c"),
        ],
    },
    {
        "lib": "MSL_C",
        "mw_version": config.linker_version,
        "cflags": cflags_runtime,
        "progress_category": "sdk",
        "objects": [
            Object(NonMatching, "MSL_C/ansi_files.c"),
            Object(NonMatching, "MSL_C/locale.c"),
            Object(NonMatching, "MSL_C/abort_exit.c"),
            Object(NonMatching, "MSL_C/errno.c"),
            Object(NonMatching, "MSL_C/ansi_fp.c"),
            Object(NonMatching, "MSL_C/arith.c"),
            Object(NonMatching, "MSL_C/buffer_io.c"),
            Object(NonMatching, "MSL_C/critical_regions.ppc_eabi.c"),
            Object(NonMatching, "MSL_C/ctype.c"),
            Object(NonMatching, "MSL_C/direct_io.c"),
            Object(NonMatching, "MSL_C/mbstring.c"),
            Object(NonMatching, "MSL_C/mem.c"),
            Object(NonMatching, "MSL_C/mem_funcs.c"),
            Object(NonMatching, "MSL_C/misc_io.c"),
            Object(NonMatching, "MSL_C/printf.c"),
            Object(NonMatching, "MSL_C/rand.c"),
            Object(NonMatching, "MSL_C/scanf.c"),
            Object(NonMatching, "MSL_C/signal.c"),
            Object(NonMatching, "MSL_C/string.c"),
            Object(NonMatching, "MSL_C/strtold.c"),
            Object(NonMatching, "MSL_C/strtoul.c"),
            Object(NonMatching, "MSL_C/float.c"),
            Object(NonMatching, "MSL_C/sysenv.c"),
            Object(NonMatching, "MSL_C/uart_console_io.c"),
            Object(NonMatching, "MSL_C/wchar_io.c"),
            Object(NonMatching, "MSL_C/e_asin.c"),
            Object(NonMatching, "MSL_C/e_pow.c"),
            Object(NonMatching, "MSL_C/fminmaxdim.c"),
            Object(NonMatching, "MSL_C/s_copysign.c"),
            Object(NonMatching, "MSL_C/s_frexp.c"),
            Object(NonMatching, "MSL_C/s_ldexp.c"),
            Object(NonMatching, "MSL_C/w_pow.c"),
            Object(NonMatching, "MSL_C/hyperbolicsf.c"),
            Object(NonMatching, "MSL_C/inverse_trig.c"),
            Object(NonMatching, "MSL_C/roundingf.c"),
            Object(NonMatching, "MSL_C/trigf.c"),
            Object(NonMatching, "MSL_C/common_float_tables.c"),
            Object(NonMatching, "MSL_C/math_inlines.c"),
            Object(NonMatching, "MSL_C/exponentialsf.c"),
        ],
    },
    {
        "lib": "musyx",
        "mw_version": config.linker_version,
        "cflags": cflags_dolphin,
        "progress_category": "lib",
        "objects": [
            Object(NonMatching, "musyx/runtime/seq.c"),
            Object(NonMatching, "musyx/runtime/synth.c"),
            Object(NonMatching, "musyx/runtime/seq_api.c"),
            Object(NonMatching, "musyx/runtime/snd_synthapi.c"),
            Object(NonMatching, "musyx/runtime/stream.c"),
            Object(NonMatching, "musyx/runtime/synthdata.c"),
            Object(NonMatching, "musyx/runtime/synthmacros.c"),
            Object(NonMatching, "musyx/runtime/synthvoice.c"),
            Object(NonMatching, "musyx/runtime/synth_ac.c"),
            Object(NonMatching, "musyx/runtime/synth_dbtab.c"),
            Object(NonMatching, "musyx/runtime/synth_adsr.c"),
            Object(NonMatching, "musyx/runtime/synth_vsamples.c"),
            Object(NonMatching, "musyx/runtime/s_data.c"),
            Object(NonMatching, "musyx/runtime/hw_dspctrl.c"),
            Object(NonMatching, "musyx/runtime/hw_volconv.c"),
            Object(NonMatching, "musyx/runtime/snd3d.c"),
            Object(NonMatching, "musyx/runtime/snd_init.c"),
            Object(NonMatching, "musyx/runtime/snd_math.c"),
            Object(NonMatching, "musyx/runtime/snd_midictrl.c"),
            Object(NonMatching, "musyx/runtime/snd_service.c"),
            Object(NonMatching, "musyx/runtime/hardware.c"),
            Object(NonMatching, "musyx/runtime/dsp_import.c"),
            Object(NonMatching, "musyx/runtime/hw_aramdma.c"),
            Object(NonMatching, "musyx/runtime/hw_dolphin.c"),
            Object(NonMatching, "musyx/runtime/hw_memory.c"),
        ],
    },
    DolphinLib("thp", [
        Object(NonMatching, "dolphin/thp/THPDec.c"),
        Object(NonMatching, "dolphin/thp/THPAudio.c"),
    ]),
    DolphinLib("vi", [
        Object(NonMatching, "dolphin/vi/vi.c"),
    ]),
    DolphinLib("ai", [
        Object(NonMatching, "dolphin/ai/ai.c"),
    ]),
    DolphinLib("ar", [
        Object(NonMatching, "dolphin/ar/ar.c"),
        Object(NonMatching, "dolphin/ar/arq.c"),
    ]),
    DolphinLib("base", [
        Object(NonMatching, "dolphin/base/PPCArch.c"),
    ]),
    DolphinLib("card", [
        Object(NonMatching, "dolphin/card/CARDBios.c"),
        Object(NonMatching, "dolphin/card/CARDUnlock.c"),
        Object(NonMatching, "dolphin/card/CARDRdwr.c"),
        Object(NonMatching, "dolphin/card/CARDBlock.c"),
        Object(NonMatching, "dolphin/card/CARDDir.c"),
        Object(NonMatching, "dolphin/card/CARDCheck.c"),
        Object(NonMatching, "dolphin/card/CARDMount.c"),
        Object(NonMatching, "dolphin/card/CARDFormat.c"),
        Object(NonMatching, "dolphin/card/CARDOpen.c"),
        Object(NonMatching, "dolphin/card/CARDCreate.c"),
        Object(NonMatching, "dolphin/card/CARDRead.c"),
        Object(NonMatching, "dolphin/card/CARDWrite.c"),
        Object(NonMatching, "dolphin/card/CARDDelete.c"),
        Object(NonMatching, "dolphin/card/CARDStat.c"),
        Object(NonMatching, "dolphin/card/CARDRename.c"),
        Object(NonMatching, "dolphin/card/CARDNet.c"),
    ]),
    DolphinLib("db", [
        Object(NonMatching, "dolphin/db/db.c"),
    ]),
    DolphinLib("dsp", [
        Object(NonMatching, "dolphin/dsp/dsp.c"),
        Object(NonMatching, "dolphin/dsp/dsp_debug.c"),
        Object(NonMatching, "dolphin/dsp/dsp_task.c"),
    ]),
    DolphinLib("dvd", [
        Object(NonMatching, "dolphin/dvd/dvdlow.c"),
        Object(NonMatching, "dolphin/dvd/dvdfs.c"),
        Object(NonMatching, "dolphin/dvd/dvd.c"),
        Object(NonMatching, "dolphin/dvd/dvdqueue.c"),
        Object(NonMatching, "dolphin/dvd/dvderror.c"),
        Object(NonMatching, "dolphin/dvd/fstload.c"),
    ]),
    DolphinLib("gx", [
        Object(NonMatching, "dolphin/gx/GXInit.c"),
        Object(NonMatching, "dolphin/gx/GXFifo.c"),
        Object(NonMatching, "dolphin/gx/GXAttr.c"),
        Object(NonMatching, "dolphin/gx/GXMisc.c"),
        Object(NonMatching, "dolphin/gx/GXGeometry.c"),
        Object(NonMatching, "dolphin/gx/GXFrameBuf.c"),
        Object(NonMatching, "dolphin/gx/GXLight.c"),
        Object(NonMatching, "dolphin/gx/GXTexture.c"),
        Object(NonMatching, "dolphin/gx/GXBump.c"),
        Object(NonMatching, "dolphin/gx/GXTev.c"),
        Object(NonMatching, "dolphin/gx/GXPixel.c"),
        Object(NonMatching, "dolphin/gx/GXDraw.c"),
        Object(NonMatching, "dolphin/gx/GXStubs.c"),
        Object(NonMatching, "dolphin/gx/GXDisplayList.c"),
        Object(NonMatching, "dolphin/gx/GXTransform.c"),
        Object(NonMatching, "dolphin/gx/GXPerf.c"),
    ]),
    DolphinLib("hio", [
        Object(NonMatching, "dolphin/hio/hio.c"),
    ]),
    DolphinLibNP("mtx", [
        Object(Matching, "dolphin/mtx/mtx.c"),
        Object(Matching, "dolphin/mtx/mtxvec.c"),
        Object(Matching, "dolphin/mtx/mtx44.c"),
        Object(Matching, "dolphin/mtx/vec.c"),
        Object(Matching, "dolphin/mtx/quat.c"),
        Object(Matching, "dolphin/mtx/psmtx.c"),
    ]),
    DolphinLib("os", [
        Object(NonMatching, "dolphin/os/OS.c"),
        Object(NonMatching, "dolphin/os/OSAlarm.c"),
        Object(NonMatching, "dolphin/os/OSAlloc.c"),
        Object(NonMatching, "dolphin/os/OSArena.c"),
        Object(NonMatching, "dolphin/os/OSAudioSystem.c"),
        Object(NonMatching, "dolphin/os/OSCache.c"),
        Object(NonMatching, "dolphin/os/OSContext.c"),
        Object(NonMatching, "dolphin/os/OSError.c"),
        Object(NonMatching, "dolphin/os/OSFont.c"),
        Object(NonMatching, "dolphin/os/OSInterrupt.c"),
        Object(NonMatching, "dolphin/os/OSLink.c"),
        Object(NonMatching, "dolphin/os/OSMemory.c"),
        Object(NonMatching, "dolphin/os/OSMutex.c"),
        Object(NonMatching, "dolphin/os/OSReboot.c"),
        Object(NonMatching, "dolphin/os/OSReset.c"),
        Object(NonMatching, "dolphin/os/OSResetSW.c"),
        Object(NonMatching, "dolphin/os/OSRtc.c"),
        Object(NonMatching, "dolphin/os/OSStopwatch.c"),
        Object(NonMatching, "dolphin/os/OSSync.c"),
        Object(NonMatching, "dolphin/os/OSThread.c"),
        Object(NonMatching, "dolphin/os/OSTime.c"),
        Object(NonMatching, "dolphin/os/__start.c"),
        Object(NonMatching, "dolphin/os/__ppc_eabi_init.cpp"),
    ]),
    DolphinLib("pad", [
        Object(NonMatching, "dolphin/pad/Padclamp.c"),
        Object(NonMatching, "dolphin/pad/Pad.c"),
    ]),
    {
        "lib": "charPipeline",
        "mw_version": "GC/1.2.5n",
        "cflags": cflags_dolphin,
        "progress_category": "lib",
        "objects": [
            Object(NonMatching, "charPipeline/shader/shaderResManage.c"),
            Object(NonMatching, "charPipeline/shader/shaderExecute.c"),
            Object(NonMatching, "charPipeline/shader/shaderSetTEV.c"),
            Object(NonMatching, "charPipeline/shader/shaderTCInternals.c"),
            Object(NonMatching, "charPipeline/shader/shader.c"),
            Object(NonMatching, "charPipeline/geoPalette/normalTable.c"),
            Object(NonMatching, "charPipeline/texPalette/texPalette.c"),
            Object(NonMatching, "charPipeline/lighting/light.c"),
            Object(NonMatching, "charPipeline/geoPalette/geoPalette.c"),
            Object(NonMatching, "charPipeline/geoPalette/displayObject.c"),
            Object(NonMatching, "charPipeline/skinning/SKNControl.c"),
            Object(NonMatching, "charPipeline/skinning/SKNMath.c"),
            Object(NonMatching, "charPipeline/skinning/SKNStats.c"),
            Object(NonMatching, "charPipeline/skinning/GQRSetup.c"),
            Object(NonMatching, "charPipeline/control/control.c"),
            Object(NonMatching, "charPipeline/anim/animPipe.c"),
            Object(NonMatching, "charPipeline/actor/actorAnim.c"),
            Object(NonMatching, "charPipeline/actor/boneAnim.c"),
            Object(NonMatching, "charPipeline/actor/actor.c"),
            Object(NonMatching, "charPipeline/anim/animBank.c"),
            Object(NonMatching, "charPipeline/fileCache/fileCache.c"),
        ],
    },
    DolphinLib("support", [
        Object(NonMatching, "dolphin/support/List.c"),
        Object(NonMatching, "dolphin/support/string.c"),
        Object(NonMatching, "dolphin/support/Tree.c"),
    ]),
    {
        "lib": "libjpeg",
        "mw_version": config.linker_version,
        "cflags": cflags_dolphin,
        "progress_category": "lib",
        "objects": [
            Object(NonMatching, "libjpeg/jcapimin.c"),
            Object(NonMatching, "libjpeg/jcapistd.c"),
            Object(NonMatching, "libjpeg/jccoefct.c"),
            Object(NonMatching, "libjpeg/jccolor.c"),
            Object(NonMatching, "libjpeg/jcdctmgr.c"),
            Object(NonMatching, "libjpeg/jcinit.c"),
            Object(NonMatching, "libjpeg/jcmainct.c"),
            Object(NonMatching, "libjpeg/jcmarker.c"),
            Object(NonMatching, "libjpeg/jcmaster.c"),
            Object(NonMatching, "libjpeg/jcomapi.c"),
            Object(NonMatching, "libjpeg/jcparam.c"),
            Object(NonMatching, "libjpeg/jcphuff.c"),
            Object(NonMatching, "libjpeg/jcprepct.c"),
            Object(NonMatching, "libjpeg/jcsample.c"),
            Object(NonMatching, "libjpeg/jdapimin.c"),
            Object(NonMatching, "libjpeg/jdapistd.c"),
            Object(NonMatching, "libjpeg/jdcoefct.c"),
            Object(NonMatching, "libjpeg/jdcolor.c"),
            Object(NonMatching, "libjpeg/jddctmgr.c"),
            Object(NonMatching, "libjpeg/jdinput.c"),
            Object(NonMatching, "libjpeg/jdmainct.c"),
            Object(NonMatching, "libjpeg/jdmarker.c"),
            Object(NonMatching, "libjpeg/jdmaster.c"),
            Object(NonMatching, "libjpeg/jdmerge.c"),
            Object(NonMatching, "libjpeg/jdphuff.c"),
            Object(NonMatching, "libjpeg/jdpostct.c"),
            Object(NonMatching, "libjpeg/jdsample.c"),
            Object(NonMatching, "libjpeg/jerror.c"),
            Object(NonMatching, "libjpeg/jfdctflt.c"),
            Object(NonMatching, "libjpeg/jfdctfst.c"),
            Object(NonMatching, "libjpeg/jfdctint.c"),
            Object(NonMatching, "libjpeg/jidctflt.c"),
            Object(NonMatching, "libjpeg/jidctfst.c"),
            Object(NonMatching, "libjpeg/jidctint.c"),
            Object(NonMatching, "libjpeg/jidctred.c"),
            Object(NonMatching, "libjpeg/jmemmgr.c"),
            Object(NonMatching, "libjpeg/jquant1.c"),
            Object(NonMatching, "libjpeg/jquant2.c"),
            Object(NonMatching, "libjpeg/jutils.c"),
            Object(NonMatching, "libjpeg/jmemcpp.c"),
            Object(NonMatching, "libjpeg/example.c"),
            Object(NonMatching, "libjpeg/jdhuff-nin.c"),
            Object(NonMatching, "libjpeg/jchuff-nin.c"),
        ],
    },
    {
        "lib": "OdemuExi2",
        "mw_version": "GC/1.2.5n",
        "cflags": cflags_dolphin,
        "progress_category": "sdk",
        "objects": [
            Object(NonMatching, "OdemuExi2/DebuggerDriver.c"),
        ],
    },
    DolphinLib("amcstubs", [
        Object(NonMatching, "dolphin/amcstubs/AmcExi2Stubs.c"),
    ]),
    DolphinLib("odenotstub", [
        Object(NonMatching, "dolphin/odenotstub/odenotstub.c"),
    ]),
    DolphinLib("exi", [
        Object(NonMatching, "dolphin/exi/EXIBios.c"),
        Object(NonMatching, "dolphin/exi/EXIUart.c"),
    ]),
    DolphinLib("si", [
        Object(NonMatching, "dolphin/si/SIBios.c"),
        Object(NonMatching, "dolphin/si/SISamplingRate.c"),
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
