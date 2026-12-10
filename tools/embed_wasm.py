import base64
import sys
from pathlib import Path

template, wasm, output = map(Path, sys.argv[1:])
source = template.read_text(encoding="utf-8")
assert source.count("__WASM__") == 1
output.write_text(source.replace("__WASM__", base64.b64encode(wasm.read_bytes()).decode("ascii")), encoding="utf-8")
