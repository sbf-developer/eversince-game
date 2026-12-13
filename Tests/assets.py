from pathlib import Path
import struct
import math
import json
import ast

root = Path(__file__).resolve().parents[1]
project = json.loads((root / "Eversince.uproject").read_text())
assert project["Modules"][0]["Name"]=="Eversince"
for path in (root/"Tools").glob("*.py"):
    ast.parse(path.read_text())
atlas = root/"Content/Atlas"
expected = set("Hatchet Sword Bow Rifle Tether Cuff Lantern Butterfly Meadow Boat Fir Gull Inn Keep Library Maple Market Palm Ranger Rock Ship Stag Tiger Wing Wolf".split())
expected.update(f"{name}{i}" for name in ("Joint","End","Resident") for i in range(4))
assert expected == {path.stem for path in atlas.glob("*.evm")}
triangles = 0
for name in expected:
    buf = (atlas/(name+".evm")).read_bytes()
    magic,n,count = struct.unpack_from("<4sII",buf)
    assert magic==b"EVM1" and 0<n<65536 and count%3==0
    assert len(buf)==12+n*20+2*count
    for v in struct.iter_unpack("<fffBBBBHH",buf[12:12+20*n]):
        assert all(math.isfinite(a) for a in v[:3])
    indices=struct.unpack_from(f"<{count}H",buf,12+n*20)
    assert max(indices)<n
    triangles+=count//3
for name in ("surfaces","portraits","fabrics"):
    data=(atlas/(name+".jpg")).read_bytes()
    assert data.startswith(b"\xff\xd8") and data.endswith(b"\xff\xd9")
print(len(expected),"meshes,",triangles,"triangles and three texture atlases passed")
