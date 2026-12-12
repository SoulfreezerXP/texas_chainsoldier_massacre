import base64
import sys
from pathlib import Path

template, wasm, output = map(Path, sys.argv[1:])
source = template.read_text(encoding="utf-8")
assets = template.parent.parent / "assets"
for placeholder, path in {
    "__WASM__": wasm,
    "__PLAYER_IDLE__": assets / "player-idle.png",
    "__PLAYER_WALK__": assets / "player-walk.png",
    "__ENVIRONMENT__": assets / "environment.png",
    "__CROWD__": assets / "crowd.png",
    "__EFFECTS__": assets / "effects.png",
    "__MUSIC__": assets / "CHAINSAW OVERDRIVE.mp3",
}.items():
    assert source.count(placeholder) == 1
    source = source.replace(placeholder, base64.b64encode(path.read_bytes()).decode("ascii"))
output.write_text(source, encoding="utf-8")
