import re,struct,collections,pickle,os
B=0x3bd2f0000; T=B+0x1000; END=B+0x266000; A=B+0x93e000
oldfile='/mnt/data/ReplayV6/Timestone.asi';newfile='/mnt/data/Timestone(20261128-064040).asi'
old=open(oldfile,'rb').read();new=open(newfile,'rb').read()
def sections(b):
 p=struct.unpack_from('<I',b,60)[0]; o=p+24; h=o+struct.unpack_from('<H',b,p+20)[0];return {b[k:k+8].rstrip(b'\0').decode():struct.unpack_from('<4I',b,k+8)+(k,) for k in range(h,h+40*struct.unpack_from('<H',b,p+6)[0],40)}
OS=sections(old);NS=sections(new)
def off(s,a):
 for vs,va,rs,r,h in s.values():
  if va<=a-B<va+rs:return r+a-B-va
 raise ValueError(hex(a))
def read(s,b,a,n):return b[off(s,a):off(s,a)+n]
print('base data',read(OS,old,A+0x3010,8).hex(),'idata identical',read(OS,old,B+0x914000,0x480c)==read(NS,new,B+0x914000,0x480c))
line=re.compile(r'^\s+([0-9a-f]+):\s+((?:[0-9a-f]{2} )+)\s*(.*)$');target=re.compile(r'(?:# |^(?:j\w+|call)\s+)0x([0-9a-f]+)'); rip=re.compile(r'\[rip[+-]0x[0-9a-f]+\]');branch=re.compile(r'^(j\w+|call)\s+0x[0-9a-f]+')
def parse(path):
 out=[]
 for l in open(path):
  m=line.match(l)
  if not m:continue
  a=int(m[1],16); b=bytes.fromhex(m[2]); s=m[3]; tar=target.search(s); tar=int(tar[1],16) if tar else 0
  norm=rip.sub('[rip+X]',s.split('#')[0].strip());norm=branch.sub(r'\1 X',norm)
  out.append((a,b,norm,tar,s))
 return out
if os.path.exists('/tmp/dis.pkl'):O,N,C=pickle.load(open('/tmp/dis.pkl','rb'))
else:
 O=parse('/tmp/old.dis');N=parse('/tmp/new.dis');C=parse('/tmp/ares.dis');pickle.dump((O,N,C),open('/tmp/dis.pkl','wb'))
# code regions in payload, avoid strings, use exact instruction disasm boundaries
C=[x for x in C if any(lo<=x[0]<hi for lo,hi in [(A,A+0x1250),(A+0x1400,A+0x164a),(A+0x2600,A+0x273f),(A+0x3250,A+0x32f5),(A+0x3300,A+0x33e0),(A+0x4000,A+0x6810)])]
# dynamic DLL base references in first payload (known base offsets from disassembly)
memoff=re.compile(r'\[(?:rsi|rax|rdi)\+0x([0-9a-f]{5,})\]'); imm=re.compile(r'^add\s+(?:rax|r8|r13|rdi|rsi),0x([0-9a-f]{5,})$')
refs=collections.defaultdict(list); dyn=[]
for a,b,n,t,s in C:
 if B<=t<A:refs[t].append((a,n))
 if a<A+0x1250:
  m=memoff.search(n) or imm.search(n)
  if m and 0x1000<=int(m[1],16)<0x93e000:
   t=B+int(m[1],16);refs[t].append((a,n));dyn.append((a,b,t,n))
# hooks and immediate patches explicitly listed
hooks={a:(b,t,n) for a,b,n,t,s in O if A<=t<A+0x90000}
imm_sites=[0x3bd3d841b,0x3bd3d843e,0x3bd3d8483,0x3bd3d8496,0x3bd3d84a1,0x3bd3d8611,0x3bd3e0903,0x3bd3e1065]
# map text via local instruction windows; include all xrefs to desired external addresses.
oi={x[0]:i for i,x in enumerate(O)};ni={x[0]:i for i,x in enumerate(N)}
ox=collections.defaultdict(list)
for i,x in enumerate(O):
 if x[3] in refs:ox[x[3]].append(i)
import bisect
OA=[x[0] for x in O];NA=[x[0] for x in N]
# use windows near addresses: normalized tokens, unique within +/- 0x10000 (known small size delta). Search slices with str.find on packed hash tokens
import array
ids={}
def code(x):return ids.setdefault(x,len(ids)+1)
OT=[code(x[2]) for x in O];NT=[code(x[2]) for x in N]; nb=array.array('I',NT).tobytes(); ob=array.array('I',OT).tobytes()
def matches(i,pre,post):
 l=i-pre;r=i+post
 if l<0 or r>len(O):return []
 pat=ob[4*l:4*r];lo=bisect.bisect_left(NA,OA[i]-0x10000);hi=bisect.bisect_right(NA,OA[i]+0x10000)
 out=[];p=4*lo
 while True:
  p=nb.find(pat,p,4*hi)
  if p<0:break
  if p%4==0:out.append(p//4+pre)
  p+=1
  if len(out)>20:break
 return out
cache={}
def map_i(i):
 if i in cache:return cache[i]
 for pre,post in [(8,9),(0,16),(16,0),(4,5),(0,8),(8,0)]:
  m=matches(i,pre,post)
  if len(m)==1:
   cache[i]=m[0];return m[0]
 return None
# map hook span via independent before/after context, determine boundaries using old instruction end + nop bytes
mapping={}; failures=[]
for a,(b,t,n) in hooks.items():
 i=oi[a]; end=a+len(b)
 while end in oi and O[oi[end]][2]=='nop':end+=len(O[oi[end]][1])
 j=oi.get(end)
 left=map_i(i-1);right=map_i(j) if j is not None else None
 # left via before only to avoid hook, right via after only
 for k in (16,12,8,5):
  m=matches(i,k,0)
  if len(m)==1:left=m[0]-1;break
 for k in (16,12,8,5):
  if j is not None:
   m=matches(j,0,k)
   if len(m)==1:right=m[0];break
 if left is None or right is None:failures.append(('hook',hex(a),left,right));continue
 start=NA[left]+len(N[left][1]); stop=NA[right]
 if stop-start!=end-a:failures.append(('span',hex(a),hex(start),stop-start,end-a));continue
 mapping[a]=start;mapping[end]=stop
 print('HOOK',hex(a),hex(start),end-a,read(NS,new,start,end-a).hex(),n)
# map direct code targets by surrounding windows, data targets by matching xrefs
for t,uses in sorted(refs.items()):
 if t in mapping:continue
 if T<=t<END:
  i=oi.get(t);j=map_i(i) if i is not None else None
  if j is not None and OT[i]==NT[j]:mapping[t]=NA[j]
  else:failures.append(('code',hex(t),uses[:2]))
 elif B+0x914000<=t<B+0x919000:
  mapping[t]=t # verified import table identical below
 else:
  votes=collections.Counter()
  for i in ox[t]:
   j=map_i(i)
   if j is not None and OT[i]==NT[j] and N[j][3]:votes[N[j][3]]+=1
  if votes and (len(votes)==1 or votes.most_common(1)[0][1]>2*votes.most_common(2)[1][1]):mapping[t]=votes.most_common(1)[0][0]
  else:failures.append(('data',hex(t),votes,uses[:2]))
for t in sorted(mapping):
 if t in refs:print('REF',hex(t),hex(mapping[t]),hex(mapping[t]-t),len(ox[t]),refs[t][0])
print('FAILURES',failures)
pickle.dump((mapping,hooks,dyn,refs,failures),open('/tmp/map.pkl','wb'))
# inspect failed targets based on indirect GOT pointer values, use unique matches with smaller contextual windows globally
for t in [0x3bd672d90,0x3bd673140,0x3bdbf982c,0x3bd460760]:
 v=struct.unpack('<Q',read(OS,old,t,8))[0] if t<0x3bd676000 and t>=0x3bd670000 else t
 print('CHECK',hex(t),'indirect',hex(v))
 for i,x in enumerate(O):
  if x[3] !=v and x[0]!=v:continue
  print('  ',hex(x[0]),x[2],[(pre,post,[(hex(NA[j]),hex(N[j][3])) for j in matches(i,pre,post) if j<len(N)][:5]) for pre,post in [(8,9),(0,8),(4,5),(3,4)]])
# compare nearby immediate modifications with original V4 code to find original byte and use context surrounding instruction
for t in imm_sites:
 i=bisect.bisect_right(OA,t)-1; a,b,n,tar,s=O[i];j=map_i(i)
 # anchor ignoring changed op itself
 for k in (16,8,5):
  l=matches(i,k,0);r=matches(i+1,0,k)
  if len(l)==1 and len(r)==1 and l[0]+1==r[0]:j=l[0];break
 print('IMM',hex(t),x if False else (hex(a),n,b.hex()),'new',None if j is None else (hex(NA[j]+t-a),N[j][1].hex(),N[j][2]))
