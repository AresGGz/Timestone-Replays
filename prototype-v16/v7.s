.intel_syntax noprefix
.text
.global count_hook,load_hook,tick_hook5,record_hook,select_hook,draw_hook,show_names_hook,step_hook
.extern current,total,active,paused,exiting,loaded,record_path,consume,draw,tick_extra,replay_names
.extern oldtick,leavefn,count_ret,load_ok,load_fail,record_ret,select_ret,select_load,step_old,step_ret,step_wait,names_original,names_draw
count_hook:
 cmp BYTE PTR [rip+active],1
 jne 1f
 nop
 nop
 nop
 nop
 nop
 nop
1: mov ebx,ecx
 mov esi,edx
 mov r11,r8
 jmp count_ret
load_hook:
 test r14d,r14d
 je load_fail
 mov ecx,r14d
 call loaded
 jmp load_ok
record_hook:
 mov r15,rax
 lea rcx,[rsp+0xf0]
 call record_path
 lea r13,[rsp+0x3c]
 jmp record_ret
select_hook:
 call consume
 test eax,eax
 jne select_load
 mov ecx,0x77
 jmp select_ret
tick_hook5:
 sub rsp,0x28
 call oldtick
 call tick_extra
 add rsp,0x28
 cmp BYTE PTR [rip+active],1
 ret
draw_hook:
 jmp draw
show_names_hook:
 cmp BYTE PTR [rip+active],1
 jne 2f
 cmp BYTE PTR [rip+replay_names],0
 je 2f
 cmp BYTE PTR [rip+replay_names+64],0
 je 2f
 lea r11,[rip+replay_names]
 lea r10,[rip+replay_names+64]
 jmp names_draw
2: cmp BYTE PTR [rip+names_original],0
 jmp names_original_ret
step_hook:
 call step_decide
 cmp al,0xff
 je frozen_path
 jmp step_ret

.global resim_frame_hook
.extern resim_active,resim_frame,resim_count,resim_frame_ret,frozen_path,step_decide
resim_frame_hook:
 mov DWORD PTR [rax],r13d
 pushfq
 cmp BYTE PTR [rip+active],1
 jne 6f
 cmp DWORD PTR [rip+resim_active],0
 je 6f
 mov DWORD PTR [rip+resim_frame],r13d
 inc DWORD PTR [rip+resim_count]
6: popfq
 lea rax,[rdx+rdx*1+1]
 jmp resim_frame_ret

.global names_common_hook
.extern names_common_ret
names_common_hook:
 cmp BYTE PTR [rip+active],1
 jne 5f
 cmp BYTE PTR [rip+replay_names],0
 je 4f
 lea r11,[rip+replay_names]
4: cmp BYTE PTR [rip+replay_names+64],0
 je 5f
 lea r10,[rip+replay_names+64]
5: mov rcx,[rbx+0xc8]
 jmp names_common_ret

.global cached_submit_hook
.extern cached_submit
cached_submit_hook:
 mov rdx,rbx
 jmp cached_submit
