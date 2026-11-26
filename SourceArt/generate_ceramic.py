"""Original deterministic ceramic PBR source; Python standard library only.
Outputs candidates, never writes Content or replaces a pre-existing directory.
"""
import argparse
import hashlib
import json
import math
from pathlib import Path
import struct
import zlib

SIZE = 128

def pixels(size=SIZE):
    if not isinstance(size, int) or not 8 <= size <= 1024:
        raise ValueError("size must be 8..1024")
    height = []
    for y in range(size):
        row = []
        for x in range(size):
            # Integer-period waves tile at the repeat boundary; no global RNG.
            u, v = 2 * math.pi * x / size, 2 * math.pi * y / size
            row.append(.002 * (math.sin(13*u + 7*v) + .5*math.cos(5*u - 11*v)))
        height.append(row)
    maps = {"BaseColor": bytearray(), "Normal": bytearray(), "ORM": bytearray()}
    for y in range(size):
        for x in range(size):
            h = height[y][x]
            shade = round(224 + h * 1600)
            maps["BaseColor"].extend((shade, min(255, shade+2), min(255, shade+4)))
            dx = (height[y][(x+1)%size] - height[y][(x-1)%size]) * size / 2
            dy = (height[(y+1)%size][x] - height[(y-1)%size][x]) * size / 2
            # Tangent-space +Y normal convention (green up); UE import must verify orientation.
            nx, ny, nz = -dx, -dy, 1.0
            length = math.sqrt(nx*nx + ny*ny + nz*nz)
            maps["Normal"].extend(round((c/length*.5+.5)*255) for c in (nx,ny,nz))
            maps["ORM"].extend((255, round(145+h*1800), 0))
    return {name: bytes(data) for name, data in maps.items()}

def png(data, size):
    if len(data) != size*size*3:
        raise ValueError("RGB byte count mismatch")
    def chunk(kind, value):
        return struct.pack(">I", len(value)) + kind + value + struct.pack(">I", zlib.crc32(kind+value) & 0xffffffff)
    scan = b"".join(b"\x00" + data[y*size*3:(y+1)*size*3] for y in range(size))
    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", size,size,8,2,0,0,0))
            + chunk(b"IDAT", zlib.compress(scan,9)) + chunk(b"IEND", b""))

def generate(output, size=SIZE):
    maps = pixels(size)
    output = Path(output)
    output.mkdir(parents=True, exist_ok=False)
    assets = []
    for name, data in maps.items():
        encoded = png(data,size)
        filename = "Ceramic_" + name + ".png"
        (output/filename).write_bytes(encoded)
        assets.append({"file": filename, "sha256": hashlib.sha256(encoded).hexdigest(), "bytes": len(encoded)})
    manifest = {"schema": 1, "generator": "SourceArt/generate_ceramic.py", "size":size,
                "origin":"Original mathematical synthesis; no external samples", "visual_review":"pending",
                "channels":{"BaseColor":"RGB sRGB; multiply by piece color", "Normal":"tangent +Y; linear; verify UE orientation",
                            "ORM":"R=AO (unoccluded), G=roughness, B=metallic (0); linear"}, "assets":assets}
    (output/"manifest.json").write_text(json.dumps(manifest,indent=2),encoding="utf-8")
    return manifest

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output",type=Path)
    parser.add_argument("--size",type=int,default=SIZE)
    args = parser.parse_args()
    print(json.dumps(generate(args.output,args.size),indent=2))
