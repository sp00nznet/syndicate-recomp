#!/bin/sh
# Linux and macOS: not yet. The hosts (src/runtime/main.c) are Win32 windows on
# pcrecomp's dos32 and its presenter, and nobody has built them with mingw or
# run them under Wine. Setup.cmd on Windows is the only tested route (ROADMAP.md).
echo "Syndicate recomp: there is no Linux or macOS build yet." >&2
echo "Use Setup.cmd on Windows; ROADMAP.md tracks the port." >&2
exit 1
