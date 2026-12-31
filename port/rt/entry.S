// x86-64 两个方向的转接。主体是 System V 约定（Mac）；Windows 约定的在文件末尾
#ifdef __APPLE__
#define SYM(x) _##x
#else
#define SYM(x) x
#endif
// 门是 5 字节的 call，返回地址减去“门的位置＋5”就是函数地址。门怎么摆见 port.c 的 port_stubs
#ifdef _WIN32
#define DOOR 10
#define DOOR_SRET 15
#else
#define DOOR 5
#define DOOR_SRET 13
#endif
    .intel_syntax noprefix
    .text
// 我们的代码调了原程序的地址：那里是 call 过来的，栈顶是 地址+5，下面才是真正的返回处
    .globl SYM(port_enter), SYM(port_enter_sret)
    .p2align 4
SYM(port_enter_sret):
    pop rax
    sub rax, DOOR_SRET
    mov r10d, 1
    jmp 1f
    .p2align 4
SYM(port_enter):
    pop rax
    sub rax, DOOR
    xor r10d, r10d
1:  push rbp
    mov rbp, rsp
    sub rsp, 208                        // Args：v 0–127，r 128–175，to 176，kind 184，stack 192
    movaps [rsp], xmm0
    movaps [rsp+16], xmm1
    movaps [rsp+32], xmm2
    movaps [rsp+48], xmm3
    movaps [rsp+64], xmm4
    movaps [rsp+80], xmm5
    movaps [rsp+96], xmm6
    movaps [rsp+112], xmm7
    mov [rsp+128], rdi
    mov [rsp+136], rsi
    mov [rsp+144], rdx
    mov [rsp+152], rcx
    mov [rsp+160], r8
    mov [rsp+168], r9
    mov [rsp+176], rax
    mov [rsp+184], r10
    lea rax, [rbp+16]                   // 第七个参数起；它前一格是返回地址
    mov [rsp+192], rax
    mov rdi, rsp
    call SYM(port_enter_c)
    movaps xmm0, [rsp]
    movaps xmm1, [rsp+16]
    mov rax, [rsp+128]
    mov rdx, [rsp+136]
    leave
    ret
// port_host(C*, 函数)：原程序调我们的函数。x0–x5 进寄存器，x6、x7 和栈上的八格进栈
#ifdef _WIN32
#define port_host port_host_sysv
#endif
    .globl SYM(port_host)
    .p2align 4
SYM(port_host):
    push rbp
    mov rbp, rsp
    push rbx
    sub rsp, 88
    mov rbx, rdi
    mov r11, rsi
    mov rax, [rbx+48]
    mov [rsp], rax
    mov rax, [rbx+56]
    mov [rsp+8], rax
    mov r10, [rbx+248]
    movups xmm0, [r10]
    movups xmm1, [r10+16]
    movups xmm2, [r10+32]
    movups xmm3, [r10+48]
    movups [rsp+16], xmm0
    movups [rsp+32], xmm1
    movups [rsp+48], xmm2
    movups [rsp+64], xmm3
    mov rdi, [rbx]
    mov rsi, [rbx+8]
    mov rdx, [rbx+16]
    mov rcx, [rbx+24]
    mov r8, [rbx+32]
    mov r9, [rbx+40]
    movaps xmm0, [rbx+256]
    movaps xmm1, [rbx+272]
    movaps xmm2, [rbx+288]
    movaps xmm3, [rbx+304]
    movaps xmm4, [rbx+320]
    movaps xmm5, [rbx+336]
    movaps xmm6, [rbx+352]
    movaps xmm7, [rbx+368]
    mov eax, 8
    call r11
    mov [rbx], rax
    mov [rbx+8], rdx
    movaps [rbx+256], xmm0
    movaps [rbx+272], xmm1
    add rsp, 88
    pop rbx
    pop rbp
    ret
#ifdef _WIN32
// Windows 约定的普通函数指针调进来：rcx rdx r8 r9 和 xmm0–3 按位置。它以为 rsi、rdi、xmm6–15 不会变，这里替它存着
    .globl port_enter_ms
    .p2align 4
port_enter_ms:
    pop rax
    sub rax, 5
    push rbp
    mov rbp, rsp
    push rsi
    push rdi
    sub rsp, 368                        // Args 0–207，xmm6–15 在 208–367
    movaps [rsp], xmm0
    movaps [rsp+16], xmm1
    movaps [rsp+32], xmm2
    movaps [rsp+48], xmm3
    movaps [rsp+208], xmm6
    movaps [rsp+224], xmm7
    movaps [rsp+240], xmm8
    movaps [rsp+256], xmm9
    movaps [rsp+272], xmm10
    movaps [rsp+288], xmm11
    movaps [rsp+304], xmm12
    movaps [rsp+320], xmm13
    movaps [rsp+336], xmm14
    movaps [rsp+352], xmm15
    mov [rsp+128], rcx
    mov [rsp+136], rdx
    mov [rsp+144], r8
    mov [rsp+152], r9
    mov [rsp+176], rax
    mov qword ptr [rsp+184], 2
    lea rax, [rbp+16]                   // 32 字节空格起；它前一格是返回地址
    mov [rsp+192], rax
    mov rdi, rsp
    call port_enter_c
    movaps xmm0, [rsp]
    movaps xmm6, [rsp+208]
    movaps xmm7, [rsp+224]
    movaps xmm8, [rsp+240]
    movaps xmm9, [rsp+256]
    movaps xmm10, [rsp+272]
    movaps xmm11, [rsp+288]
    movaps xmm12, [rsp+304]
    movaps xmm13, [rsp+320]
    movaps xmm14, [rsp+336]
    movaps xmm15, [rsp+352]
    mov rax, [rsp+128]
    mov rdx, [rsp+136]
    add rsp, 368
    pop rdi
    pop rsi
    pop rbp
    ret
// 跳转点：编译器自带的那对在 Windows 的栈帧下会还原错，系统的那对要照异常表一层层退。这一对只存该存的寄存器
    .globl port_set, port_jump
    .p2align 4
port_set:
    mov [rcx], rbx
    mov [rcx+8], rbp
    mov [rcx+16], rsi
    mov [rcx+24], rdi
    mov [rcx+32], r12
    mov [rcx+40], r13
    mov [rcx+48], r14
    mov [rcx+56], r15
    lea rax, [rsp+8]
    mov [rcx+64], rax
    mov rax, [rsp]
    mov [rcx+72], rax
    movups [rcx+80], xmm6
    movups [rcx+96], xmm7
    movups [rcx+112], xmm8
    movups [rcx+128], xmm9
    movups [rcx+144], xmm10
    movups [rcx+160], xmm11
    movups [rcx+176], xmm12
    movups [rcx+192], xmm13
    movups [rcx+208], xmm14
    movups [rcx+224], xmm15
    xor eax, eax
    ret
    .p2align 4
port_jump:
    mov eax, edx
    mov rbx, [rcx]
    mov rbp, [rcx+8]
    mov rsi, [rcx+16]
    mov rdi, [rcx+24]
    mov r12, [rcx+32]
    mov r13, [rcx+40]
    mov r14, [rcx+48]
    mov r15, [rcx+56]
    movups xmm6, [rcx+80]
    movups xmm7, [rcx+96]
    movups xmm8, [rcx+112]
    movups xmm9, [rcx+128]
    movups xmm10, [rcx+144]
    movups xmm11, [rcx+160]
    movups xmm12, [rcx+176]
    movups xmm13, [rcx+192]
    movups xmm14, [rcx+208]
    movups xmm15, [rcx+224]
    mov rsp, [rcx+64]
    jmp qword ptr [rcx+72]
// port_host_ms(C*, 函数)，自己是 System V 约定：原程序调我们按 Windows 约定编的函数。整数、浮点两套都填，参数只有一类时怎么排都对；
// 混着传的函数要登记（port/win/abi.c），那里先把 x、v 按位置排好再进来
    .globl port_host_ms
    .p2align 4
port_host_ms:
    push rbp
    mov rbp, rsp
    push rbx
    sub rsp, 136                        // 空格 32，x4–x7 32，原程序栈上的 64
    mov rbx, rdi
    mov r11, rsi
    mov r10, [rbx+248]
    movups xmm0, [r10]
    movups xmm1, [r10+16]
    movups xmm2, [r10+32]
    movups xmm3, [r10+48]
    movups [rsp+64], xmm0
    movups [rsp+80], xmm1
    movups [rsp+96], xmm2
    movups [rsp+112], xmm3
    movups xmm0, [rbx+32]
    movups xmm1, [rbx+48]
    movups [rsp+32], xmm0
    movups [rsp+48], xmm1
    mov rcx, [rbx]
    mov rdx, [rbx+8]
    mov r8, [rbx+16]
    mov r9, [rbx+24]
    movaps xmm0, [rbx+256]
    movaps xmm1, [rbx+272]
    movaps xmm2, [rbx+288]
    movaps xmm3, [rbx+304]
    call r11
    mov [rbx], rax
    movaps [rbx+256], xmm0
    add rsp, 136
    pop rbx
    pop rbp
    ret
#endif
#ifdef __APPLE__
    .subsections_via_symbols
#endif
