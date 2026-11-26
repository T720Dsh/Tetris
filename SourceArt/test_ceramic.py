import struct
import tempfile
from pathlib import Path
import unittest
import zlib
from generate_ceramic import generate, pixels, png

class CeramicTests(unittest.TestCase):
    def test_maps_deterministic_and_channels(self):
        maps = pixels(32)
        self.assertEqual(maps,pixels(32))
        for data in maps.values(): self.assertEqual(len(data),32*32*3)
        orm = maps["ORM"]
        self.assertTrue(all(v==255 for v in orm[0::3]))
        self.assertTrue(all(v==0 for v in orm[2::3]))
        self.assertTrue(all(120<=v<=170 for v in orm[1::3]))
        self.assertTrue(all(v>=230 for v in maps["Normal"][2::3]))

    def test_png_crc_and_rgb_payload(self):
        data = pixels(16)["Normal"]
        wire = png(data,16)
        self.assertEqual(wire[:8],bytes([137,80,78,71,13,10,26,10]))
        offset, compressed, kinds = 8, b"", []
        while offset<len(wire):
            length=struct.unpack(">I",wire[offset:offset+4])[0]
            kind=wire[offset+4:offset+8]; payload=wire[offset+8:offset+8+length]
            crc=struct.unpack(">I",wire[offset+8+length:offset+12+length])[0]
            self.assertEqual(crc,zlib.crc32(kind+payload)&0xffffffff)
            kinds.append(kind)
            if kind==b"IHDR": self.assertEqual(struct.unpack(">IIBBBBB",payload),(16,16,8,2,0,0,0))
            if kind==b"IDAT": compressed+=payload
            offset+=length+12
        self.assertEqual(kinds,[b"IHDR",b"IDAT",b"IEND"])
        scan=zlib.decompress(compressed)
        self.assertEqual(b"".join(scan[y*49+1:(y+1)*49] for y in range(16)),data)

    def test_never_overwrite(self):
        with tempfile.TemporaryDirectory() as tmp:
            output=Path(tmp)/"candidate"
            generate(output,16)
            before=(output/"Ceramic_BaseColor.png").read_bytes()
            with self.assertRaises(FileExistsError): generate(output,16)
            self.assertEqual((output/"Ceramic_BaseColor.png").read_bytes(),before)
        with self.assertRaises(ValueError): pixels(0)

if __name__=="__main__": unittest.main()
