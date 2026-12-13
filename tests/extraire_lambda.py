#!/usr/bin/env python3
"""Extrait la lambda de la machine d'états de carte-bruleur.yaml et la convertit
en C++ compilable sur PC (mêmes règles de réécriture qu'ESPHome pour id())."""
import re, sys

src, dst = sys.argv[1], sys.argv[2]
txt = open(src, encoding="utf-8").read()

# substitutions
subs = {}
m = re.search(r"^substitutions:\n((?:[ #].*\n|\n)+)", txt, re.M)
for line in m.group(1).splitlines():
    mm = re.match(r'\s+(\w+):\s*"([^"]*)"', line)
    if mm:
        subs[mm.group(1)] = mm.group(2)

# lambda de la machine : bloc après le commentaire MACHINE D'ÉTATS
i = txt.index("MACHINE D'ÉTATS DE COMBUSTION - toutes")
j = txt.index("- lambda: |-", i)
lines = txt[j:].splitlines()[1:]
body = []
for l in lines:
    if l.strip() and not l.startswith(" " * 10):
        break
    body.append(l[10:])
code = "\n".join(body)
code = re.sub(r"\$\{(\w+)\}", lambda m: subs[m.group(1)], code)

globals_ = set(re.findall(r"^  - id: (\w+)[^\n]*\n    type:", txt, re.M))
code = re.sub(r"id\((\w+)\)\.", lambda m: m.group(1) + "->", code)
code = re.sub(r"id\((\w+)\)",
              lambda m: (m.group(1) + "->value()") if m.group(1) in globals_ else m.group(1), code)
open(dst, "w", encoding="utf-8").write("void machine_tick() {\n" + code + "\n}\n")
print("globals:", sorted(globals_))
