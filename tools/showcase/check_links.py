#!/usr/bin/env python3
"""Checks that the given Markdown files only point at files of the repository
that exist (images and relative links; web addresses and anchors are skipped),
and that the GIFs stay light (<= 3 MB). Used by the CI and make_all.sh."""
import os, re, sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
bad = 0
for md in sys.argv[1:] or ["README.md"]:
    text = open(os.path.join(ROOT, md), encoding="utf-8").read()
    refs = re.findall(r'\]\(([^)\s]+)\)', text) + re.findall(r'(?:src|href)="([^"]+)"', text)
    seen = set()
    for r in refs:
        if r in seen or re.match(r'^(https?:|mailto:|#)', r) or r.startswith("../../"):
            continue
        seen.add(r)
        path = os.path.normpath(os.path.join(ROOT, os.path.dirname(md), r.split("#")[0]))
        if not os.path.exists(path):
            print("%s: missing %s" % (md, r))
            bad += 1
        elif path.endswith(".gif") and os.path.getsize(path) > 3 * 1024 * 1024:
            print("%s: %s is over 3 MB" % (md, r))
            bad += 1
    print("%s: %d links checked" % (md, len(seen)))
sys.exit(1 if bad else 0)
