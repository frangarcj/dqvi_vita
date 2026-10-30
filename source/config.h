/*
 * config.h -- every path / address / size the native port depends on, in one place.
 *
 * DATA_PATH comes from CMake (-DDATA_PATH="ux0:data/dqvi/", trailing '/'); the rest is derived here.
 * The data directory is SHARED with the Unity+Mono experiment (port/): lib/, main.obb, assets/ are the same
 * files. Everything this port writes uses distinct names (log, saves) so both can coexist.
 *
 *   lib/libdq6core.so lib/libsdlib_android.so   ARMv7 NEON libs of the APK (flat, original names)
 *   main.obb                                    the untouched OBB (libdq6core fopen()s + fseek()s it)
 *   assets/filelist.bin                         AAssetManager root: the table LoadFileList() consumes
 *   pack/                                       index.bin + {meta,mesh,tex,blob}.pak   (tools/convert output)
 *   saves<slot>/                                DevInit savePath (data1..9.dat)
 *   dqvin<slot>.log, dqvin<slot>.cfg              this port's log (truncated every boot) and run cfg (slot = DQVIN_SLOT)
 */
#ifndef DQVIN_CONFIG_H
#define DQVIN_CONFIG_H

#ifndef DATA_PATH
#define DATA_PATH "ux0:data/dqvi/"
#endif

#define LIB_PATH         DATA_PATH "lib/"
#define OBB_PATH         DATA_PATH "main.obb"
#define ASSETS_PATH      DATA_PATH "assets/"
#define PACK_PATH        DATA_PATH "pack"
#ifndef DQVIN_SLOT
#define DQVIN_SLOT 1
#endif
#define DQVIN_STR2(x) #x
#define DQVIN_STR(x) DQVIN_STR2(x)
#define DQVIN_SLOT_STR    DQVIN_STR(DQVIN_SLOT)
#define SAVE_PATH        DATA_PATH "saves" DQVIN_SLOT_STR "/"
#define TRACE_PATH       DATA_PATH "trace" DQVIN_SLOT_STR "/"      /* per slot: several worktrees record/replay side by side */
#define TRACE_ON_PATH    DATA_PATH "trace" DQVIN_SLOT_STR ".on"     /* create it to record (content: optional frame count, default 600) */
#define REPLAY_ON_PATH   DATA_PATH "replay" DQVIN_SLOT_STR ".on"    /* create it to replay TRACE_PATH (see native/packet_replay.hpp) */
#define SHADER_CACHE     DATA_PATH "shader_cache"
#define LOG_FILE_PATH    DATA_PATH "dqvin" DQVIN_SLOT_STR ".log"
#define RUN_CFG_PATH     DATA_PATH "dqvin" DQVIN_SLOT_STR ".cfg"

/* Modules (fixed load addresses via kubridge). Two modules, ~3.4 MiB: libdq6core + libsdlib_android. */
#define MODULES_BASE_ADDR  0x98010000
#define MODULE_PATCH_SIZE  0x10000
#define KUSER_BLOCK_ADDR   0x9D000000

/* newlib heap (ATTRIBUTE2=12 in the SFO). Multiple of 16 MiB (Vita3K aligns blocks to the lowest set bit). */
#ifndef DQVI_HEAP_MB
#define DQVI_HEAP_MB 96     /* measured peak: ~8 MB title, ~6 MB field tests (docs: see README "Memory budget"); 96 keeps >10x headroom for battle/menus */
#endif
/* GL texture residency cap (Resources::EnforceTextureBudget, LRU of textures not drawn in the last 2 frames). */
#ifndef DQVI_TEX_BUDGET_MB
#define DQVI_TEX_BUDGET_MB 48
#endif
/* RAM left outside vitaGL's pool (thread stacks, audio, libdq6core mallocs outside the newlib heap): vitaGL takes all remaining USER_RW minus this. */
#ifndef DQVI_VGL_RAM_RESERVE_MB
#define DQVI_VGL_RAM_RESERVE_MB 24
#endif

/* Game thread: runs boot + the whole frame loop (GL context owner, libdq6core caller). */
#define GAME_THREAD_STACK  (4 * 1024 * 1024)

/* ---- screen (docs 06 §1) -------------------------------------------------------------------------
 * The game is portrait only. Logical surface = what Screen.width/height report and what every camera
 * renders into (one FBO); it is presented centred on the 960x544 display. "tablet" layout 408x544. */
#ifndef DQVI_LOGICAL_W
#define DQVI_LOGICAL_W 408
#endif
#ifndef DQVI_LOGICAL_H
#define DQVI_LOGICAL_H 544
#endif
#define DQVI_DISPLAY_W 960
#define DQVI_DISPLAY_H 544
#define DQVI_VIEW_X0   ((DQVI_DISPLAY_W - DQVI_LOGICAL_W) / 2)
#define DQVI_VIEW_Y0   ((DQVI_DISPLAY_H - DQVI_LOGICAL_H) / 2)

/* Boot parameters of libdq6core: language ENGLISH (GetLangages.Lang: 0 JA, 1 EN, 2 KO, 3 zh-TW, 4 zh-CN). DQ6's DevInit has no deviceInfo argument. */
#define DQVI_LANG         1

#endif
