#!/usr/bin/env python3
"""
audit_fkind_indexing.py - ratchet check against direct per-fkind table indexing.

Vanilla decomp tables are sized for the 27 FTKind values (or 12 playables), so a
direct `dFoo[fkind]` read is out of bounds for a Synth fighter (a Remix fighter or
a mod fighter registered past nFTKindEnumCount). The port redirects those reads
through the fighter registry (port/fighter_registry.h); this script keeps the
remaining sites from growing.

Usage:
    python3 tools/audit_fkind_indexing.py           # compare against the baseline
    python3 tools/audit_fkind_indexing.py --update  # rewrite the baseline

Exit code 0 when the count is at or below the baseline, 1 otherwise.
"""
import argparse
import subprocess
import sys
from pathlib import Path

PROJECT_DIR = Path(__file__).resolve().parents[1]
BASELINE = PROJECT_DIR / "tools" / "fkind_indexing_baseline.txt"
PATTERN = r"[A-Za-z_][A-Za-z0-9_]*\[(fp->)?fkind\]"
# The registry seed and the reloc data are the allowed readers of the raw tables.
EXCLUDED = ("decomp/src/relocData/", "decomp/src/ft/ftport.c")


def collect():
    out = subprocess.run(
        ["grep", "-rnE", PATTERN, "decomp/src", "--include=*.c", "--include=*.h"],
        cwd=PROJECT_DIR, capture_output=True, text=True, check=False,
    )
    sites = []
    for line in out.stdout.splitlines():
        if not line or any(ex in line for ex in EXCLUDED):
            continue
        file, _, rest = line.partition(":")
        _, _, code = rest.partition(":")
        sites.append(f"{file}:{code.strip()}")
    return sorted(sites)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--update", action="store_true", help="rewrite the baseline file")
    args = parser.parse_args()

    current = collect()
    if args.update:
        BASELINE.write_text("\n".join(current) + "\n", encoding="utf-8")
        print(f"baseline updated: {len(current)} sites -> {BASELINE.relative_to(PROJECT_DIR)}")
        return 0

    baseline = [l for l in BASELINE.read_text(encoding="utf-8").splitlines() if l] if BASELINE.exists() else []
    if len(current) > len(baseline):
        print(f"FAIL: {len(current)} direct per-fkind index sites, baseline is {len(baseline)}")
        print("Route new reads through a port_fighter_* accessor (port/fighter_registry.h),")
        print("or run with --update if the site is intentional:")
        for line in [l for l in current if l not in baseline][:40]:
            print(f"  + {line}")
        return 1
    print(f"OK: {len(current)} direct per-fkind index sites (baseline {len(baseline)})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
