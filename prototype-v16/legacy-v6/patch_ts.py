from pathlib import Path
import struct, hashlib
src=Path('/mnt/data/ReplayLocalV2/Timestone.asi'); b=bytearray(src.read_bytes()); old=bytes(b)
base=0x3bd2f0000; text=0x3bd2f1000; cave=0x3bdc2e000; start=cave+0x3300
assert len(b)==0x3cd400
assert b[0x348:0x34c]==struct.pack('<I',0x32f5)
def off(a):
 if text<=a<text+0x264940:return a-text+0x400
 if cave<=a<cave+0x3400:return a-cave+0x3ca000
 raise ValueError(hex(a))
def put(a,x,expected=None):
 o=off(a)
 if expected is not None:assert b[o:o+len(expected)]==expected,(hex(a),b[o:o+len(expected)].hex())
 b[o:o+len(x)]=x
class Code:
 def __init__(self,a):self.a=a;self.b=bytearray();self.labels={};self.fix=[]
 def emit(self,x):self.b.extend(bytes.fromhex(x) if isinstance(x,str) else x)
 def label(self,n):self.labels[n]=self.a+len(self.b)
 def rel(self,op,dest,tail=b''):
  self.emit(op); self.fix.append((len(self.b),dest,len(tail)));self.emit(b'\0'*4+tail)
 def short(self,op,dest):
  self.emit(op);self.fix.append((len(self.b),dest,-3));self.emit(b'\0')
 def finish(self):
  for p,t,tail in self.fix:
   delta=(self.labels[t] if isinstance(t,str) else t)-(self.a+p+4+tail)
   struct.pack_into('<b' if tail==-3 else '<i',self.b,p,delta)
  return self.b
# Two equivalent label selectors: original branch condition is CF=1.
# For local replay, use same four conditions as V2 network timeout guard.
# Dest reg is overwritten by original LEA in either original path.
flag=0x3bdc31024; mode=0x3bdbf5d04; active=0x3bd674070; remote=0x3bd672d90; take=0x3bdc31028
strings=cave+0x33e0
s0=strings;s1=strings+7;s2=strings+15

def make(addr, reg, fall, out, orig):
 c=Code(addr); c.rel('0f83',fall) # JNC: original non-catching path
 c.rel('803d',flag,b'\x01');c.rel('0f85','original')
 c.rel('f605',mode,b'\x02');c.rel('0f84','original')
 load='488b0d' if reg=='rcx' else '488b15';lea='488d0d' if reg=='rcx' else '488d15'
 c.rel(load,active);c.emit('803900' if reg=='rcx' else '803a00');c.rel('0f84','original')
 c.rel(load,remote);c.emit('48833900' if reg=='rcx' else '48833a00');c.rel('0f85','original')
 c.rel(lea,s0)
 c.rel('833d',take,b'\x01');c.rel('0f84','p1')
 c.rel('833d',take,b'\x02');c.rel('0f84','p2');c.rel('e9',out)
 c.label('p1');c.rel(lea,s1);c.rel('e9',out)
 c.label('p2');c.rel(lea,s2);c.rel('e9',out)
 c.label('original');c.rel(lea,orig);c.rel('e9',out)
 return c.finish()
# 2 stubs with player-state selection exceed 0xD0; expand last section by one aligned page if needed.
# Instead fit compact stubs: short branches to local targets, shared strings, no takeover text if not enough.
def compact(addr, reg, fall, out, orig):
 c=Code(addr);c.rel('0f83',fall)
 c.rel('803d',flag,b'\x01');c.short('75','original')
 c.rel('f605',mode,b'\x02');c.short('74','original')
 load='488b0d' if reg=='rcx' else '488b15';lea='488d0d' if reg=='rcx' else '488d15'
 c.rel(load,active);c.emit('803900' if reg=='rcx' else '803a00');c.short('74','original')
 c.rel(load,remote);c.emit('48833900' if reg=='rcx' else '48833a00');c.short('75','original')
 c.rel(lea,s0)
 c.rel('833d',take,b'\x01');c.short('75','check2')
 c.rel(lea,s1);c.short('eb','done')
 c.label('check2');c.rel('833d',take,b'\x02');c.short('75','done')
 c.rel(lea,s2)
 c.label('done');c.rel('e9',out)
 c.label('original');c.rel(lea,orig);c.rel('e9',out)
 return c.finish()
a1=start; q1=compact(a1,'rcx',0x3bd429bfe,0x3bd429c1f,0x3bd6536e7);a2=a1+len(q1);q2=compact(a2,'rdx',0x3bd4363d9,0x3bd436387,0x3bd6544e6)
assert a2+len(q2)<=strings
for a,q in [(a1,q1),(a2,q2),(strings,b'REPLAY\0TAKE P1\0TAKE P2\0')]:put(a,q,b'\0'*len(q))
for a,t,expected in [(0x3bd429bf5,a1,'488d0deb9a22007221'),(0x3bd4363d0,a2,'488d150fe1210072ae')]:put(a,b'\xe9'+struct.pack('<i',t-a-5)+b'\x90'*4,bytes.fromhex(expected))
# Remove modal success dialogs only. Keep error messages and F4 help.
# F5/F6 and F9 have no consumer of MessageBoxA return value.
for a in (0x3bdc2eab8,0x3bdc2eb05):put(a,b'\x90\x90',bytes.fromhex('ffd0'))
# Loaded-success dialog: branch to normal end of hotkey processing, after state was set.
a=0x3bdc2f126;put(a,b'\xe9'+struct.pack('<i',0x3bdc2ef45-a-5)+b'\x90'*2,bytes.fromhex('488d15f2110000'))
# Expand virtual size to include cave code/string already in raw mapped section; no new section/image size change.
struct.pack_into('<I',b,0x348,0x33f7)
assert b[0x350:0x354]==old[0x350:0x354]
assert len(b)==len(old)
# V2 timeout gates unchanged.
assert b[0x3cd250:0x3cd2f5]==old[0x3cd250:0x3cd2f5]
out=Path('/mnt/data/ReplayHudV3/Timestone.asi');out.parent.mkdir(exist_ok=True);out.write_bytes(b)
print('stubs',hex(a1),len(q1),hex(a2),len(q2),'strings',hex(strings),'changed',sum(x!=y for x,y in zip(old,b)))
print('sha256',hashlib.sha256(b).hexdigest(),out)
