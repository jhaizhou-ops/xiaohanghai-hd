// 原程序和宿主之间的三个口子。安卓编的时候由 port/android/over.py 换成那边的写法；x86 没有这份，替身在 port/rt/host_x86.c。出处：d2r-mobile 头一版（46578a2b5），换栈和帧指针是这里加的
    .text
// ---------- 没人实现的名字 ----------
// 4,096 个小桩，第 k 个把 k 放进 x9。静态排好：手机上不许运行时造代码
    .globl _unimpl_stubs
    .p2align 3
_unimpl_stubs:
    .set k, 0
    .rept 4096
    movz x9, #k
    b unimpl_entry
    .set k, k + 1
    .endr
unimpl_entry:
    stp x29, x30, [sp, #-96]!
    mov x29, sp
    stp x0, x1, [sp, #16]
    stp x2, x3, [sp, #32]
    stp x4, x5, [sp, #48]
    stp x6, x7, [sp, #64]
    str x8, [sp, #80]
    mov x0, x9
    add x1, sp, #16
    bl _unimpl_c
    ldp x29, x30, [sp], #96
    ret

// ---------- 关口 ----------
// 改写过的代码先把 x29、x30 压在 [sp]，再 blr 过来，x30 就是这条关口的编号。帧 800 字节，放在原程序的栈上：
// x0–x30 ｜ 256 起 q0–q31 ｜ 768 nzcv ｜ 776 fpsr ｜ 780 fpcr ｜ 784 一节帧指针（上一节是改写器压的那对，这一节的返回点是关口本身）
    .globl _dm_gate
    .p2align 2
_dm_gate:
    sub sp, sp, #800
    stp x0, x1, [sp, #0]
    stp x2, x3, [sp, #16]
    stp x4, x5, [sp, #32]
    stp x6, x7, [sp, #48]
    stp x8, x9, [sp, #64]
    stp x10, x11, [sp, #80]
    stp x12, x13, [sp, #96]
    stp x14, x15, [sp, #112]
    stp x16, x17, [sp, #128]
    str x19, [sp, #152]
    stp x20, x21, [sp, #160]
    stp x22, x23, [sp, #176]
    stp x24, x25, [sp, #192]
    stp x26, x27, [sp, #208]
    stp x28, x29, [sp, #224]
    str x30, [sp, #240]
    stp q0, q1, [sp, #256]
    stp q2, q3, [sp, #288]
    stp q4, q5, [sp, #320]
    stp q6, q7, [sp, #352]
    stp q8, q9, [sp, #384]
    stp q10, q11, [sp, #416]
    stp q12, q13, [sp, #448]
    stp q14, q15, [sp, #480]
    stp q16, q17, [sp, #512]
    stp q18, q19, [sp, #544]
    stp q20, q21, [sp, #576]
    stp q22, q23, [sp, #608]
    stp q24, q25, [sp, #640]
    stp q26, q27, [sp, #672]
    stp q28, q29, [sp, #704]
    stp q30, q31, [sp, #736]
    mrs x9, nzcv
    mrs x10, fpsr
    mrs x11, fpcr
    add x29, sp, #784
    add x12, sp, #800
    str x9, [x29, #-16]
    stp w10, w11, [x29, #-8]
    stp x12, x30, [x29]
    mov x19, sp              // 叫 C 函数，x19 不会变
    mov x20, x30
    mov x0, sp
    bl _dm_gate_room
    mov sp, x0
    mov x0, x20
    mov x1, x19
    bl _gate_dispatch
    mov sp, x19
    ldr x9, [sp, #768]
    ldr w10, [sp, #776]
    ldr w11, [sp, #780]
    msr nzcv, x9
    msr fpsr, x10
    msr fpcr, x11
    ldp q0, q1, [sp, #256]
    ldp q2, q3, [sp, #288]
    ldp q4, q5, [sp, #320]
    ldp q6, q7, [sp, #352]
    ldp q8, q9, [sp, #384]
    ldp q10, q11, [sp, #416]
    ldp q12, q13, [sp, #448]
    ldp q14, q15, [sp, #480]
    ldp q16, q17, [sp, #512]
    ldp q18, q19, [sp, #544]
    ldp q20, q21, [sp, #576]
    ldp q22, q23, [sp, #608]
    ldp q24, q25, [sp, #640]
    ldp q26, q27, [sp, #672]
    ldp q28, q29, [sp, #704]
    ldp q30, q31, [sp, #736]
    ldr x30, [sp, #792]
    ldp x0, x1, [sp, #0]
    ldp x2, x3, [sp, #16]
    ldp x4, x5, [sp, #32]
    ldp x6, x7, [sp, #48]
    ldp x8, x9, [sp, #64]
    ldp x10, x11, [sp, #80]
    ldp x12, x13, [sp, #96]
    ldp x14, x15, [sp, #112]
    ldp x16, x17, [sp, #128]
    ldr x19, [sp, #152]      // x18 是苹果留给系统的，不许动；原程序自己的那个在线程槽里
    ldp x20, x21, [sp, #160]
    ldp x22, x23, [sp, #176]
    ldp x24, x25, [sp, #192]
    ldp x26, x27, [sp, #208]
    ldp x28, x29, [sp, #224]
    add sp, sp, #800
    ret

// ---------- 进原程序 ----------
// (入口, 参数, 栈顶)：从这儿往下的系统栈归关口用。x29 清零，回溯到这儿为止。原程序的线程自己叫 ExitThread，不会回来
    .globl _dm_thread_enter
    .p2align 2
_dm_thread_enter:
    mov x19, x0
    mov x20, x1
    mov x21, x2
    mov x0, sp
    bl _dm_gate_here
    mov x0, x20
    mov sp, x21
    mov x29, #0
    blr x19
    bl _dm_thread_returned
    brk #0
