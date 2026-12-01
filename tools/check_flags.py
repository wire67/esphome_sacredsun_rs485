#!/usr/bin/env python3
"""Check that FLAGS in components/sacredsun_rs485/flags.py matches FLAG_DEFS in sacredsun_flags.h."""
import re
import sys
from pathlib import Path

d = Path(__file__).resolve().parent.parent / "components" / "sacredsun_rs485"
hdr = (d / "sacredsun_flags.h").read_text()
cpp = [(n, c.lower()) for n, c in re.findall(r'\{"(\w+)", \d, 0x[0-9A-F]{2}, FLAG_(\w+), "', hdr)]
ns = {}
exec((d / "flags.py").read_text(), ns)
if cpp != list(ns["FLAGS"]):
    print("MISMATCH between sacredsun_flags.h and flags.py")
    sys.exit(1)
print(f"OK: {len(cpp)} flags in sync")
