# RISC OS port, copyright David Sharp 2026, GPL 2
# CMake toolchain for ioquake3 on RISC OS 5 (ARMv7 with NEON: Raspberry Pi 2 and later),
# riscos-crossdev's toolchain file plus the riscos-mesa devkit's SDL2 and OpenAL.
include($ENV{RCD_DIR}/cmake/riscos.cmake)

# NEON (with VFPv3, so Cortex-A8/A9 boards still run it), tuned for the Pi 4.
# RISC OS traps unaligned accesses; the compiler never generates them by default.
set(FPU neon)
set(CMAKE_C_FLAGS_INIT "-mfpu=neon -mfloat-abi=hard -mtune=cortex-a72 -fstack-clash-protection")

# RISCOS_MIXED (ON; !Run expects it): a mixed program (riscos-crossdev
# docs/MIXED.md, riscos-mesa docs/porting/mixed.md). UnixLib, libstdc++, SDL and OpenAL are linked in as before;
# OpenGL (OSMesa), EGL, GLU and the Pi 4 GPU library are the shared libraries in
# !MesaLibs, loaded through !SharedLibs' ld-riscos/so/2, so a newer !MesaLibs
# reaches the game without a new build. The program stays an ELF (filetype &E1F).
# Only the game's own link is mixed (riscos/cmake/SDL2 adds -rdynamic to it):
# CMake's test links stay static, which this toolchain makes them anyway, as a
# -rdynamic link with no shared library on it crashes ld.
option(RISCOS_MIXED "Link riscos-mesa's libraries shared, from !MesaLibs" ON)
set(CMAKE_TRY_COMPILE_PLATFORM_VARIABLES ${CMAKE_TRY_COMPILE_PLATFORM_VARIABLES} RISCOS_MIXED)
if(RISCOS_MIXED)
  set(CMAKE_EXE_LINKER_FLAGS_INIT "")
endif()

# The devkit has no CMake package for SDL2: riscos/cmake/SDL2 describes it.
set(SDL2_DIR ${CMAKE_CURRENT_LIST_DIR}/cmake/SDL2 CACHE PATH "")
set(OPENAL_INCLUDE_DIR $ENV{RISCOS_DEVKIT}/include CACHE PATH "")
set(OPENAL_LIBRARY $ENV{RISCOS_DEVKIT}/lib/libopenal.a CACHE FILEPATH "")
