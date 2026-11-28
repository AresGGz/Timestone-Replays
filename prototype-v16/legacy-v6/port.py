import re,struct,collections,pickle,os,subprocess,hashlib,json,pathlib
exec(open('/tmp/map.py').read().split('if os.path.exists')[0])
M,H,D,R,F=pickle.load(open('/tmp/map.pkl','rb'))
O,N,C=pickle.load(open('/tmp/dis.pkl','rb')); oi={x[0]:x for x in O};ni={x[0]:x for x in N}
M.update({0x3bd422ff0:0x3bd428610,0x3bd460760:0x3bd465a80,0x3bd6536e7:0x3bd653dc4,0x3bd6544e6:0x3bd653dc4,0x3bd672d90:0x3bdbf92c8,0x3bdbf982c:0x3bdbf960c,0x3bd42b1c0:0x3bd42b2a0})
for a,b in [(0x3bd64f8e0,0x3bd64fc40),(0x3bd64f940,0x3bd64fca0)]:
 for k in (0,0x10,0x20):M[a+k]=b+k
# The original spectator reconnect routine changed from GOT-based to direct globals; rebuild its first trampoline.
# Preserve original instructions for all non-local sessions.
newp=bytearray(new[:NS['.reloc'][3]+NS['.reloc'][2]])
assert len(newp)==0x3ca000
payload=bytearray(read(OS,old,A,OS['.ares'][2]))
report={'original_sha256':hashlib.sha256(new).hexdigest(),'v6_sha256':hashlib.sha256(old).hexdigest(),'patch_sites':[],'references':[]}
def po(a):return a-A
def pput(a,b):payload[po(a):po(a)+len(b)]=b
def orig(a,n):return read(OS,old,a,n)
def u32(v):return struct.pack('<I',v)
def rel(a,t,n=5):return struct.pack('<i',t-a-n)
def pp(a,b):
 o=off(NS,a); oldbytes=bytes(newp[o:o+len(b)]);newp[o:o+len(b)]=b; report['patch_sites'].append([hex(a),oldbytes.hex(),b.hex()])
# Disassemble the exact code ranges from the preserved V6 payload, excluding data and padding.
regions=[(A,A+0x1359),(A+0x1400,A+0x164a),(A+0x2600,A+0x273f),(A+0x32b0,A+0x32f5),(A+0x3300,A+0x33d6),(A+0x4000,A+0x6849)]
allcode=[]
for a,z in regions:
 out=subprocess.check_output(['objdump','-dw','-Mintel','-j','.ares',f'--start-address={a}',f'--stop-address={z}',oldfile],text=True)
 for l in out.splitlines():
  m=line.match(l)
  if not m:continue
  x=int(m[1],16); b=bytes.fromhex(m[2]); s=m[3];tar=target.search(s); t=int(tar[1],16) if tar else 0
  allcode.append((x,b,t,s))
# All mapped external rel32 branches and RIP references. Validate that the instruction bytes contain the displacement.
missing=[]
for a,b,t,s in allcode:
 if not (B<=t<A):continue
 if t not in M: missing.append((hex(a),hex(t),s));continue
 nt=M[t]
 displacement=struct.pack('<i',t-a-len(b)); assert b.count(displacement)==1,(hex(a),b.hex(),s)
 k=b.index(displacement); n=bytearray(b)
 # New spectator peer variable is directly addressed, not through the old GOT.
 if t==0x3bd672d90:
  assert n[1]==0x8b and n[0]==0x48;n[1]=0x8d
 struct.pack_into('<i',n,k,nt-a-len(b));pput(a,n)
 report['references'].append([hex(a),hex(t),hex(nt),s.split('#')[0].strip()])
# Every explicit DLL-base relative offset in the original injection, excluding the game's own address.
for a,b,t,n in D:
 if a==0x3bdc2e8fa:continue # game exe 0x140001aa0+0x6d01e0, not ASI RVA
 assert t in M,(hex(a),hex(t),n)
 disp=u32(t-B);assert b.count(disp)==1,(hex(a),b.hex())
 q=b.replace(disp,u32(M[t]-B));pput(a,q);report['references'].append([hex(a),hex(t),hex(M[t]),'DLL RVA '+n])
assert not missing,missing
# Replace old 0.6.10 feed timer trampoline with 0.6.11-specific code.
# active flag, spectator session flag, local replay mode, no remote feed.
# If local, refresh g_lastFeed and skip the ordinary 2s timeout calculation, then clear feedLost.
# Otherwise execute the overwritten MOV and continue at the original TEST.
a=A+0x3250;c=bytearray();fix=[]
def emit(h):c.extend(bytes.fromhex(h) if isinstance(h,str) else h)
def r(op,t,tail=b''):
 p=bytes.fromhex(op);end=a+len(c)+len(p)+4+len(tail);emit(p+struct.pack('<i',t-end)+tail)
def jne():fix.append(len(c));emit('7500')
def je():fix.append(len(c));emit('7400')
r('803d',A+0x3024,b'\x01');jne();r('f605',0x3bdbf7a40,b'\x02');je();r('488b05',0x3bd673ea0);emit('803800');je();r('48833d',0x3bdbf92c8,b'\x00');jne();r('48893d',0x3bdbf7bb8);emit('31c0');r('e9',0x3bd42b2c0)
normal=len(c);r('488b05',0x3bdbf7bb8);r('e9',0x3bd42b2a7)
for i in fix:c[i+1]=normal-i-2
assert len(c)<=0x60;pput(a,c+b'\x90'*(0x60-len(c)))
# Apply the 20 V6 hooks at their individually identified new locations. Explicitly validate original span size and opcode targets.
spans={0x3bd3844b2:10,0x3bd39ff7d:7,0x3bd39fff8:7,0x3bd42424c:7,0x3bd429bf5:9,0x3bd42b1c0:7,0x3bd4363d0:9}
for a,(b,t,n) in H.items():
 na=M[a]; sz=spans.get(a,len(b)); oldbytes=orig(a,sz)
 # LEA native label and help tables, not branches.
 if n.startswith('lea'):
  assert len(b)==7 and ni[na][2]==n
  q=bytearray(oldbytes);struct.pack_into('<i',q,3,t-na-7)
 else:
  assert b[0] in (0xe8,0xe9,0x0f)
  if b[0]==0x0f:q=oldbytes[:2]+rel(na,t,6)
  else:q=oldbytes[:1]+rel(na,t)+b'\x90'*(sz-5)
 assert len(q)==sz;pp(na,q)
# The 8 immediate operands that widen native menu navigation/drawing from 5 to 6 items.
for a,v,w in [(0x3bd3d9efb,4,5),(0x3bd3d9f1e,4,5),(0x3bd3d9f63,5,6),(0x3bd3d9f76,4,5),(0x3bd3d9f81,4,5),(0x3bd3da0f1,4,5),(0x3bd3e5c53,5,6),(0x3bd3e63b5,5,6)]:
 assert read(NS,new,a,1)==bytes([v]),hex(a);pp(a,bytes([w]))
# PE section header, file alignment, image size, initialized data/code sizes, strip now-invalid Authenticode.
pe=struct.unpack_from('<I',newp,60)[0];opt=pe+24;sect=opt+struct.unpack_from('<H',newp,pe+20)[0];h=sect+11*40
assert h+40<=0x400 and not any(newp[h:h+40]);oldh=OS['.ares'][4];header=bytearray(old[oldh:oldh+40]);struct.pack_into('<I',header,20,len(newp));newp[h:h+40]=header
struct.pack_into('<H',newp,pe+6,12);struct.pack_into('<I',newp,opt+56,(OS['.ares'][1]+OS['.ares'][0]+4095)&~4095);struct.pack_into('<I',newp,opt+64,0);struct.pack_into('<II',newp,opt+112+4*8,0,0)
# Retain upstream exception records, append the existing startup trampoline unwind info.
vs,va,rs,raw,h=NS['.pdata'];assert vs+12<=rs and not any(newp[raw+vs:raw+vs+12]);assert struct.unpack_from('<II',newp,opt+112+3*8)==(va,vs)
entry=(0x940600,0x94071a,0x940740);assert entry[0]>struct.unpack_from('<I',newp,raw+vs-12)[0]
struct.pack_into('<III',newp,raw+vs,*entry);struct.pack_into('<I',newp,h+8,vs+12);struct.pack_into('<I',newp,opt+112+3*8+4,vs+12)
newp.extend(payload)
# verify version string and exact IAT, relocation table; original code sections unchanged outside validated patch sites.
assert b'0.6.11' in newp and b'0.6.10' not in newp
assert newp[NS['.idata'][3]:NS['.idata'][3]+NS['.idata'][2]]==new[NS['.idata'][3]:NS['.idata'][3]+NS['.idata'][2]]
assert newp[NS['.reloc'][3]:NS['.reloc'][3]+NS['.reloc'][2]]==new[NS['.reloc'][3]:NS['.reloc'][3]+NS['.reloc'][2]]
# no modifications to .data/.rdata except none
for name in ('.data','.rdata','.xdata','.rsrc','.tls','.edata'):
 vs,va,rs,raw,h=NS[name];assert newp[raw:raw+rs]==new[raw:raw+rs],name
out=pathlib.Path('/mnt/data/Timestone_0.6.11_ReplayV6');out.mkdir(exist_ok=True);path=out/'Timestone.asi';path.write_bytes(newp)
report['output_sha256']=hashlib.sha256(newp).hexdigest();report['size']=len(newp);report['notes']='Static experimental port; no Windows game execution. V6 pause/HUD, names and rewind limitations persist.'; (out/'port_manifest.json').write_text(json.dumps(report,indent=2));print('Built',path,len(newp),report['output_sha256'],'patch sites',len(report['patch_sites']),'relocated refs',len(report['references']))
