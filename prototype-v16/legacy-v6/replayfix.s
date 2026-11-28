.intel_syntax noprefix
.section .text
.global startup, startup_end, parent_path, replay_path, replay_prefix, unwind_data
startup:
 sub rsp, 0x148
 call original_init
 xor ecx, ecx
 lea rdx, [rsp+0x30]
 mov r8d, 260
 call QWORD PTR [rip+get_module]
 test eax,eax
 jz relative_path
 cmp eax,260
 jae relative_path
 lea rdx,[rsp+0x30]
 mov r9d,eax
find_slash:
 test r9d,r9d
 jz relative_path
 dec r9d
 cmp BYTE PTR [rdx+r9],92
 je found_slash
 cmp BYTE PTR [rdx+r9],47
 jne find_slash
found_slash:
 inc r9d
 cmp r9d,116
 ja relative_path
 lea rcx,[rip+parent_path]
 lea r8,[rip+suffix_parent]
 call join_path
 lea rdx,[rsp+0x30]
 lea rcx,[rip+replay_path]
 lea r8,[rip+suffix_replay]
 call join_path
 lea rdx,[rsp+0x30]
 lea rcx,[rip+replay_prefix]
 lea r8,[rip+suffix_prefix]
 call join_path
 jmp create_dirs
relative_path:
 lea rcx,[rip+fallback_msg]
 call log_fn
create_dirs:
 lea rcx,[rip+parent_path]
 xor edx,edx
 call QWORD PTR [rip+create_dir]
 lea rcx,[rip+replay_path]
 xor edx,edx
 call QWORD PTR [rip+create_dir]
 lea rcx,[rip+replay_path]
 call QWORD PTR [rip+get_attr]
 cmp eax,-1
 je get_error
 test eax,16
 jz not_dir
 lea rcx,[rip+ok_msg]
 lea rdx,[rip+replay_path]
 call log_fn
 jmp done
not_dir:
 mov r8d,267
 jmp error_log
get_error:
 call QWORD PTR [rip+get_error_iat]
 mov r8d,eax
error_log:
 lea rcx,[rip+error_msg]
 lea rdx,[rip+replay_path]
 call log_fn
done:
 add rsp,0x148
 ret
startup_end:
# leaf helper: copy base and suffix without modifying r9d
join_path:
 xor eax,eax
copy_base:
 cmp eax,r9d
 jae copy_suffix
 mov r10b,BYTE PTR [rdx+rax]
 mov BYTE PTR [rcx+rax],r10b
 inc eax
 jmp copy_base
copy_suffix:
 mov r10b,BYTE PTR [r8]
 mov BYTE PTR [rcx+rax],r10b
 inc r8
 inc eax
 test r10b,r10b
 jne copy_suffix
 ret
.p2align 2
unwind_data:
 .byte 1,7,2,0,7,1
 .short 0x148/8
suffix_parent: .asciz "Timestone"
suffix_replay: .asciz "Timestone\\replays"
suffix_prefix: .asciz "Timestone\\replays\\Ares_"
ok_msg: .asciz "AresReplay: startup directory ready: %s"
error_msg: .asciz "AresReplay: startup directory FAILED: %s (Win32 error %u)"
fallback_msg: .asciz "AresReplay: executable path unavailable or too long; using relative replay directory"
.p2align 4
parent_path: .asciz "Timestone"
 .zero 260-10
replay_path: .asciz "Timestone\\replays"
 .zero 260-18
replay_prefix: .asciz "Timestone\\replays\\Ares_"
 .zero 160-24
