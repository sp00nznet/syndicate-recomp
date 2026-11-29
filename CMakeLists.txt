# =============================================================================
# Syndicate Plus - static recompilation hosts (64-bit, clang-cl)
#
#   py -3 run_lift.py main       # -> src/recomp/gen/main/ (also syndicate, intro)
#   build.cmd                    # -> build/main.exe, syndicate.exe, intro.exe
# One host per lifted program; each gen/ folder present gets built.
# =============================================================================
cmake_minimum_required(VERSION 3.20)
project(syndicate C CXX)

set(PCRECOMP ${CMAKE_SOURCE_DIR}/../pcrecomp CACHE PATH "pcrecomp checkout")
if(NOT EXISTS ${PCRECOMP}/runtime/dos32/dos32.c)
  message(FATAL_ERROR "pcrecomp at ${PCRECOMP} has no runtime/dos32; set -DPCRECOMP=")
endif()
if(NOT EXISTS ${PCRECOMP}/runtime/present/present.h)
  message(FATAL_ERROR "pcrecomp at ${PCRECOMP} has no runtime/present, the window (pcrecomp#213): git -C ${PCRECOMP} pull")
endif()
include(${PCRECOMP}/cmake/pcrecomp_present.cmake)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded")
if(NOT EXISTS ${PCRECOMP}/runtime/dos32/sb.c)
  message(FATAL_ERROR "pcrecomp at ${PCRECOMP} has no runtime/dos32/sb.c, the Sound Blaster (pcrecomp#220): git -C ${PCRECOMP} pull")
endif()
# The sound: Miles' AIL/32 drivers, lifted with the game, drive a Sound Blaster and its FM
# chip; sb.c is one, on ymfm's OPL3.
set(YMFM ${PCRECOMP}/third_party/ymfm)
add_library(ymfm STATIC ${YMFM}/ymfm_opl.cpp ${YMFM}/ymfm_adpcm.cpp ${YMFM}/ymfm_pcm.cpp)
target_include_directories(ymfm PUBLIC ${YMFM})
set(SOUND ${PCRECOMP}/runtime/dos32/audio.c ${PCRECOMP}/runtime/dos32/sb.c ${PCRECOMP}/runtime/dos32/opl3.cpp)

set(ANY OFF)
foreach(P main syndicate intro)
  set(G ${CMAKE_SOURCE_DIR}/src/recomp/gen/${P})
  file(GLOB GEN ${G}/recomp_*.c)
  if(NOT GEN)
    continue()
  endif()
  set(ANY ON)
  add_executable(${P} ${GEN} ${G}/image_data.c ${PCRECOMP}/runtime/dos32/dos32.c src/runtime/main.c ${SOUND})
  pcrecomp_present(${P})
  target_include_directories(${P} PRIVATE src/runtime ${G} ${PCRECOMP}/runtime/dos32 ${PCRECOMP}/runtime/recomp32)
  target_compile_definitions(${P} PRIVATE _CRT_SECURE_NO_WARNINGS RECOMP_YIELD_EVERY=256u RECOMP_DOS32_VGA
    SYND_PROG="${P}")
  set_source_files_properties(${GEN} ${G}/image_data.c PROPERTIES
    COMPILE_OPTIONS "/w;-fno-strict-aliasing;-fwrapv;/O1")
  target_link_libraries(${P} PRIVATE ymfm winmm)
endforeach()
if(NOT ANY)
  message(FATAL_ERROR "src/recomp/gen is empty: run `py -3 run_lift.py main` first")
endif()
