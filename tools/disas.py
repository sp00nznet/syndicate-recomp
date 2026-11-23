#!/usr/bin/env python3
"""Disassemble a program's relocated image: disas.py intro|main|syndicate ADDR [COUNT]."""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
from capstone import Cs, CS_ARCH_X86, CS_MODE_32
import run_lift
rel = run_lift.PROGS[sys.argv[1]][0]
le = run_lift.LEImage(run_lift.bound_le(open(os.path.join(os.path.dirname(run_lift.__file__), 'game', rel), 'rb').read()))
img, base, objs, _ = le.build(run_lift.LOAD_BASE)
a = int(sys.argv[2], 16)
n = int(sys.argv[3]) if len(sys.argv) > 3 else 40
for i in Cs(CS_ARCH_X86, CS_MODE_32).disasm(bytes(img)[a - base:], a, count=n):
    print('%08X  %-24s %s %s' % (i.address, i.bytes.hex(), i.mnemonic, i.op_str))
