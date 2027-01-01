"""Remove only the verified TDF building collision edges, leaving all other map records exact."""
import struct
from pathlib import Path
p=Path(r'D:\BuildTheEiffel\Content\Karte\paris.bin')
b=p.read_bytes()
offset=0
for _ in range(9):
    count=struct.unpack_from('<i',b,offset)[0]
    offset+=4+4*count
count=struct.unpack_from('<i',b,offset)[0]
assert count==65779
end=offset+4+8*count
edges=[struct.unpack_from('<hhhh',b,offset+4+8*i) for i in range(count)]
expected={(433,855,413,854),(413,854,413,890),(413,890,415,1101),(415,1101,445,1102),
(580,1101,577,748),(577,748,576,1054),(569,1101,580,1101),(575,611,424,613),
(424,613,422,635),(422,635,422,712),(422,712,431,712),(431,712,431,774),
(431,774,414,774),(414,774,412,854),(412,854,433,855),(445,1102,569,1101),
(576,1054,574,748),(574,748,576,707),(576,707,563,707),(563,707,561,681),
(561,681,576,681),(576,681,575,620),(575,620,575,611)}
matched=[e for e in edges if e in expected]
assert len(matched)==23 and set(matched)==expected
kept=[e for e in edges if e not in expected]
new=b[:offset]+struct.pack('<i',len(kept))+b''.join(struct.pack('<hhhh',*e)for e in kept)+b[end:]
assert len(new)==len(b)-23*8
assert new[:offset]==b[:offset] and new[offset+4+8*len(kept):]==b[end:]
p.write_bytes(new)
assert p.read_bytes()==new
print("KZ_MAP_CLIP_EDGES_PASS removed=23 remaining=",len(kept),"all-other-bytes-identical")