/* compat.h - what pcrecomp's dos32 sound files (audio.c, sb.c) include for the system's
 * threads, locks and clock: on Windows, windows.h. */
#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
