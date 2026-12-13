#!/usr/bin/env python3
"""Embed web/controller.html into DriftKing/controller_html.h.
Run after editing the controller page:  python3 tools/embed_html.py"""
import os
root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
src = os.path.join(root, "web", "controller.html")
dst = os.path.join(root, "DriftKing", "controller_html.h")
html = open(src, encoding="utf-8").read()
assert ')DKHTML"' not in html
with open(dst, "w", encoding="utf-8") as f:
    f.write("// AUTO-GENERATED from web/controller.html by tools/embed_html.py - do not edit.\n")
    f.write("#pragma once\n\n")
    f.write('static const char CONTROLLER_HTML[] = R"DKHTML(' + html + ')DKHTML";\n')
print(f"wrote {dst} ({len(html.encode())} bytes)")
