#!/usr/bin/python3
"""Takes the drawings of TuxStyle, and the code that paints them, from its folder next to this one. They are only drawn there."""
import json
import pathlib
import sys

here = pathlib.Path(__file__).resolve().parent.parent
style = pathlib.Path(sys.argv[1]) if len(sys.argv) > 1 else here.parent / "tuxstyle"
sys.path.insert(0, str(style))
from tuxstyle import icons  # noqa: E402

art = {name: [svg, main] for name, svg, main in icons.drawings()}
key = lambda what: "-".join(str(part) for part in what if part is not None)  # noqa: E731
names = icons.tables()[0]
found = {name: key(what) for kind in ("files", "apps") for name, what in names[kind].items() if not name.endswith("-symbolic")}
missing = {one for one in found.values() if one not in art}
assert not missing, missing
(here / "data/icons.json").write_text(json.dumps({"names": found, "art": art}, ensure_ascii=False, separators=(",", ":"), sort_keys=True))
(here / "data/dress.js").write_text((style / "tuxstyle/web/dress.js").read_text())
print(len(found), "names,", len(art), "drawings")
