"""Write a circular, transparent PNG using only the Python standard library."""
from array import array
import struct
import zlib


def write_png(path, frame):
    if len(frame) != 360 * 360 * 2:
        raise ValueError('Incomplete LCD frame')

    def chunk(kind, payload):
        return (struct.pack('>I', len(payload)) + kind + payload +
                struct.pack('>I', zlib.crc32(kind + payload)))

    rows = bytearray()
    for i, p in enumerate(array('H', frame)):
        y, x = divmod(i, 360)
        if x == 0:
            rows.append(0)
        visible = (x - 179.5)**2 + (y - 179.5)**2 <= 180**2
        rows.extend(((p >> 11) * 255 // 31, ((p >> 5) & 63) * 255 // 63,
                     (p & 31) * 255 // 31, 255 if visible else 0))
    header = struct.pack('>2I5B', 360, 360, 8, 6, 0, 0, 0)
    path.write_bytes(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', header) +
                     chunk(b'IDAT', zlib.compress(rows)) + chunk(b'IEND', b''))
