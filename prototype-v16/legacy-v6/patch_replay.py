from pathlib import Path
import struct, hashlib
src=Path('/mnt/data/Timestone.asi'); b=bytearray(src.read_bytes()); original=bytes(b)
base=0x3bd2f0000; cave=0x3bdc31250; flag=0x3bdc31024; active=0x3bd674070; peer=0x3bd672d90; mode=0x3bdbf5d04

def off(a):
 if 0x3bd2f1000<=a<0x3bd556000:return 0x400+a-0x3bd2f1000
 if 0x3bdc2e000<=a<0x3bdc31400:return 0x3ca000+a-0x3bdc2e000
 raise ValueError(hex(a))
def rel(t,end):return struct.pack('<i',t-end)
class Code:
 def __init__(self,a):self.a=a;self.d=bytearray();self.fix=[];self.labels={}
 def pos(self):return self.a+len(self.d)
 def emit(self,h):self.d.extend(bytes.fromhex(h))
 def rip(self,h,t,tail=''):
  p=bytes.fromhex(h);s=bytes.fromhex(tail);self.d.extend(p+rel(t,self.pos()+len(p)+4+len(s))+s)
 def jne(self,l):self.fix.append((len(self.d)+2,l));self.emit('0f8500000000')
 def je(self,l):self.fix.append((len(self.d)+2,l));self.emit('0f8400000000')
 def jump(self,t):self.rip('e9',t)
 def label(self,l):self.labels[l]=self.pos()
 def guard(self):
  self.rip('803d',flag,'01'); self.jne('normal')
  self.rip('803d',mode,'02'); self.jne('normal')
  self.rip('488b15',active);self.emit('803a00');self.je('normal')
  self.rip('488b15',peer);self.emit('48833a00');self.jne('normal')
 def finish(self):
  for i,l in self.fix:self.d[i:i+4]=rel(self.labels[l],self.a+i+4)
  return bytes(self.d)
# Called where native spectator code checks missing feed source, marks reconnect after 2 s.
x=Code(cave);x.guard();x.rip('488b15',0x3bd673140);x.emit('4c8932 31c0');x.jump(0x3bd42b1e3)
x.label('normal');x.rip('488b15',0x3bd673140);x.jump(0x3bd42b1c7);xdata=x.finish()
# If reconnect flag was previously raised, avoid ten-second eviction only in the same local replay state.
y=Code((cave+len(xdata)+15)&~15);y.guard();y.jump(0x3bd44028f);y.label('normal');y.jump(0x3bd440690);ydata=y.finish()
for a,d in [(x.a,xdata),(y.a,ydata)]:
 o=off(a);assert b[o:o+len(d)]==bytes(len(d));b[o:o+len(d)]=d
for a,expect,new in [(0x3bd42b1c0,'488b15797f2400',b'\xe9'+rel(x.a,0x3bd42b1c5)+b'\x90\x90'),(0x3bd440289,'0f8501040000',b'\x0f\x85'+rel(y.a,0x3bd44028f))]:
 o=off(a);assert b[o:o+len(new)]==bytes.fromhex(expect);b[o:o+len(new)]=new
# Make new executable bytes part of mapped virtual section, within existing raw allocation.
p=struct.unpack_from('<I',b,0x3c)[0];s=p+24+struct.unpack_from('<H',b,p+20)[0]+11*40
assert b[s:s+8]==b'.ares\0\0\0';vs=struct.unpack_from('<I',b,s+8)[0];raw=struct.unpack_from('<I',b,s+16)[0];newvs=y.a+len(ydata)-0x3bdc2e000;assert vs<newvs<=raw
struct.pack_into('<I',b,s+8,newvs)
assert len(b)==len(original)
out=Path('/mnt/data/ReplayOfflineFix/Timestone.asi');out.parent.mkdir(exist_ok=True);out.write_bytes(b)
print('source sha256',hashlib.sha256(original).hexdigest());print('patched sha256',hashlib.sha256(b).hexdigest());print('trampolines',hex(x.a),len(xdata),hex(y.a),len(ydata),'new vs',hex(newvs));print('changes',sum(a!=c for a,c in zip(b,original)));print(out)
