"""Original Build the Eiffel icon, rendered with antialiased vector geometry.

No external image dependencies or Blender session required. Also works as a
standalone Python script, so the checked-in source can recreate the ICO.
"""
from pathlib import Path
import math
import struct
import zlib

ROOT = Path(__file__).resolve().parents[1]
SIZES = (16, 20, 24, 32, 40, 48, 64, 96, 128, 256)
PREVIEWS = {16, 32, 48, 64, 128, 256}
TOWER = (
    ((47, 2), (53, 2), (53, 14), (47, 14)),
    ((45, 14), (55, 14), (60, 55), (40, 55)),
    ((40, 51), (50, 51), (47, 67), (31, 67)),
    ((31, 67), (47, 67), (34, 89), (12, 89)),
    ((50, 51), (60, 51), (69, 67), (53, 67)),
    ((53, 67), (69, 67), (88, 89), (66, 89)),
    ((40, 36), (60, 36), (60, 40), (40, 40)),
    ((32, 52), (68, 52), (68, 57), (32, 57)),
    ((27, 65), (73, 65), (73, 69), (27, 69)),
    # The icon keeps a symmetrical, broad foundation for legibility.
    ((10, 89), (90, 89), (90, 96), (10, 96)),
)


def png(size, rgba):
    def chunk(tag, data):
        return struct.pack('>I', len(data)) + tag + data + struct.pack('>I', zlib.crc32(tag + data) & 0xFFFFFFFF)
    rows = b''.join(b'\0' + rgba[y * size * 4:(y + 1) * size * 4] for y in range(size))
    return (b'\x89PNG\r\n\x1a\n' +
            chunk(b'IHDR', struct.pack('>IIBBBBB', size, size, 8, 6, 0, 0, 0)) +
            chunk(b'IDAT', zlib.compress(rows, 9)) + chunk(b'IEND', b''))


def inside_round(x, y, lo, hi, radius):
    cx = min(max(x, lo + radius), hi - radius)
    cy = min(max(y, lo + radius), hi - radius)
    return lo <= x <= hi and lo <= y <= hi and (x-cx)**2 + (y-cy)**2 <= radius**2


def render(size):
    aa = 4
    n = size * aa
    unit = n / 100
    hi = bytearray(n*n*4)
    for iy in range(n):
        y = (iy+.5)/unit
        # Calm charcoal gradients establish separation at taskbar icon scale.
        bg = (int(41-14*y/100), int(48-16*y/100), int(52-17*y/100), 255)
        for ix in range(n):
            x = (ix+.5)/unit
            if inside_round(x, y, 2, 98, 17):
                c = bg if inside_round(x, y, 4, 96, 15) else (122, 103, 70, 255)
                k = (iy*n+ix)*4
                hi[k:k+4] = bytes(c)

    def paint(poly, dx, dy, color):
        v = [((10 + .80*x + dx)*unit, (8 + .84*y + dy)*unit) for x, y in poly]
        for iy in range(max(0, math.floor(min(y for x,y in v))), min(n, math.ceil(max(y for x,y in v)))):
            y = iy+.5
            hits = []
            for (x1,y1),(x2,y2) in zip(v, v[1:]+v[:1]):
                if (y1<=y<y2) or (y2<=y<y1):
                    hits.append(x1+(y-y1)*(x2-x1)/(y2-y1))
            hits.sort()
            for a,b in zip(hits[::2], hits[1::2]):
                xl = max(0, math.ceil(a-.5))
                xr = min(n, math.ceil(b-.5))
                if xr > xl:
                    hi[(iy*n+xl)*4:(iy*n+xr)*4] = bytes(color)*(xr-xl)

    for p in TOWER:
        paint(p, 1.7, 2.4, (13, 16, 19, 255))
    for p in TOWER:
        paint(p, 0, 0, (244, 202, 122, 255))

    # Straight RGBA downsampling with premultiplied accumulation at the rounded edge.
    out = bytearray(size*size*4)
    for oy in range(size):
        for ox in range(size):
            total = [0,0,0,0]
            for sy in range(aa):
                for sx in range(aa):
                    k = ((oy*aa+sy)*n+ox*aa+sx)*4
                    r,g,b,a = hi[k:k+4]
                    total[0] += r*a; total[1] += g*a; total[2] += b*a; total[3] += a
            k = (oy*size+ox)*4
            if total[3]:
                out[k:k+4] = bytes([round(total[i]/total[3]) for i in range(3)] + [round(total[3]/(aa*aa))])
    return png(size, out)


def main():
    images = [(n, render(n)) for n in SIZES]
    center = ROOT / 'Build' / 'Windows'
    center.mkdir(parents=True, exist_ok=True)
    (ROOT / 'Modelle').mkdir(parents=True, exist_ok=True)
    start = 6+16*len(images)
    directory = bytearray(struct.pack('<HHH', 0, 1, len(images)))
    payload = bytearray()
    for s, d in images:
        directory.extend(struct.pack('<BBBBHHII', s % 256, s % 256, 0, 0, 1, 32, len(d), start+len(payload)))
        payload.extend(d)
        if s in PREVIEWS:
            (ROOT / 'Modelle' / f'symbol_{s}.png').write_bytes(d)
    ico = center / 'Application.ico'
    ico.write_bytes(directory+payload)
    # Verify the embedded PNG's IHDR dimensions and every icon directory record.
    data = ico.read_bytes()
    assert struct.unpack_from('<HHH', data) == (0, 1, len(SIZES))
    for i, size in enumerate(SIZES):
        w,h,_,_,planes,bits,length,offset = struct.unpack_from('<BBBBHHII', data, 6+i*16)
        assert (w or 256, h or 256, planes, bits) == (size,size,1,32)
        blob=data[offset:offset+length]
        assert blob[:8] == b'\x89PNG\r\n\x1a\n'
        assert struct.unpack_from('>II', blob, 16) == (size, size)
    print(f'EIFFEL ICON OK: {ico}, sizes {SIZES}, {len(data)} bytes')


if __name__ == '__main__':
    main()