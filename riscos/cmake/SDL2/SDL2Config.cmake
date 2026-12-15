# RISC OS port, copyright David Sharp 2026, GPL 2
# SDL 2.32: riscos-mesa's, shared from !MesaLibs (RISCOS_SHARED_SDL), or linked statically.
# The devkit's SDL2 brings OpenGL through EGL and OSMesa, so those come too.
# OSMESA_LIBRARY and EGL_LIBRARY (cmake -D) link another libOSMesa.a or
# libEGL.a, e.g. ones built from riscos-mesa's source with changes.
set(_devkit $ENV{RISCOS_DEVKIT})
# riscos/sdl2/build.sh's SDL (riscos-mesa's, plus the icon bar menu's Info
# and Help) when it has been built, else the devkit's
# (RISCOS_SDL_STAGE: another build's, such as the mixed build's)
if(NOT RISCOS_SDL_STAGE)
  set(RISCOS_SDL_STAGE ${CMAKE_CURRENT_LIST_DIR}/../../../build/riscos-sdl2-r3d/stage)
endif()
get_filename_component(_sdl_stage ${RISCOS_SDL_STAGE} ABSOLUTE)
# RISCOS_SHARED_SDL (on in a mixed program): riscos-mesa's own SDL, shared from
# !MesaLibs like Mesa, so its fixes need no new build; game pads come from
# riscos/riscospads instead of an SDL driver. Off: riscos/sdl2's static SDL.
if(RISCOS_MIXED AND NOT DEFINED RISCOS_SHARED_SDL)
  set(RISCOS_SHARED_SDL ON)
endif()
if(RISCOS_SHARED_SDL)
  set(_sdl_lib ${_devkit}/lib/shared/libSDL2.so)
  set(_sdl_inc ${_devkit}/include/SDL2)
elseif(EXISTS ${_sdl_stage}/lib/libSDL2.a)
  set(_sdl_lib ${_sdl_stage}/lib/libSDL2.a)
  set(_sdl_inc ${_sdl_stage}/include/SDL2)
else()
  set(_sdl_lib ${_devkit}/lib/libSDL2.a)
  set(_sdl_inc ${_devkit}/include/SDL2)
endif()
# riscos/mesa/build.sh's libOSMesa.a (riscos-mesa 20.3.5-22 from source with
# this port's patches; the Cortex-A53 tuned one is faster on a Pi 4 too) when
# it has been built, else the devkit's
get_filename_component(_mesa_a53 ${CMAKE_CURRENT_LIST_DIR}/../../../build/mesa-r3d-a53/stage ABSOLUTE)
get_filename_component(_mesa_a72 ${CMAKE_CURRENT_LIST_DIR}/../../../build/mesa-r3d/stage ABSOLUTE)
if(RISCOS_MIXED)
  # riscos-mesa's shared libraries (lib/shared), which !MesaLibs holds
  set(OSMESA_LIBRARY ${_devkit}/lib/shared/libOSMesa.so)
  set(EGL_LIBRARY ${_devkit}/lib/shared/libEGL.so)
  set(MESA_GPU_LIBRARY ${_devkit}/lib/shared/libMesaGPU.so)
endif()
if(NOT OSMESA_LIBRARY)
  if(EXISTS ${_mesa_a53}/lib/libOSMesa.a)
    set(OSMESA_LIBRARY ${_mesa_a53}/lib/libOSMesa.a)
  elseif(EXISTS ${_mesa_a72}/lib/libOSMesa.a)
    set(OSMESA_LIBRARY ${_mesa_a72}/lib/libOSMesa.a)
  else()
    set(OSMESA_LIBRARY ${_devkit}/lib/libOSMesa.a)
  endif()
endif()
if(NOT EGL_LIBRARY)
  set(EGL_LIBRARY ${_devkit}/lib/libEGL.a)
endif()
# The Pi 4's GPU driver (Mesa 26's v3d, about 15 MB). It's used only where
# RISC3D has loaded V3DRender; elsewhere the program draws as without it.
# MESA_GPU_LIBRARY=OFF leaves it out.
if(NOT DEFINED MESA_GPU_LIBRARY)
  set(MESA_GPU_LIBRARY ${_devkit}/lib/libMesaGPU.a)
endif()
if(MESA_GPU_LIBRARY AND RISCOS_MIXED)
  set(_mesa_gpu ${MESA_GPU_LIBRARY})
elseif(MESA_GPU_LIBRARY)
  set(_mesa_gpu "-Wl,-u,riscos_mesa_gpu;${MESA_GPU_LIBRARY}")
else()
  set(_mesa_gpu "")
endif()
if(RISCOS_MIXED)
  set(_glu ${_devkit}/lib/shared/libGLU.so)
else()
  set(_glu ${_devkit}/lib/libGLU.a)
endif()
set(SDL2_VERSION 2.26.0)
set(SDL2_INCLUDE_DIRS ${_sdl_inc} ${_devkit}/include)
set(SDL2_LIBRARIES SDL2::SDL2)
if(NOT TARGET SDL2::SDL2)
  if(RISCOS_SHARED_SDL)
    add_library(SDL2::SDL2 SHARED IMPORTED)
  else()
    add_library(SDL2::SDL2 STATIC IMPORTED)
  endif()
  set_target_properties(SDL2::SDL2 PROPERTIES
    IMPORTED_LOCATION ${_sdl_lib}
    INTERFACE_INCLUDE_DIRECTORIES "${SDL2_INCLUDE_DIRS}"
    INTERFACE_COMPILE_DEFINITIONS _REENTRANT
    INTERFACE_LINK_LIBRARIES "${_glu};${EGL_LIBRARY};${OSMESA_LIBRARY};${_mesa_gpu};stdc++;${_devkit}/lib/libz.a;m;dl")
  if(RISCOS_MIXED)
    execute_process(COMMAND ${CMAKE_C_COMPILER} -print-file-name=mixed-stubs
                    OUTPUT_VARIABLE _mixed_stubs OUTPUT_STRIP_TRAILING_WHITESPACE)
    set_target_properties(SDL2::SDL2 PROPERTIES
      INTERFACE_LINK_OPTIONS "-rdynamic;-Wl,-rpath-link=${_mixed_stubs}")
  endif()
endif()
set(SDL2_FOUND TRUE)
