.intel_syntax noprefix
.text
.global cache_hook, tick_hook
.extern active,takeover,cache_return,padconvert,rawtramp,convtramp,specflag,sessionstate,leaveflag,leavefn,getkey,xinput
cache_hook:
 cmp BYTE PTR [rip+active],1
 jne original
 cmp ebx,1
 ja original
 lea r11d,[rbx+1]
 cmp DWORD PTR [rip+takeover],r11d
 jne original
 mov r11,QWORD PTR [rip+specflag]
 test r11,r11
 je original
 cmp BYTE PTR [r11],0
 je original
 sub rsp,0x30
 mov QWORD PTR [rsp+0x20],rcx
 mov DWORD PTR [rsp+0x28],edx
 mov DWORD PTR [rsp+0x2c],eax
 call sample_local
 test edx,edx
 cmovz eax,DWORD PTR [rsp+0x2c]
 mov rcx,QWORD PTR [rsp+0x20]
 mov edx,DWORD PTR [rsp+0x28]
 add rsp,0x30
original:
 and eax,0x7fffffff
 jmp cache_return
sample_local:
 push rbx
 push rsi
 push rdi
 push r12
 push r13
 sub rsp,0x20
 cmp QWORD PTR [rip+rawtramp],0
 je sample_fail
 cmp QWORD PTR [rip+convtramp],0
 je sample_fail
 movabs rax,0x140001aa0
 call rax
 mov rbx,rax
 test rbx,rbx
 je sample_fail
 movabs rax,0x140001af0
 call rax
 mov rsi,rax
 test rsi,rsi
 je sample_fail
 movabs rax,0x140001b00
 call rax
 mov rdi,rax
 test rdi,rdi
 je sample_fail
 mov rcx,rbx
 xor edx,edx
 movabs rax,0x140001b60
 call rax
 test rax,rax
 je sample_fail
 mov rcx,rax
 movabs rax,0x1406d1c80
 call rax
 mov r12d,eax
 mov rcx,rsi
 xor edx,edx
 movabs rax,0x14025ac40
 call rax
 cmp eax,3
 ja sample_fail
 mov edx,eax
 mov rcx,rdi
 call QWORD PTR [rip+rawtramp]
 mov edx,eax
 xor ecx,ecx
 mov r8d,r12d
 shr r8d,12
 and r8d,1
 call padconvert
 mov edx,1
 jmp sample_end
sample_fail:
 xor eax,eax
 xor edx,edx
sample_end:
 add rsp,0x20
 pop r13
 pop r12
 pop rdi
 pop rsi
 pop rbx
 ret
.p2align 4,0x90
tick_hook:
 push rbx
 push rsi
 push rdi
 sub rsp,0x40
 cmp BYTE PTR [rip+active],1
 jne disarm
 mov rax,QWORD PTR [rip+specflag]
 test rax,rax
 je disarm
 cmp BYTE PTR [rax],0
 je disarm
 mov rax,QWORD PTR [rip+sessionstate]
 test rax,rax
 je disarm
 mov eax,DWORD PTR [rax]
 sub eax,4
 cmp eax,1
 ja disarm
 mov ecx,0x1b
 call QWORD PTR [rip+getkey]
 test ax,0x8000
 jne pressed
 movabs rax,0x140001aa0
 call rax
 test rax,rax
 je try_xinput
 lea rbx,[rax+0x60]
 mov esi,4
padloop:
 cmp BYTE PTR [rbx],0
 je nextpad
 cmp BYTE PTR [rbx+1],0
 je nextpad
 test DWORD PTR [rbx+0x15c],8
 jne pressed
nextpad:
 add rbx,0x2e0
 dec esi
 jne padloop
try_xinput:
 mov rdi,QWORD PTR [rip+xinput]
 test rdi,rdi
 je released
 xor ebx,ebx
xloop:
 mov ecx,ebx
 lea rdx,[rsp+0x20]
 call rdi
 test eax,eax
 jne xnext
 test WORD PTR [rsp+0x24],0x10
 jne pressed
xnext:
 inc ebx
 cmp ebx,4
 jb xloop
released:
 mov BYTE PTR [rip+edge],0
 jmp tick_end
pressed:
 cmp BYTE PTR [rip+edge],0
 jne tick_end
 mov BYTE PTR [rip+edge],1
 mov rax,QWORD PTR [rip+leaveflag]
 test rax,rax
 je tick_end
 cmp BYTE PTR [rax],0
 je tick_end
 call leavefn
 jmp tick_end
disarm:
 mov BYTE PTR [rip+edge],1
tick_end:
 add rsp,0x40
 pop rdi
 pop rsi
 pop rbx
 cmp BYTE PTR [rip+active],1
 ret
edge: .byte 1
