from pathlib import Path
import subprocess as sp, struct as st, hashlib, json, re
B=0x3bd2f0000; A=0x3bdc2e000; START=A+0x4000
import argparse, os
parser=argparse.ArgumentParser(description="Build experimental V16 over the exact verified 0.6.11 V6 binary")
parser.add_argument('--base', required=True, type=Path)
parser.add_argument('--out', required=True, type=Path)
args=parser.parse_args()
orig=args.base.resolve(); out=args.out.resolve()
os.chdir(Path(__file__).resolve().parent)
base=bytearray(orig.read_bytes()); prior=json.loads(Path('base_manifest.json').read_text())
if hashlib.sha256(base).hexdigest()!=prior['output_sha256']:
    raise SystemExit('Wrong baseline ASI. Refusing to patch.')
ext=json.loads(Path('extern_symbols.json').read_text())
# ASI 0.6.11 uses MinGW's Win64 calling convention. Payload position-independent except verified fixed game-image references.
flags=['-O2','-mabi=ms','-fpie','-fvisibility=hidden','-fno-stack-protector','-fno-builtin','-fno-asynchronous-unwind-tables','-fno-unwind-tables','-mno-red-zone','-fno-jump-tables']
sp.check_call(['gcc','-c',*flags,'v7.c','-o','v7c.o']);sp.check_call(['as','--64','v7.s','-o','v7a.o']);sp.check_call(['ld','-T','orig.ld','-o','v7.elf','v7a.o','v7c.o',*['--defsym='+k+'='+hex(v) for k,v in ext.items()]]);sp.check_call(['objcopy','-O','binary','-j','.payload','v7.elf','v7.bin'])
def symbols(f):return {l.split()[-1]:int(l.split()[0],16) for l in sp.check_output(['nm','-n',f],text=True).splitlines() if len(l.split())==3}
oldsy=json.loads(Path('baseline_symbols.json').read_text()); sy=symbols('v7.elf'); mapping={v:sy[k] for k,v in oldsy.items() if k in sy and v>=START}; assert all(k in sy for k in ['draw_hook','step_hook','frame_start_hook','resim_hook','resim_frame_hook'])
pe=st.unpack_from('<I',base,60)[0];opt=pe+24;sec=opt+st.unpack_from('<H',base,pe+20)[0];sections={}
for i in range(st.unpack_from('<H',base,pe+6)[0]):
 h=sec+i*40; name=bytes(base[h:h+8]).rstrip(b'\0').decode(); sections[name]=st.unpack_from('<4I',base,h+8)+(h,)
def off(a):
 for vs,va,rs,raw,h in sections.values():
  if va<=a-B<va+rs:return raw+a-B-va
 raise ValueError(hex(a))
changes=[]
def write(a,new,expected=None):
 o=off(a);old=bytes(base[o:o+len(new)]);assert expected is None or old==expected,(hex(a),old.hex(),expected.hex());base[o:o+len(new)]=new;changes.append([hex(a),old.hex(),new.hex()])
def call(a,t,expected):write(a,b'\xe8'+st.pack('<i',t-a-5),bytes.fromhex(expected))
# Repoint known incoming references into the replaced V6 payload.
line=re.compile(r'^\s+([0-9a-f]+):\s+((?:[0-9a-f]{2} )+)\s*(.*)$');target=re.compile(r'(?:# |^(?:j\w+|call)\s+)0x([0-9a-f]+)')
# Original .text hooks already listed in V6's port manifest; old prefix code scanned as instructions only.
for addr,old,patched in prior['patch_sites']:
 a=int(addr,16);b=bytes.fromhex(patched)
 if len(b)==5 and b[0] in (0xe8,0xe9): pos=1; sz=5
 elif len(b)>=5 and b[0]==0xe9:pos=1;sz=5
 elif len(b)==7 and b[1]==0x8d:pos=3;sz=7
 else:continue
 t=a+sz+st.unpack_from('<i',b,pos)[0]
 if t>=START and t<START+0x90000:
  assert t in mapping,(hex(a),hex(t));q=bytearray(b);st.pack_into('<i',q,pos,mapping[t]-a-sz);write(a,bytes(q),b)
for lo,hi in [(A,A+0x1359),(A+0x1400,A+0x164a),(A+0x2600,A+0x273f),(A+0x3250,A+0x33e0)]:
 for l in sp.check_output(['objdump','-dw','-Mintel','-j','.ares',f'--start-address={lo}',f'--stop-address={hi}',str(orig)],text=True).splitlines():
  m=line.match(l)
  if not m:continue
  a=int(m[1],16);b=bytes.fromhex(m[2]);q=target.search(m[3]);t=int(q[1],16) if q else 0
  if START<=t<START+0x90000:
   assert t in mapping,(hex(a),hex(t),m[3]);d=st.pack('<i',t-a-len(b));assert b.count(d)==1;write(a,b.replace(d,st.pack('<i',mapping[t]-a-len(b))),b)
# Native spectator frame start: normal, undrawn loop, and after resimulation.
for a,e in [(0x3bd336fb7,'e8c4f10400'),(0x3bd337468,'e813ed0400'),(0x3bd3376b0,'e8cbea0400')]:call(a,sy['frame_start_hook'],e)
call(0x3bd3376a4,sy['resim_hook'],'e847800700')
# Capture the real scene before either full or cached overlay rendering.
for a,e in [(0x3bd2f6cf9,'e892a70300'),(0x3bd2f73a5,'e8e6a00300')]:call(a,sy['capture_hook'],e)
call(0x3bd2f70ec,sy['cached_submit_hook'],'e80f0b2000')
a=0x3bd335b86;write(a,b'\xe8'+st.pack('<i',sy['frozen_begin_hook']-a-5)+b'\x90',bytes.fromhex('ff9048010000'))
# Preserve exact native assignment and LEA. Observe the real frame only when our replay's resim is active.
a=0x3bd3afadb;write(a,b'\xe9'+st.pack('<i',sy['resim_frame_hook']-a-5)+b'\x90'*3,bytes.fromhex('448928488d441201'))
vs,va,rs,raw,h=sections['.ares']; dest=raw+START-B-va; payload=Path('v7.bin').read_bytes(); end=dest+len(payload);newraw=(end-raw+511)&~511;assert raw+rs==len(base);base=base[:dest]+payload+bytes(raw+newraw-end);st.pack_into('<I',base,h+8,end-raw);st.pack_into('<I',base,h+16,newraw);st.pack_into('<I',base,opt+56,(va+end-raw+4095)&~4095);st.pack_into('<I',base,opt+64,0)
out.mkdir(parents=True,exist_ok=True);(out/'Timestone.asi').write_bytes(base)
manifest={'base_sha256':prior['output_sha256'],'output_sha256':hashlib.sha256(base).hexdigest(),'patches':changes,'symbols':{k:hex(v) for k,v in sy.items() if k in ['draw_hook','step_hook','frame_start_hook','resim_hook','resim_frame_hook','step_decide','current','resim_frame','resim_count']},'notes':'Experimental binary, game runtime untested. Experimental in-battle rewind uses verified native snapshot ring, one redraw tick; 1 or 8 frames only, at 1x playback. Explicit Restart / Watch Replay after Take Over can reload. Corrected native resimulation flag reference (not netplay active); logged verified snapshot captures and exposed retained history. Angled lobby-inspired white/slate/red ribbons and two transport tabs; native game assets not used. V12 compact HUD; X/A/Y reveal hidden HUD without toggling pause; deferred replay-library return with retained selection; explicit reload takes precedence. V13 adaptive rewind uses the deepest valid anchor up to the requested count, reports partial rewind, and uses a 1024x102 default HUD with merged tabs/header. V14 hidden transport: A/B/Y reveal, X toggle pause, RB step, RT rewind; native and analog trigger input. V15: frame-scoped HUD submission guard, explicit Y toggle and compact shortcut legend. V16: capture clean game frame before overlay, draw cached clean scene behind frozen replay UI. GPU capture is experimental; no game runtime validation. Source PR unchanged.'};(out/'manifest.json').write_text(json.dumps(manifest,indent=2));print('Built',len(base),manifest['output_sha256'],len(changes),'patches')
