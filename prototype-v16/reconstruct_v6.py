"""Reconstruct pinned V6 from the owner's original 0.6.11 ASI; no download or execution."""
import argparse, hashlib, json, struct, zlib
from pathlib import Path
here=Path(__file__).resolve().parent
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--stock',required=True,type=Path);p.add_argument('--out',required=True,type=Path)
a=p.parse_args(); m=json.loads((here/'base_manifest.json').read_text()); stock=a.stock.read_bytes()
assert hashlib.sha256(stock).hexdigest()==m['original_sha256'], 'Wrong stock ASI'
b=zlib.decompress((here/'v6-base.delta.zlib').read_bytes()); size,count=struct.unpack_from('<II',b); out=bytearray(stock[:size]);out.extend(bytes(size-len(out)));pos=8
for _ in range(count):
 off,n=struct.unpack_from('<II',b,pos);pos+=8
 assert off+n<=size and pos+n<=len(b)
 out[off:off+n]=b[pos:pos+n];pos+=n
assert pos==len(b) and hashlib.sha256(out).hexdigest()==m['output_sha256'], 'V6 hash mismatch'
a.out.parent.mkdir(parents=True,exist_ok=True);a.out.write_bytes(out);print('V6 reconstructed:',m['output_sha256'])
