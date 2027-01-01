# Minimal ABI fixture. Section starts at RVA 0x100000 in the test host.
# Only the locations checked by the plugin and synthetic functions are present.
.intel_syntax noprefix
.section .fixture,"xw"
.global pool, mockMenu, mockSelection
pool: .space 72
.global mockRoll, mockRollA, rolled, saved
rolled: .quad 0
saved: .quad 0
.org 0x1e64f0-0x100000
mockAssign:
    .byte 0x40,0x57
    push r12
    push r13
    push r14
    push r15
    pop r15
    pop r14
    pop r13
    pop r12
    pop rdi
    test r8, r8
    jne invalidArg
copy:
    mov al, [rdx]
    mov [rcx], al
    inc rdx
    inc rcx
    test al, al
    jne copy
    ret
invalidArg:
    mov byte ptr [rcx], 0
    ret
.org 0x311b80-0x100000
    .byte 0x48,0x89,0x5c,0x24,8,0x57,0x48,0x83,0xec,0x20,0x8b,0xf9
    mov rax, [rip+saved]
    add rsp,32
    pop rdi
    ret
.org 0x352100-0x100000
readLine:
    mov rax, [rcx]
    ret
.org 0x415660-0x100000
mockSelection:
    push r13
    push r15
    sub rsp, 40
    mov r15, rcx
    mov r13, rdx
    mov r9d,4
    jmp select
.org 0x415684-0x100000
select:
    .byte 0x49,0x8b,0xd5,0x49,0x8b,0xcf
    call current
    add rsp, 40
    pop r15
    pop r13
    ret
mockRoll:
    sub rsp, 40
    jmp rollB
mockRollA:
    sub rsp, 40
    jmp rollA
.org 0x4163e1-0x100000
    .byte 0x49,0x8b,0xd7,0x49,0x8b,0xcd
rollA:
    call current
    add rsp,40
    ret
.org 0x416433-0x100000
    .byte 0x49,0x8b,0xcd,0x44,0x8b,0xcb
rollB:
    call current
    add rsp,40
    ret
.org 0x416600-0x100000
current:
    mov rax, [rip+rolled]
    ret
.org 0x4168e0-0x100000
mockMenu:
    push rdi
    push r15
    sub rsp, 40
    mov rdi, r8
    movzx r15d, r9b
    jmp prompt
.org 0x41690f-0x100000
    .byte 0x44,0x0f,0xb6,0xfa,0x48,0x8b,0xf9
.org 0x41696e-0x100000
    .byte 0x45,0x33,0xc0,0x48,0x8d,0x4c,0x24,0x20
prompt:
    call mockAssign
    .byte 0x48,0x8b,0xcf
    add rsp, 40
    pop r15
    pop rdi
    ret
.org 0x693c30-0x100000
    jmp readLine

# Only the Scaleform signatures are required by the registration test.
# tests/scaleform.cpp exercises the actual calls with mock objects.
.section .gfxtest,"xr"
.org 0x6bb0
    .byte 0x8b,0x42,0x08,0x25,0x8f,0,0,0,0x83,0xf8,6

# The dialogue constructor calls the base constructor before movie load.
.section .dialog,"xr"
.global mockDialogueBase
.org 0xef0
mockDialogueBase:
    push rdi
    push r14
    sub rsp, 40
.org 0xef8,0x90
    .byte 0x48,0x8b,0xf9
    call mockBase
    .byte 0x45,0x33,0xf6
    add rsp, 40
    pop r14
    pop rdi
    ret

# HUDMenu assigns its model's name to the menu's renderer field.
.org 0xc47c
    lea rcx, [r14+0x48]
    mov byte ptr [r14+0x64],5
    mov rdx, [rip+hudScreen]
    add rdx, 0x10
    call assignName

# An incompatible PlayUISound must disable audio alone.
.section .audio,"xr"
.org 0x570
    ret

.section .menubase,"xr"
.org 0x640
mockBase:
    inc dword ptr [rcx]
    mov rax,rcx
    ret
.org 0x6cf
    lea rcx,[rdi+0x48]
    mov rdx,[rip+flatScreen]
    add rdx,0x10
    call assignName

.section .fixed,"xr"
.org 0x380
assignName:
    .byte 0x40,0x53
    sub rsp,0x20
    mov r8,[rdx]
    .byte 0x48,0x8b,0xd9
    mov [rbx],r8
    inc dword ptr [rip+nameAssignments]
    mov rax,rbx
    add rsp,0x20
    pop rbx
    ret

.section .models,"rw"
.global flatScreen,hudScreen,nameAssignments
.org 0xe40
flatScreen: .quad 0
.org 0xeb8
hudScreen: .quad 0
nameAssignments: .long 0
