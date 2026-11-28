from pathlib import Path
import struct, hashlib, subprocess
src=Path('/mnt/data/Timestone(20261127-190802).asi'); b=bytearray(src.read_bytes()); base=0x3bd2f0000
assert hashlib.sha256(b).hexdigest()=='f79270e37a0b22690ad9e8387828c4c7ab15202f4975f1640a64bf71d91759e3'
pe=struct.unpack_from('<I',b,0x3c)[0]; opt=pe+24; sec=opt+struct.unpack_from('<H',b,pe+20)[0]
sections={}
for i in range(struct.unpack_from('<H',b,pe+6)[0]):
 h=sec+i*40; name=b[h:h+8].rstrip(b'\0').decode(); vs,va,rs,raw=struct.unpack_from('<4I',b,h+8); sections[name]=(h,vs,va,rs,raw)
def off(addr):
 r=addr-base
 for h,vs,va,rs,raw in sections.values():
  if va<=r<va+min(vs,rs): return raw+r-va
 raise ValueError(hex(addr))
def patch_rel(addr,n,old,new):
 o=off(addr); assert struct.unpack_from('<i',b,o+n-4)[0]==old-(addr+n),(hex(addr),b[o:o+n].hex()); struct.pack_into('<i',b,o+n-4,new-(addr+n))
symbols={l.split()[-1]:int(l.split()[0],16) for l in subprocess.check_output(['nm','-n','/tmp/replayfix.elf'],text=True).splitlines() if len(l.split())==3}
code=Path('/tmp/replayfix.bin').read_bytes(); start=symbols['startup']; o=off(start); assert not any(b[o:o+len(code)]); b[o:o+len(code)]=code
assert b[off(0x3bd2ff482)]==0xe8
patch_rel(0x3bd2ff482,5,0x3bd2fdd50,start)
for addr,n,old,new in [(0x3bdc2e194,7,0x3bdc30128,'parent_path'),(0x3bdc2e1a0,7,0x3bdc30132,'replay_path'),(0x3bdc2e1ac,7,0x3bdc30000,'replay_prefix'),(0x3bdc2ebdc,7,0x3bdc30132,'replay_path')]: patch_rel(addr,n,old,symbols[new])
# Extend existing sorted x64 exception table using its zero-filled raw padding.
h,vs,va,rs,raw=sections['.pdata']; assert vs==0xcd44 and vs+12<=rs and not any(b[raw+vs:raw+vs+12]); assert struct.unpack_from('<II',b,opt+112+3*8)==(va,vs)
struct.pack_into('<III',b,raw+vs,start-base,symbols['startup_end']-base,symbols['unwind_data']-base)
struct.pack_into('<I',b,h+8,vs+12); struct.pack_into('<I',b,opt+112+3*8+4,vs+12)
# PE checksum not required for user-mode DLL; original checksum is checked and cleared if present.
struct.pack_into('<I',b,opt+64,0)
assert struct.unpack_from('<I',b,sections['.ares'][0]+36)[0]&0xe0000000==0xe0000000
out=Path('/mnt/data/Timestone.asi');out.write_bytes(b)
print(out,len(b),hashlib.sha256(b).hexdigest())
