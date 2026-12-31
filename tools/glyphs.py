#!/usr/bin/python3
"""Adds to data/glyphs.json the drawings of buttons asked for by name, taken from TuxStyle."""
import json
import pathlib
import sys

here = pathlib.Path(__file__).resolve().parent.parent
mine = here / "data/glyphs.json"
all_ = json.loads(mine.read_text())
theirs = json.loads((here.parent / "tuxstyle/tuxstyle/icons/glyphs.json").read_text())["lines"]
all_.update({name: theirs[name] for name in sys.argv[1:]})
mine.write_text(json.dumps(all_, ensure_ascii=False, sort_keys=True, separators=(",", ":")))
