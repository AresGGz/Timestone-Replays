from pathlib import Path
import subprocess as s,struct as st,hashlib
base=0x3bd2f0000; start=0x3bdc32000
symbols={'active':0x3bdc31024,'takeover':0x3bdc31028,'speed':0x3bdc31008,'selected':0x3bdc31030,'directory':0x3bdc30944,'record_handle':0x3bdc31000,'phasep':0x3bd673e60,'specp':0x3bd674070,'enabledp':0x3bd673f90,'pausep':0x3bd673dd0,'onlinep':0x3bd6730a0,'lobbyp':0x3bd673d50,'teamp':0x3bd672b10,'localname':0x3bd6732e0,'remotename':0x3bd6733e0,'resultflag':0x3bdbf982c,'imguipp':0x3bd671970,'begin':0x3bd461900,'end':0x3bd460760,'button':0x3bd4d4030,'text':0x3bd4d1060,'original_draw':0x3bd43bf60,'leave':0x3bd4369a0,'logger':0x3bd2f5000,'snprint':0x3bdc057e8,'findfirst':0x3bdc05398,'findnext':0x3bdc053a0,'findclose':0x3bdc05390,'createfile':0x3bdc05310,'readfile':0x3bdc05638,'writefile':0x3bdc05788,'closefile':0x3bdc052e0,'getkey':0x3bdc05ba0,'clockms':0x3bdc054e8,'oldtick':0x3bdc2f540,'count_ret':0x3bd424253,'load_ok':0x3bdc2efdd,'load_fail':0x3bdc2f141,'record_ret':0x3bdc2e26b,'select_ret':0x3bdc2eb66,'select_load':0x3bdc2ec12,'step_old':0x3bdc2e950,'step_ret':0x3bd336ffc,'step_wait':0x3bd335a6e,'names_original':0x3bdbc5660,'names_original_ret':0x3bd39ffff,'names_draw':0x3bd39ff7d}
symbols.update({'sameline':0x3bd467ba0,'inputtext':0x3bd4e97c0,'foreground':0x3bdc05bf8,'windowpid':0x3bdc05ca8,'processid':0x3bdc05400,'movefile':0x3bdc055e0,'deletefile':0x3bdc05360,'attributes':0x3bdc05418,'native_render':0x3bd3e02c0,'native_input':0x3bd3d83f0,'native_labels':0x3bd64f940,'native_desc':0x3bd64f8e0,'names_common_ret':0x3bd39ff84,'cursor_screen':0x3bd467c20,'setcursor_screen':0x3bd467c40})
# localname/remotename are pointer globals, not buffers; corrected in C declaration below before build.
cmd=['gcc','-c','-O2','-mabi=ms','-fpie','-fvisibility=hidden','-fno-stack-protector','-fno-builtin','-fno-asynchronous-unwind-tables','-fno-unwind-tables','-mno-red-zone','-fno-jump-tables','/tmp/v6.c','-o','/tmp/v6c.o'];s.check_call(cmd)
s.check_call(['as','--64','/tmp/v6.s','-o','/tmp/v6a.o'])
Path('/tmp/v6.ld').write_text('SECTIONS { . = '+hex(start)+'; .payload : { *(.text*) *(.rodata*) *(.data*) *(.bss*) *(COMMON) BYTE(0) } /DISCARD/ : { *(.eh_frame*) *(.note*) *(.comment*) } }')
s.check_call(['ld','-T','/tmp/v6.ld','-o','/tmp/v6.elf','/tmp/v6a.o','/tmp/v6c.o']+['--defsym='+k+'='+hex(v) for k,v in symbols.items()]);s.check_call(['objcopy','-O','binary','-j','.payload','/tmp/v6.elf','/tmp/v6.bin'])
sy={l.split()[-1]:int(l.split()[0],16) for l in s.check_output(['nm','-n','/tmp/v6.elf'],text=True).splitlines() if len(l.split())==3}
p=Path('/mnt/data/ReplayControlsV4/Timestone.asi');b=bytearray(p.read_bytes()); assert hashlib.sha256(b).hexdigest()=='0d8ce1a2f0a43c0f7ce6b8f55aa9b29163a9c0662f2ddab3a66e7db227f7c2ca'; orig=bytes(b); pe=st.unpack_from('<I',b,0x3c)[0]; opt=pe+24; sec=opt+st.unpack_from('<H',b,pe+20)[0]; sections={}
for i in range(st.unpack_from('<H',b,pe+6)[0]):
 h=sec+i*40; name=b[h:h+8].rstrip(b'\0').decode(); vs,va,rs,raw=st.unpack_from('<4I',b,h+8); sections[name]=(h,vs,va,rs,raw)
def off(a):
 r=a-base
 for h,vs,va,rs,raw in sections.values():
  if va<=r<va+rs:return raw+r-va
 raise ValueError(hex(a))
def hook(addr,n,target,expect,opcode=0xe9):
 o=off(addr);assert bytes(b[o:o+n]).hex()==expect,(hex(addr),b[o:o+n].hex(),expect);b[o:o+n]=bytes([opcode])+st.pack('<i',sy[target]-addr-5)+b'\x90'*(n-5)
hook(0x3bd42424c,7,'count_hook','89cb89d64d89c3');hook(0x3bdc2efd4,9,'load_hook','4585f60f8464010000');hook(0x3bdc2e263,8,'record_hook','4989c74c8d6c243c');hook(0x3bdc2eb61,5,'select_hook','b977000000');hook(0x3bdc2e9ec,5,'tick_hook5','e84f0b0000',0xe8);hook(0x3bd2f6f7a,5,'draw_hook','e8e14f1400',0xe8);hook(0x3bd39fff8,7,'show_names_hook','803d6156820000');hook(0x3bd336ff7,5,'step_hook','e854798f00');
hook(0x3bd3eafb0,5,'menu_render','e80b53ffff',0xe8);hook(0x3bd3db781,5,'menu_input','e96accffff');hook(0x3bd39ff7d,7,'names_common_hook','488b8bc8000000');
for addr,old,new in [(0x3bd3d841b,4,5),(0x3bd3d843e,4,5),(0x3bd3d8483,5,6),(0x3bd3d8496,4,5),(0x3bd3d84a1,4,5),(0x3bd3d8611,4,5),(0x3bd3e0903,5,6),(0x3bd3e1065,5,6)]:
 o=off(addr);assert b[o]==old,(hex(addr),b[o],old);b[o]=new
for addr,target,expected in [(0x3bd3e0883,'menu_labels',0x3bd64f940),(0x3bd3e0ca4,'menu_labels',0x3bd64f940),(0x3bd3e0917,'menu_desc',0x3bd64f8e0)]:
 o=off(addr);assert b[o+1]==0x8d and st.unpack_from('<i',b,o+3)[0]+addr+7==expected,(hex(addr),b[o:o+7].hex());st.pack_into('<i',b,o+3,sy[target]-addr-7)
# remove modal speed notification only
assert b[off(0x3bdc2efba):off(0x3bdc2efba)+2]==b'\xff\xd0';b[off(0x3bdc2efba):off(0x3bdc2efba)+2]=b'\x90\x90'
h,vs,va,rs,raw=sections['.ares']; code=Path('/tmp/v6.bin').read_bytes(); dest=raw+start-base-va; assert raw+rs==len(b) and dest>=len(b); end=dest+len(code); newraw=(end-raw+0x1ff)&~0x1ff; b.extend(b'\0'*(raw+newraw-len(b)));b[dest:end]=code;st.pack_into('<I',b,h+8,end-raw);st.pack_into('<I',b,h+16,newraw); st.pack_into('<I',b,opt+56,(va+end-raw+0xfff)&~0xfff);st.pack_into('<I',b,opt+64,0)
out=Path('/mnt/data/ReplayV6/Timestone.asi');out.parent.mkdir(exist_ok=True);out.write_bytes(b);print('built',out,len(b),hashlib.sha256(b).hexdigest(),'payload',len(code));print({k:hex(sy[k]) for k in ['draw','current','total','paused','record_path','loaded','tick_extra']})
