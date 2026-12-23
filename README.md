# libinlAtomics

[English](/README.md) | [Russian](/README.ru.md)

Atomic operations for AArch64 built on inline asm: no function call, with the choice between LSE and LL/SC made at run time.

## The problem it solves

When you build for AArch64 without LSE but with outline atomics (usually the default in modern toolchains), GCC and Clang turn `fetch_add`, `fetch_or`, CAS and the other atomic builtins into calls to assembly functions from the compiler's runtime library. For example:

```asm
bl __aarch64_ldadd4_relax
```

The name reads as: AArch64, load-add, 4 bytes, relaxed memory order.

The libgcc sources (`libgcc/config/aarch64/lse.S`) state explicitly which registers these functions modify:

```
/* Temporary registers used.  Other than these, only the return value
   register (x0) and the flags are modified.  */
#define tmp0    16
#define tmp1    17
#define tmp2    15
#define tmp3    14
#define tmp4    13
```

For `fetch_*` this means that the function writes only to `x0`, `x15`, `x16` and `x17`, and only reads `x1` (the address). The `bl` instruction itself also overwrites `x30` (LR). The flags may be modified under this contract as well.

However, the compiler does not take advantage of this narrow contract. To the compiler, `__aarch64_ldadd4_relax` is an ordinary AAPCS64 call that may clobber every caller-saved register. So it either spills live values to the stack around the call, or places them in callee-saved registers in advance, which then have to be saved in the prologue. Either way, performance is lost.

## How it solves it

The library replaces the builtins with inline asm. Everything called inside `inlAtomic_*` is marked `always_inline`, so no function call remains and the compiler sees the exact list of registers in use.

Compiler flags alone cannot give you the same result:

| Option | Function call | Uses LSE | Runs on ARMv8.0 |
|---|---|---|---|
| Outline atomics (usually the default) | yes | yes, chosen at run time | yes |
| `-mno-outline-atomics` | no | no, LL/SC only | yes |
| `-march=armv8.1-a` | no | yes | no |
| libinlAtomics | no | yes, chosen at run time | yes |

The price of this approach is a flag check and both code paths at every call site, so the code gets bigger.

## API

Macros:

- `inlAtomic_fetch_add`
- `inlAtomic_fetch_and`
- `inlAtomic_fetch_or`
- `inlAtomic_fetch_xor`
- `inlAtomic_exchange`
- `inlAtomic_compare_exchange`

Extension: `inlAtomicEXTENSION_fetch_bic` atomically performs `a & ~b` and returns the old value. GCC and Clang have no builtin for this, while LSE has an instruction that maps to it directly: `LDCLR`. The C version uses `__typeof__`, so the compiler must support it.

### Accepted types

Below, **myintegral** means any integer type except 128-bit ones.

| Macro | Type of `*ptrObj` | Other arguments |
|---|---|---|
| `fetch_add` | myintegral (except `bool`) or a pointer | the second argument may have any integer type |
| `fetch_and`, `fetch_or`, `fetch_xor`, `fetch_bic` | myintegral (except `bool`) | |
| `exchange` | myintegral, `bool` or a pointer | the second argument must be convertible to the type of `*ptrObj` |
| `compare_exchange` | myintegral, `bool` or a pointer | `expected` must have the same type as `ptrObj`; `desired` must be convertible to the type of `*ptrObj` |

For pointers, `fetch_add` adds the value in bytes, not in elements (the same behavior as `__atomic_fetch_add`).

### Memory orders

`INLA_RELAXED`, `INLA_ACQUIRE`, `INLA_RELEASE`, `INLA_ACQ_REL`, `INLA_SEQ_CST`.

These are the library's own constants. Do not pass `__ATOMIC_*` in their place.

## When builtins are used instead of inline asm

- **ThreadSanitizer builds.** All `inlAtomic_*` macros switch to builtins so that TSan can add its instrumentation.
- **LSE is enabled at compile time** (`-march=armv8.1-a` or newer, `-march=armv8-a+lse`, or a suitable `-mcpu`). The compiler already emits the atomic instruction, such as `ldadd`, directly into the code.
- **The target is not AArch64.**

You can check which path was chosen with `LIBINLAUSED()`. It takes no arguments and returns `bool`: `true` means inline asm, `false` means builtins. The function is declared with C linkage even when compiled as C++, so its name is not mangled.

For this function to report correctly, `libinlAtomics.c` must be compiled with the same flags (in particular `-march`/`-mcpu` and `-fsanitize=thread`) as the code that calls `LIBINLAUSED()`.

## LSE detection

The library exports the symbol `haveLseAtomics`. It is initialized before `main` runs: `true` means the processor supports LSE, `false` means it does not.

## Requirements and limitations

- C11 / C++11 or newer.
- GCC or Clang.
- AArch64 ILP32 and purecap are not supported yet; hybrid is supported.

## Example

The example deliberately keeps 20 live values around a single atomic operation to make the cost of saving registers visible.

### Problem: the builtin

```c
void utekPtr(int* a);


int main(void) {
    int A;

    utekPtr(&A);

    int a,b,c,d,e,f,g,h,i,j,k,l,m,n,o,p,q,r,s,t ;
    __asm__ __volatile__ ("mov %0, xzr\n\t"
    "mov %1, xzr\n\t"
    "mov %2, xzr\n\t"
    "mov %3, xzr\n\t"
    "mov %4, xzr\n\t"
    "mov %5, xzr\n\t"
    "mov %6, xzr\n\t"
    "mov %7, xzr\n\t"
    "mov %8, xzr\n\t"
    "mov %9, xzr\n\t"
    "mov %10, xzr\n\t"
    "mov %11, xzr\n\t"
    "mov %12, xzr\n\t"
    "mov %13, xzr\n\t"
    "mov %14, xzr\n\t"
    "mov %15, xzr\n\t"
    "mov %16, xzr\n\t"
    "mov %17, xzr\n\t"
    "mov %18, xzr\n\t"
    "mov %19, xzr\n\t"
    :"=r"(a),"=r"(b),"=r"(c),"=r"(d),"=r"(e),"=r"(f),"=r"(g),"=r"(h),"=r"(i),"=r"(j),"=r"(k),"=r"(l),"=r"(m),"=r"(n),"=r"(o),"=r"(p),"=r"(q),"=r"(r),"=r"(s),"=r"(t)
    :
    :); //This conveniently displays the registers that the compiler assigned to the values a, b, c, ...

    __atomic_fetch_add(&A, 1, __ATOMIC_RELAXED);

    __asm__ __volatile__ ("orr xzr, %0, xzr\n\t"
    "orr xzr, %1, xzr\n\t"
    "orr xzr, %2, xzr\n\t"
    "orr xzr, %3, xzr\n\t"
    "orr xzr, %4, xzr\n\t"
    "orr xzr, %5, xzr\n\t"
    "orr xzr, %6, xzr\n\t"
    "orr xzr, %7, xzr\n\t"
    "orr xzr, %8, xzr\n\t"
    "orr xzr, %9, xzr\n\t"
    "orr xzr, %10, xzr\n\t"
    "orr xzr, %11, xzr\n\t"
    "orr xzr, %12, xzr\n\t"
    "orr xzr, %13, xzr\n\t"
    "orr xzr, %14, xzr\n\t"
    "orr xzr, %15, xzr\n\t"
    "orr xzr, %16, xzr\n\t"
    "orr xzr, %17, xzr\n\t"
    "orr xzr, %18, xzr\n\t"
    "orr xzr, %19, xzr\n\t"
    :
    :"r"(a),"r"(b),"r"(c),"r"(d),"r"(e),"r"(f),"r"(g),"r"(h),"r"(i),"r"(j),"r"(k),"r"(l),"r"(m),"r"(n),"r"(o),"r"(p),"r"(q),"r"(r),"r"(s),"r"(t)
    :);

    return 0;
}
```

Compiles to:

```asm
0000000000000000 <main>:
       0: a9b67bfd     	stp	x29, x30, [sp, #-0xa0]!
       4: 910003fd     	mov	x29, sp
       8: 910273e0     	add	x0, sp, #0x9c
       c: a90153f3     	stp	x19, x20, [sp, #0x10]
      10: a9025bf5     	stp	x21, x22, [sp, #0x20]
      14: a90363f7     	stp	x23, x24, [sp, #0x30]
      18: a9046bf9     	stp	x25, x26, [sp, #0x40]
      1c: a90573fb     	stp	x27, x28, [sp, #0x50]
      ;The values of the `calle saved` registers are pushed onto the stack, since
      ;the compiler below assigned these registers to us, and `main` will restore the original
      ;values of the `calle saved` registers when it exits.
      20: 94000000     	bl	0x20 <main+0x20>
		0000000000000020:  R_AARCH64_CALL26	utekPtr
      24: aa1f03f3     	mov	x19, xzr
      28: aa1f03f4     	mov	x20, xzr
      2c: aa1f03f5     	mov	x21, xzr
      30: aa1f03f6     	mov	x22, xzr
      34: aa1f03f7     	mov	x23, xzr
      38: aa1f03f8     	mov	x24, xzr
      3c: aa1f03f9     	mov	x25, xzr
      40: aa1f03fa     	mov	x26, xzr
      44: aa1f03fb     	mov	x27, xzr
      48: aa1f03fc     	mov	x28, xzr
      4c: aa1f03e2     	mov	x2, xzr
      50: aa1f03e3     	mov	x3, xzr
      54: aa1f03e4     	mov	x4, xzr
      58: aa1f03e5     	mov	x5, xzr
      5c: aa1f03e6     	mov	x6, xzr
      60: aa1f03e7     	mov	x7, xzr
      64: aa1f03e8     	mov	x8, xzr
      68: aa1f03e9     	mov	x9, xzr
      6c: aa1f03ea     	mov	x10, xzr
      70: aa1f03eb     	mov	x11, xzr
      74: 52800020     	mov	w0, #0x1                ; =1
      78: 910273e1     	add	x1, sp, #0x9c
      ;The compiler has assigned some caller-saved registers to the
      ;assembly insert, so
      ;it saves them on the stack in order to restore them later.
      7c: 290d0fe2     	stp	w2, w3, [sp, #0x68]
      80: 290e17e4     	stp	w4, w5, [sp, #0x70]
      84: 290f1fe6     	stp	w6, w7, [sp, #0x78]
      88: 291027e8     	stp	w8, w9, [sp, #0x80]
      8c: 29112fea     	stp	w10, w11, [sp, #0x88]
      90: 94000000     	bl	0x90 <main+0x90>
		0000000000000090:  R_AARCH64_CALL26	__aarch64_ldadd4_relax
      94: 294d0fe2     	ldp	w2, w3, [sp, #0x68]
      98: 294e17e4     	ldp	w4, w5, [sp, #0x70]
      9c: 294f1fe6     	ldp	w6, w7, [sp, #0x78]
      a0: 295027e8     	ldp	w8, w9, [sp, #0x80]
      a4: 29512fea     	ldp	w10, w11, [sp, #0x88]
      a8: aa1f027f     	orr	xzr, x19, xzr
      ac: aa1f029f     	orr	xzr, x20, xzr
      b0: aa1f02bf     	orr	xzr, x21, xzr
      b4: aa1f02df     	orr	xzr, x22, xzr
      b8: aa1f02ff     	orr	xzr, x23, xzr
      bc: aa1f031f     	orr	xzr, x24, xzr
      c0: aa1f033f     	orr	xzr, x25, xzr
      c4: aa1f035f     	orr	xzr, x26, xzr
      c8: aa1f037f     	orr	xzr, x27, xzr
      cc: aa1f039f     	orr	xzr, x28, xzr
      d0: aa1f005f     	orr	xzr, x2, xzr
      d4: aa1f007f     	orr	xzr, x3, xzr
      d8: aa1f009f     	orr	xzr, x4, xzr
      dc: aa1f00bf     	orr	xzr, x5, xzr
      e0: aa1f00df     	orr	xzr, x6, xzr
      e4: aa1f00ff     	orr	xzr, x7, xzr
      e8: aa1f011f     	orr	xzr, x8, xzr
      ec: aa1f013f     	orr	xzr, x9, xzr
      f0: aa1f015f     	orr	xzr, x10, xzr
      f4: aa1f017f     	orr	xzr, x11, xzr
      f8: 52800000     	mov	w0, #0x0                ; =0
      fc: a94153f3     	ldp	x19, x20, [sp, #0x10]
     100: a9425bf5     	ldp	x21, x22, [sp, #0x20]
     104: a94363f7     	ldp	x23, x24, [sp, #0x30]
     108: a9446bf9     	ldp	x25, x26, [sp, #0x40]
     10c: a94573fb     	ldp	x27, x28, [sp, #0x50]
     110: a8ca7bfd     	ldp	x29, x30, [sp], #0xa0
     114: d65f03c0     	ret
```

### Solution: libinlAtomics

```c
#include "libinlAtomics.h"


void utekPtr(int* a);


int main(void) {
    int A;

    utekPtr(&A);

    int a,b,c,d,e,f,g,h,i,j,k,l,m,n,o,p,q,r,s,t ;
    __asm__ __volatile__ ("mov %0, xzr\n\t"
    "mov %1, xzr\n\t"
    "mov %2, xzr\n\t"
    "mov %3, xzr\n\t"
    "mov %4, xzr\n\t"
    "mov %5, xzr\n\t"
    "mov %6, xzr\n\t"
    "mov %7, xzr\n\t"
    "mov %8, xzr\n\t"
    "mov %9, xzr\n\t"
    "mov %10, xzr\n\t"
    "mov %11, xzr\n\t"
    "mov %12, xzr\n\t"
    "mov %13, xzr\n\t"
    "mov %14, xzr\n\t"
    "mov %15, xzr\n\t"
    "mov %16, xzr\n\t"
    "mov %17, xzr\n\t"
    "mov %18, xzr\n\t"
    "mov %19, xzr\n\t"
    :"=r"(a),"=r"(b),"=r"(c),"=r"(d),"=r"(e),"=r"(f),"=r"(g),"=r"(h),"=r"(i),"=r"(j),"=r"(k),"=r"(l),"=r"(m),"=r"(n),"=r"(o),"=r"(p),"=r"(q),"=r"(r),"=r"(s),"=r"(t)
    :
    :);

    inlAtomic_fetch_add(&A, 1, INLA_RELAXED);

    __asm__ __volatile__ ("orr xzr, %0, xzr\n\t"
    "orr xzr, %1, xzr\n\t"
    "orr xzr, %2, xzr\n\t"
    "orr xzr, %3, xzr\n\t"
    "orr xzr, %4, xzr\n\t"
    "orr xzr, %5, xzr\n\t"
    "orr xzr, %6, xzr\n\t"
    "orr xzr, %7, xzr\n\t"
    "orr xzr, %8, xzr\n\t"
    "orr xzr, %9, xzr\n\t"
    "orr xzr, %10, xzr\n\t"
    "orr xzr, %11, xzr\n\t"
    "orr xzr, %12, xzr\n\t"
    "orr xzr, %13, xzr\n\t"
    "orr xzr, %14, xzr\n\t"
    "orr xzr, %15, xzr\n\t"
    "orr xzr, %16, xzr\n\t"
    "orr xzr, %17, xzr\n\t"
    "orr xzr, %18, xzr\n\t"
    "orr xzr, %19, xzr\n\t"
    :
    :"r"(a),"r"(b),"r"(c),"r"(d),"r"(e),"r"(f),"r"(g),"r"(h),"r"(i),"r"(j),"r"(k),"r"(l),"r"(m),"r"(n),"r"(o),"r"(p),"r"(q),"r"(r),"r"(s),"r"(t)
    :);

    return 0;
}
```

Compiles to:

```asm
0000000000000000 <main>:
       0: a9bb7bfd     	stp	x29, x30, [sp, #-0x50]!
       4: 910003fd     	mov	x29, sp
       8: 910133e0     	add	x0, sp, #0x4c
       c: a90153f3     	stp	x19, x20, [sp, #0x10]
       ;Only two “calle saved” registers were used, since the library requires two temporary
       ;registers and the assembly code requires a large number of registers; therefore,
       ;the compiler allocated x19 to the assembly code, while x20 is used as a register
       ;containing a pointer to the memory we want to fetch_add from.
      10: 94000000     	bl	0x10 <main+0x10>
		0000000000000010:  R_AARCH64_CALL26	utekPtr
      14: aa1f03e0     	mov	x0, xzr
      18: aa1f03e1     	mov	x1, xzr
      1c: aa1f03e2     	mov	x2, xzr
      20: aa1f03e3     	mov	x3, xzr
      24: aa1f03e4     	mov	x4, xzr
      28: aa1f03e5     	mov	x5, xzr
      2c: aa1f03e6     	mov	x6, xzr
      30: aa1f03e7     	mov	x7, xzr
      34: aa1f03e8     	mov	x8, xzr
      38: aa1f03e9     	mov	x9, xzr
      3c: aa1f03ea     	mov	x10, xzr
      40: aa1f03eb     	mov	x11, xzr
      44: aa1f03ed     	mov	x13, xzr
      48: aa1f03ee     	mov	x14, xzr
      4c: aa1f03ef     	mov	x15, xzr
      50: aa1f03f0     	mov	x16, xzr
      54: aa1f03f1     	mov	x17, xzr
      58: aa1f03f2     	mov	x18, xzr
      5c: aa1f03fe     	mov	x30, xzr
      60: aa1f03f3     	mov	x19, xzr
      64: 9000000c     	adrp	x12, 0x0 <main>
		0000000000000064:  R_AARCH64_ADR_GOT_PAGE	haveLseAtomics
	  ;This flag indicates that LSE is present; based on it, the library determines
	  ;whether to use LSE instructions or the ldxr/stxr loop.
      68: f940018c     	ldr	x12, [x12]
		0000000000000068:  R_AARCH64_LD64_GOT_LO12_NC	haveLseAtomics
      6c: 3940018c     	ldrb	w12, [x12]
      70: 3600038c     	tbz	w12, #0x0, 0xe0 <main+0xe0>
      74: 5280002c     	mov	w12, #0x1               ; =1
      78: 910133f4     	add	x20, sp, #0x4c
      7c: b82c028c     	ldadd	w12, w12, [x20]
      80: aa1f001f     	orr	xzr, x0, xzr
      84: aa1f003f     	orr	xzr, x1, xzr
      88: aa1f005f     	orr	xzr, x2, xzr
      8c: aa1f007f     	orr	xzr, x3, xzr
      90: aa1f009f     	orr	xzr, x4, xzr
      94: aa1f00bf     	orr	xzr, x5, xzr
      98: aa1f00df     	orr	xzr, x6, xzr
      9c: aa1f00ff     	orr	xzr, x7, xzr
      a0: aa1f011f     	orr	xzr, x8, xzr
      a4: aa1f013f     	orr	xzr, x9, xzr
      a8: aa1f015f     	orr	xzr, x10, xzr
      ac: aa1f017f     	orr	xzr, x11, xzr
      b0: aa1f01bf     	orr	xzr, x13, xzr
      b4: aa1f01df     	orr	xzr, x14, xzr
      b8: aa1f01ff     	orr	xzr, x15, xzr
      bc: aa1f021f     	orr	xzr, x16, xzr
      c0: aa1f023f     	orr	xzr, x17, xzr
      c4: aa1f025f     	orr	xzr, x18, xzr
      c8: aa1f03df     	orr	xzr, x30, xzr
      cc: aa1f027f     	orr	xzr, x19, xzr
      d0: 52800000     	mov	w0, #0x0                ; =0
      d4: a94153f3     	ldp	x19, x20, [sp, #0x10]
      d8: a8c57bfd     	ldp	x29, x30, [sp], #0x50
      dc: d65f03c0     	ret
      e0: a9025bf5     	stp	x21, x22, [sp, #0x20]
      e4: 910133f4     	add	x20, sp, #0x4c
      e8: 5280002c     	mov	w12, #0x1               ; =1
      ec: f9001bf7     	str	x23, [sp, #0x30]
      f0: 885f7e95     	ldxr	w21, [x20]
      f4: 0b0c02b6     	add	w22, w21, w12
      f8: 88177e96     	stxr	w23, w22, [x20]
      fc: 35ffffb7     	cbnz	w23, 0xf0 <main+0xf0>
     100: f9401bf7     	ldr	x23, [sp, #0x30]
     104: a9425bf5     	ldp	x21, x22, [sp, #0x20]
     108: 17ffffde     	b	0x80 <main+0x80>
```

### What changed

| | Builtin | libinlAtomics (LSE path) |
|---|---|---|
| Stack frame size | 160 bytes | 80 bytes |
| Callee-saved registers saved in the prologue, excluding `x29`/`x30` | 10 | 2 |
| Saves and restores around the atomic | 5 `stp` + 5 `ldp` | none |
| LSE flag check | inside the called function | inline: `adrp`, `ldr`, `ldrb`, `tbz` |

Without LSE, the LL/SC branch additionally saves `x21`–`x23`, but only on its own path.

This is a synthetic example: in ordinary code the gain depends on how many values the compiler has to carry across the atomic operation. The gain can also be larger when values in the `v` registers (used for float/double/SIMD) are live across the atomic builtin.

This matters most for 128-bit NEON values: AAPCS64 preserves only the low 64 bits of v8–v15 across a call, so a live 128-bit vector cannot stay in any register across bl and has to be spilled.


All tests were conducted on:
```
aarch64-linux-gnu-gcc (GCC) 16.2.0
Copyright (C) 2026 Free Software Foundation, Inc.
This is free software; see the source for copying conditions.  There is NO
warranty; not even for MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
```

The behavior has also been confirmed on clang:
```
clang version 23.1.7
Target: x86_64-pc-linux-gnu
Thread model: posix
InstalledDir: /usr/bin
```

I should mention that even if clang/gcc release an update in the near future that causes
the compiler to start using the atomic function call contract, or if the function calls themselves disappear entirely,
this will not fix the problem on all older compilers; libinlAtomics, however, will fix it.