//
// Created by WhoIM on 10/5/26.
//

#ifndef TMPPR_LIBINLATOMICS_H
#define TMPPR_LIBINLATOMICS_H

#ifdef __cplusplus
extern "C" {
	bool LIBINLAUSED();
}
#else
_Bool LIBINLAUSED(void);
#endif


#ifdef __has_feature
	#define UnderTSANFeature (__has_feature(thread_sanitizer))
#else
	#define UnderTSANFeature (0)
#endif


#if (defined(__SANITIZE_THREAD__) | UnderTSANFeature)
	#define UnderTSAN (1)
#else
	#define UnderTSAN (0)
#endif



#if ((defined(__aarch64__) && !defined(__ARM_FEATURE_ATOMICS)) && !UnderTSAN ) && defined(__linux__) && defined(__GNUC__)


#ifndef __cplusplus

#ifndef __STDC_VERSION__
#error "__STDC_VERSION__ not defined, and support C11/C++11"
#endif


extern _Bool haveLseAtomics
#else
extern bool haveLseAtomics
#endif
 __attribute__((visibility("default")));

#ifdef __clang__
	#if __clang_major__ >= 11
		#define asm_inline __asm__ __inline__
	#else
		#define asm_inline __asm__
	#endif
#else

	#if (__GNUC__ > 8) || (__GNUC__ == 8 && __GNUC_MINOR__ >= 3)
		#define asm_inline __asm__ __inline__
	#else
		#define asm_inline __asm__
	#endif

#endif

#ifndef STRINGIFY_RAW
#define STRINGIFY_RAW(a) #a
#endif

#ifndef STRINGIFY
#define STRINGIFY(a) STRINGIFY_RAW(a)
#endif


#define bszQualToRegSz "w"
#define hszQualToRegSz "w"
#define wszQualToRegSz "w"
#define dszQualToRegSz "x"

#define bszQualToLDSTR "b"
#define hszQualToLDSTR "h"
#define wszQualToLDSTR ""
#define dszQualToLDSTR ""

//get register size with size qualifier
#define getRegSZWithSZQ(sizeQualifier) sizeQualifier##szQualToRegSz
#define getLDSTSSzWithSZQ(sizeQualifier) sizeQualifier##szQualToLDSTR

//b - for byte, h - for halfword, w - for word, d - for double word
#define ArmCasNoLse_RAW(obj, oldV, inExpect, desired, sizeQualifier, releaseLi, acquireLi) \
asm_inline ( \
".Lloop%=:  \n\t" \
"ld" STRINGIFY(acquireLi) "xr" getLDSTSSzWithSZQ(sizeQualifier)" %" getRegSZWithSZQ(sizeQualifier) "[oldVReg], %[objMem]\n\t" \
"cmp %" getRegSZWithSZQ(sizeQualifier) "[inExpectReg], %" getRegSZWithSZQ(sizeQualifier) "[oldVReg]\n\t" \
"b.ne .Lexit%=\n\t" \
"st" STRINGIFY(releaseLi) "xr" getLDSTSSzWithSZQ(sizeQualifier) " %w[oldVReg], %" getRegSZWithSZQ(sizeQualifier) "[des], %[objMem]\n\t" \
"cbnz %w[oldVReg], .Lloop%=\n\t" \
"mov %" getRegSZWithSZQ(sizeQualifier) "[oldVReg], %" getRegSZWithSZQ(sizeQualifier) "[inExpectReg]\n\t" \
".Lexit%=:\n\t" \
: \
[objMem] "+Q"(*obj), \
[oldVReg] "=&r"(oldV) \
: \
[inExpectReg] "r"(inExpect), \
[des] "r"(desired) \
: "cc" \
);


#define ArmCasNoLse(obj, oldV, inExpect, desired, sizeQualifier, releaseLi, acquireLi) \
	ArmCasNoLse_RAW(obj, oldV, inExpect, desired, sizeQualifier, releaseLi, acquireLi)

//Possible values for `sizeQualifiers` and what they do:
// 0 - casal for byte
// 1 - casal for halfword
// 2 - casal for word
// 3 - casal for double word
//oldV required a uint64_t
#define ArmCasLse_RAW(obj, oldV, desired, sizeQualifier, memOrder) \
asm_inline ( \
".irp regN, 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31\n\t" \
".ifdef .LLIBINLAEAT_x\\regN\n\t\t.if .LLIBINLAEAT_x\\regN != \\regN\n\t\t\t.error \".LLIBINLAEAT_x\\regN It must be defined as \\regN in Cpython.\"\n\t\t.endif\n\t.else\n\t\t.equ .LLIBINLAEAT_x\\regN, \\regN\n\t.endif\n\t" \
".endr\n\t" \
".inst 0x8A07C00 | (" STRINGIFY(sizeQualifier)"<<30) | (.LLIBINLAEAT_%x[oldVReg] << 16) | (.LLIBINLAEAT_%x[des]) | (.LLIBINLAEAT_%x[objReg] << 5) | " STRINGIFY(memOrder) "\n\t" \
: \
[objMem] "+Q"(*obj), \
[oldVReg] "+r"(oldV) \
: \
[des] "r"(desired), \
[objReg] "r"(obj) \
:);

// CASP requires the first operand to be even and the second to be odd, so aliasing between the first and second registers must be disallowed to prevent the compiler from generating:
// casp x0, x0, ...
//But the following is allowed:
// casp x0, x1, x0, x1, x[0]

// For FEAT_LSE128, SWPP and LDCLRP require different first two registers; for example, the following is not allowed:
// swpp x0, x0, [x1]



#ifndef GLUE2_RAW
#define GLUE2_RAW(a,b) a##b
#endif

#ifndef GLUE2
#define GLUE2(a,b) GLUE2_RAW(a,b)
#endif

#ifndef GLUE3
#define GLUE3(a,b,c) GLUE2(GLUE2(a,b), c)
#endif


#ifndef GLUE4
#define GLUE4(a,b,c,d) GLUE2(GLUE3(a,b,c),d)
#endif

#ifndef GLUE5
#define GLUE5(a,b,c,d,e) GLUE3(GLUE3(a,b,c),d,e)
#endif

#ifndef GLUE6
#define GLUE6(a,b,c,d,e,f) GLUE2(GLUE5(a,b,c,d,e),f)
#endif


//b - for byte, h - for halfword, w - for word, d - for double word
#define RMWAsm_RAW(instruction, sizeQualifier, releaseLi, acquireLi, instructionOperand, ptrObj, oldValue) \
unsigned char tmpReg; \
unsigned char tmpReg2; \
asm_inline  ( \
".Lloop%=:  \n\t" \
"ld" STRINGIFY(acquireLi) "xr" getLDSTSSzWithSZQ(sizeQualifier) " %" getRegSZWithSZQ(sizeQualifier) "[out], %[memMod]\n\t" \
instruction " %" getRegSZWithSZQ(sizeQualifier) "[tmpRG], %" getRegSZWithSZQ(sizeQualifier) "[out], %" getRegSZWithSZQ(sizeQualifier) "[operand]\n\t" \
"st" STRINGIFY(releaseLi) "xr" getLDSTSSzWithSZQ(sizeQualifier) " %w[tmpRG2], %" getRegSZWithSZQ(sizeQualifier) "[tmpRG], %[memMod]\n\t" \
"cbnz %w[tmpRG2], .Lloop%=\n\t" \
: [out] "=&r"(oldValue), \
[memMod] "+Q"(*ptrObj),  \
[tmpRG] "=&r"(tmpReg), \
[tmpRG2] "=&r"(tmpReg2) \
: [operand] "r"(instructionOperand) \
:);



//b - for byte, h - for halfword, w - for word, d - for double word
#define RMWAsm(instruction, sizeQualifier, releaseLi, acquireLi, instructionOperand, ptrObj, oldValue) \
	RMWAsm_RAW(instruction, sizeQualifier, releaseLi, acquireLi, instructionOperand, ptrObj, oldValue)



#define RMWLSEAsm_RAW(instruction, sizeQualifier, memOrder, oldV, operandForInstr, memRMW) \
asm_inline ( \
".irp regN, 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31\n\t" \
".ifdef .LLIBINLAEAT_x\\regN\n\t\t.if .LLIBINLAEAT_x\\regN != \\regN\n\t\t\t.error \".LLIBINLAEAT_x\\regN It must be defined as \\regN in Cpython.\"\n\t\t.endif\n\t.else\n\t\t.equ .LLIBINLAEAT_x\\regN, \\regN\n\t.endif\n\t" \
".endr\n\t" \
".inst " STRINGIFY(instruction) " | " STRINGIFY(memOrder) " | (" STRINGIFY(sizeQualifier) " <<30) | (.LLIBINLAEAT_%x[oldVObj]) | (.LLIBINLAEAT_%x[opreandI] << 16 ) | (.LLIBINLAEAT_%x[memReg] << 5 )\n\t" \
: \
[memRMWModif] "+Q"(*memRMW), \
[oldVObj] "=r"(oldV) \
: \
[opreandI] "r"(operandForInstr), \
[memReg] "r"(memRMW) \
:);


#define CONVRMWLIBINLARELEASE 0x400000
#define CONVRMWLIBINLAACQUIRE 0x800000
#define CONVRMWLIBINLAACQ_REL 0xC00000
#define CONVRMWLIBINLASEQ_CST CONVRMWLIBINLAACQ_REL
#define CONVRMWLIBINLARELAXED 0x000000

#define CONVCASLIBINLARELEASE 0x8000
#define CONVCASLIBINLAACQUIRE 0x400000
#define CONVCASLIBINLAACQ_REL (CONVCASLIBINLAACQUIRE | CONVCASLIBINLARELEASE)
#define CONVCASLIBINLASEQ_CST CONVCASLIBINLAACQ_REL
#define CONVCASLIBINLARELAXED 0x0


#define ArmCasLse(obj, oldV, desired, sizeQualifier, memOrder) \
ArmCasLse_RAW(obj, oldV, desired, sizeQualifier, GLUE2(CONVCAS,memOrder))


#define RMWLseAsm(instruction, sizeQualifier, memOrder, oldV, operandForInstr, memRMW) \
    RMWLSEAsm_RAW(instruction, sizeQualifier, GLUE2(CONVRMW,memOrder), oldV, operandForInstr, memRMW)

//Possible values for `sizeQualifiers` and what they do:
// 0 - casal for byte
// 1 - casal for halfword
// 2 - casal for word
// 3 - casal for double word
#define ArmFetchAddLse(obj, oldValue, operandAdd, sizeQualifier, memOrder) \
RMWLseAsm(0x38200000, sizeQualifier, memOrder, oldValue, operandAdd, obj);

#define ArmFetchXorLse(obj, oldValue, operandXor, sizeQualifier, memOrder) \
RMWLseAsm(0x38202000, sizeQualifier, memOrder, oldValue, operandXor, obj);

//Operation: *obj = *obj & ~operandbic
//This is bic
#define ArmFetchBicLse(obj, oldValue, operandbic, sizeQualifier, memOrder) \
RMWLseAsm(0x38201000, sizeQualifier, memOrder, oldValue, operandbic, obj);

#define ArmFetchOrLse(obj, oldValue, operandOr, sizeQualifier, memOrder) \
RMWLseAsm(0x38203000, sizeQualifier, memOrder, oldValue, operandOr, obj);

#define ArmFetchExchangeLse(obj, oldValue, operandExchange, sizeQualifier, memOrder) \
RMWLseAsm(0x38208000, sizeQualifier, memOrder, oldValue, operandExchange, obj);


//Possible values for `sizeQualifiers` and what they do:
//b - for byte, h - for halfword, w - for word, d - for double word
#define ArmFetchAdd(obj, oldValue, operandAdd, sizeQualifier, releaseLi, acquireLi) \
	RMWAsm("add", sizeQualifier, releaseLi, acquireLi, operandAdd, obj, oldValue);

#define ArmFetchXor(obj, oldValue, operandXor, sizeQualifier, releaseLi, acquireLi) \
	RMWAsm("eor", sizeQualifier, releaseLi, acquireLi, operandXor, obj, oldValue);

//This is bic
#define ArmFetchBic(obj, oldValue, operandbic, sizeQualifier, releaseLi, acquireLi) \
	RMWAsm("bic", sizeQualifier, releaseLi, acquireLi, operandbic, obj, oldValue);

#define ArmFetchOr(obj, oldValue, operandOr, sizeQualifier, releaseLi, acquireLi) \
	RMWAsm("orr", sizeQualifier, releaseLi, acquireLi, operandOr, obj, oldValue);


#define ArmFetchExchange(obj, oldValue, operandExch, sizeQualifier, releaseLi, acquireLi) \
unsigned int tmpReg; \
asm_inline  ( \
".Lloop%=:  \n\t" \
"ld" STRINGIFY(acquireLi) "xr" getLDSTSSzWithSZQ(sizeQualifier) " %" getRegSZWithSZQ(sizeQualifier) "[out], %[memMod]\n\t" \
"st" STRINGIFY(releaseLi) "xr" getLDSTSSzWithSZQ(sizeQualifier) " %w[tmpRG], %" getRegSZWithSZQ(sizeQualifier) "[operand], %[memMod]\n\t" \
"cbnz %w[tmpRG], .Lloop%=\n\t" \
: [out] "=&r"(oldValue), \
[memMod] "+Q"(*obj),  \
[tmpRG] "=&r"(tmpReg) \
: [operand] "r"(operandExch) \
:);



#define INLA_RELAXED 0
#define INLA_RELEASE 1
#define INLA_ACQUIRE 2
#define INLA_ACQ_REL 3
#define INLA_SEQ_CST 4

#define INLA_PRAGMA(a) _Pragma(#a)

#define INLAWARNCAS0
#define INLAWARNCAS1 INLA_PRAGMA(GCC warning "Invalid mem order for fail in CAS, valid only: INLA_ACQUIRE, INLA_SEQ_CST, INLA_RELAXED")
#define INLAWARNCAS2
#define INLAWARNCAS3 INLA_PRAGMA(GCC warning "Invalid mem order for fail in CAS, valid only: INLA_ACQUIRE, INLA_SEQ_CST, INLA_RELAXED")
#define INLAWARNCAS4



#ifndef __cplusplus
#include <stdint.h>
#include <stddef.h>


_Static_assert(sizeof(void*) == sizeof(uintptr_t), "The sizes of `ptrdiff_t` and `void*` must be the same in order to cast to the same size.");
_Static_assert(sizeof(void*) <= 8, "Invalid void* sizeof");
// These checks are required for functions such as:
// inlAtomic_exchange_voidp_relaxed



typedef uint8_t INLA_RELEASE_T;
typedef uint16_t INLA_ACQUIRE_T;
typedef uint32_t INLA_ACQ_REL_T;
typedef INLA_ACQ_REL_T INLA_SEQ_CST_T;
typedef uint64_t INLA_RELAXED_T;



#define LIBINLACONVDEFMEM_0 (INLA_RELAXED_T)0
#define LIBINLACONVDEFMEM_1 (INLA_RELEASE_T)0
#define LIBINLACONVDEFMEM_2 (INLA_ACQUIRE_T)0
#define LIBINLACONVDEFMEM_3 (INLA_ACQ_REL_T)0
#define LIBINLACONVDEFMEM_4 (INLA_SEQ_CST_T)0


#define LIBINLACONVCASMEM_00 (INLA_RELAXED_T)0
#define LIBINLACONVCASMEM_01 (INLA_ACQ_REL_T)0
#define LIBINLACONVCASMEM_02 (INLA_ACQUIRE_T)0
#define LIBINLACONVCASMEM_03 (INLA_ACQ_REL_T)0
#define LIBINLACONVCASMEM_04 (INLA_ACQ_REL_T)0
#define LIBINLACONVCASMEM_10 (INLA_RELEASE_T)0
#define LIBINLACONVCASMEM_11 (INLA_ACQ_REL_T)0
#define LIBINLACONVCASMEM_12 (INLA_ACQ_REL_T)0
#define LIBINLACONVCASMEM_13 (INLA_ACQ_REL_T)0
#define LIBINLACONVCASMEM_14 (INLA_ACQ_REL_T)0
#define LIBINLACONVCASMEM_20 (INLA_ACQUIRE_T)0
#define LIBINLACONVCASMEM_21 (INLA_ACQ_REL_T)0
#define LIBINLACONVCASMEM_22 (INLA_ACQUIRE_T)0
#define LIBINLACONVCASMEM_23 (INLA_ACQ_REL_T)0
#define LIBINLACONVCASMEM_24 (INLA_ACQ_REL_T)0
#define LIBINLACONVCASMEM_30 (INLA_ACQ_REL_T)0
#define LIBINLACONVCASMEM_31 (INLA_ACQ_REL_T)0
#define LIBINLACONVCASMEM_32 (INLA_ACQ_REL_T)0
#define LIBINLACONVCASMEM_33 (INLA_ACQ_REL_T)0
#define LIBINLACONVCASMEM_34 (INLA_ACQ_REL_T)0
#define LIBINLACONVCASMEM_40 (INLA_ACQ_REL_T)0
#define LIBINLACONVCASMEM_41 (INLA_ACQ_REL_T)0
#define LIBINLACONVCASMEM_42 (INLA_ACQ_REL_T)0
#define LIBINLACONVCASMEM_43 (INLA_ACQ_REL_T)0
#define LIBINLACONVCASMEM_44 (INLA_ACQ_REL_T)0



_Static_assert(__builtin_types_compatible_p(INLA_ACQ_REL_T, INLA_SEQ_CST_T), "The INLA_SEQ_CST_T and INLA_ACQ_REL_T types must be the same, because otherwise the `isCompatibleMemOrder` check will fail for the INLA_SEQ_CST_T type.");

// If the type for `seq_cst` is updated, it should be added to the `isCompatibleMemOrder` table.
//
// Currently, the check for `seq_cst` works because `seq_cst` has the same type as `acq_rel`.
// Also, if the `seq_cst` type behaves differently from `acq_rel`, each macro will require the addition of a custom case for the `seq_cst` type, as well as the implementation of `seq_cst` operations, for example: `inlAtomic_fetch_add_uint8_seq_cst`.



#if __SIZEOF_POINTER__ == 4
#define LIBINLAPTRSZLSESELECT 2
#define LIBINLAPTRSZNOLSESELECT w
#else
#define LIBINLAPTRSZLSESELECT 3
#define LIBINLAPTRSZNOLSESELECT d
#endif




#define LIBINLASZBLSE 0
#define LIBINLASZBNOLSE b

#define LIBINLASZUCLSE 0
#define LIBINLASZUCNOLSE b

#define LIBINLASZSCLSE 0
#define LIBINLASZSCNOLSE b

#define LIBINLASZCLSE 0
#define LIBINLASZCNOLSE b

#define LIBINLASZUSLSE 1
#define LIBINLASZUSNOLSE h

#if __SIZEOF_INT__ == 4
#define LIBINLASZUILSE 2
#define LIBINLASZUINOLSE w

#elif __SIZEOF_INT__ == 8
#define LIBINLASZUILSE 3
#define LIBINLASZUINOLSE d

#else

#error "Unsupported architecture"

#endif


#if __SIZEOF_LONG__ == 4
#define LIBINLASZULLSE 2
#define LIBINLASZULNOLSE w

#elif __SIZEOF_LONG__ == 8
#define LIBINLASZULLSE 3
#define LIBINLASZULNOLSE d

#else

#error "Unsupported architecture"
#endif


#if __SIZEOF_LONG_LONG__ == 4
#define LIBINLASZULLLSE 2
#define LIBINLASZULLNOLSE w

#elif __SIZEOF_LONG_LONG__ == 8
#define LIBINLASZULLLSE 3
#define LIBINLASZULLNOLSE d

#else

#error "Unsupported architecture"
#endif



#define fetchOpFuncDefinerRelease(type, suffType, sizeLseAsm, sizeNoLseAsm, opName, opLseAsm, opNoLseAsm) \
    __attribute__((always_inline)) static inline type GLUE5(inlAtomic_, opName, _, suffType, _release)(volatile type* ptr, type instrOperand) { \
    type oldValue; \
    __atomic_signal_fence(__ATOMIC_RELEASE);\
        if (haveLseAtomics) { \
                opLseAsm(ptr, oldValue, instrOperand, sizeLseAsm, LIBINLARELEASE); \
	        } else { \
	            opNoLseAsm(ptr, oldValue, instrOperand, sizeNoLseAsm,l, ) \
            } \
        return oldValue; \
    }



#define fetchOpFuncDefinerAcquire(type, suffType, sizeLseAsm, sizeNoLseAsm, opName, opLseAsm, opNoLseAsm) \
    __attribute__((always_inline)) static inline type GLUE5(inlAtomic_, opName, _, suffType, _acquire)(volatile type* ptr, type instrOperand) { \
    type oldValue; \
    if (haveLseAtomics) { \
        opLseAsm(ptr, oldValue, instrOperand, sizeLseAsm, LIBINLAACQUIRE); \
    } else { \
        opNoLseAsm(ptr, oldValue, instrOperand, sizeNoLseAsm,,a) \
    } \
    __atomic_signal_fence(__ATOMIC_ACQUIRE);\
    return oldValue; \
}


#define fetchOpFuncDefinerRelaxed(type, suffType, sizeLseAsm, sizeNoLseAsm, opName, opLseAsm, opNoLseAsm) \
__attribute__((always_inline)) static inline type GLUE5(inlAtomic_, opName, _, suffType, _relaxed)(volatile type* ptr, type instrOperand) { \
    type oldValue; \
    if (haveLseAtomics) { \
        opLseAsm(ptr, oldValue, instrOperand, sizeLseAsm, LIBINLARELAXED); \
    } else { \
        opNoLseAsm(ptr, oldValue, instrOperand, sizeNoLseAsm,,) \
    } \
    return oldValue; \
}


#define fetchOpFuncDefinerAcq_Rel(type, suffType, sizeLseAsm, sizeNoLseAsm, opName, opLseAsm, opNoLseAsm) \
__attribute__((always_inline)) static inline type GLUE5(inlAtomic_, opName, _, suffType, _acq_rel)(volatile type* ptr, type instrOperand) { \
    __atomic_signal_fence(__ATOMIC_RELEASE); \
    type oldValue; \
    if (haveLseAtomics) { \
        opLseAsm(ptr, oldValue, instrOperand, sizeLseAsm, LIBINLAACQ_REL); \
    } else { \
        opNoLseAsm(ptr, oldValue, instrOperand, sizeNoLseAsm,l,a) \
    } \
    __atomic_signal_fence(__ATOMIC_ACQUIRE); \
    return oldValue; \
}



#define fetchOpSignedDefiner(type, name, signedTypePref, memOrder) \
__attribute__((always_inline)) static inline type GLUE6(inlAtomic_, name, _, signedTypePref, _, memOrder)(volatile type* ptr, type instrOperand) { \
	return ((type)GLUE6(inlAtomic_, name, _u, signedTypePref, _, memOrder)( (volatile unsigned type*)ptr, (unsigned type)instrOperand )); \
}


#define fetchOpSignedDefinerAllOrders(name, type, signedTypePref) \
	fetchOpSignedDefiner(type, name, signedTypePref, release) \
	fetchOpSignedDefiner(type, name, signedTypePref, acquire) \
	fetchOpSignedDefiner(type, name, signedTypePref, acq_rel) \
	fetchOpSignedDefiner(type, name, signedTypePref, relaxed)




#define fetchOpFuncDefinerAllOrders(type, suffType, sizeLseAsm, sizeNoLseAsm, opName, opLseAsm, opNoLseAsm) \
    fetchOpFuncDefinerRelease(type, suffType, sizeLseAsm, sizeNoLseAsm, opName, opLseAsm, opNoLseAsm) \
    fetchOpFuncDefinerAcquire(type, suffType, sizeLseAsm, sizeNoLseAsm, opName, opLseAsm, opNoLseAsm) \
    fetchOpFuncDefinerRelaxed(type, suffType, sizeLseAsm, sizeNoLseAsm, opName, opLseAsm, opNoLseAsm) \
    fetchOpFuncDefinerAcq_Rel(type, suffType, sizeLseAsm, sizeNoLseAsm, opName, opLseAsm, opNoLseAsm)


//Used for fetch op and exchange
#define XBasicIntegralTypes(opName, opLseAsm, opNoLseAsm) \
    fetchOpFuncDefinerAllOrders(unsigned char, uc, LIBINLASZUCLSE, LIBINLASZUCNOLSE, opName, opLseAsm, opNoLseAsm) \
    fetchOpFuncDefinerAllOrders(signed char, sc, LIBINLASZSCLSE, LIBINLASZSCNOLSE, opName, opLseAsm, opNoLseAsm) \
    fetchOpFuncDefinerAllOrders(char, c, LIBINLASZCLSE, LIBINLASZCNOLSE, opName, opLseAsm, opNoLseAsm) \
    fetchOpFuncDefinerAllOrders(unsigned short, us, LIBINLASZUSLSE, LIBINLASZUSNOLSE, opName, opLseAsm, opNoLseAsm) \
    fetchOpFuncDefinerAllOrders(unsigned int, ui, LIBINLASZUILSE, LIBINLASZUINOLSE, opName, opLseAsm, opNoLseAsm) \
    fetchOpFuncDefinerAllOrders(unsigned long, ul, LIBINLASZULLSE, LIBINLASZULNOLSE, opName, opLseAsm, opNoLseAsm) \
    fetchOpFuncDefinerAllOrders(unsigned long long, ull, LIBINLASZULLLSE, LIBINLASZULLNOLSE, opName, opLseAsm, opNoLseAsm) \
	fetchOpSignedDefinerAllOrders(opName, short, s) \
	fetchOpSignedDefinerAllOrders(opName, int, i) \
	fetchOpSignedDefinerAllOrders(opName, long, l) \
	fetchOpSignedDefinerAllOrders(opName, long long, ll)



XBasicIntegralTypes(fetch_add, ArmFetchAddLse, ArmFetchAdd)
XBasicIntegralTypes(fetch_or, ArmFetchOrLse, ArmFetchOr)
XBasicIntegralTypes(fetch_xor, ArmFetchXorLse, ArmFetchXor)
XBasicIntegralTypes(fetch_bic, ArmFetchBicLse, ArmFetchBic)

//Define bool* for exchange, and cas
XBasicIntegralTypes(exchange, ArmFetchExchangeLse, ArmFetchExchange)
fetchOpFuncDefinerAllOrders(_Bool, b, LIBINLASZBLSE, LIBINLASZBNOLSE, exchange, ArmFetchExchangeLse, ArmFetchExchange)



#define fetchAndDefinerOrder(type, suffType, order) \
	__attribute__((always_inline)) static inline type GLUE4(inlAtomic_fetch_and_,suffType,_,order) (volatile type* ptr, type val) { \
		return GLUE4(inlAtomic_fetch_bic_,suffType,_,order) (ptr, ~val); \
	}



#define fetchAndDefinerAllOrders(type, suffType) \
	fetchAndDefinerOrder(type, suffType, release) \
	fetchAndDefinerOrder(type, suffType, acquire) \
	fetchAndDefinerOrder(type, suffType, acq_rel) \
	fetchAndDefinerOrder(type, suffType, relaxed)



fetchAndDefinerAllOrders(unsigned char, uc)
fetchAndDefinerAllOrders(signed char, sc)
fetchAndDefinerAllOrders(char, c)
fetchAndDefinerAllOrders(unsigned short, us)
fetchAndDefinerAllOrders(unsigned int, ui)
fetchAndDefinerAllOrders(unsigned long, ul)
fetchAndDefinerAllOrders(unsigned long long, ull)

fetchOpSignedDefinerAllOrders(fetch_and, short, s)
fetchOpSignedDefinerAllOrders(fetch_and, int, i)
fetchOpSignedDefinerAllOrders(fetch_and, long, l)
fetchOpSignedDefinerAllOrders(fetch_and, long long, ll)


#define CASFuncDefinerRelease(type, suffType, sizeLseAsm, sizeNoLseAsm) \
    __attribute__((always_inline)) static inline _Bool GLUE3(inlAtomic_compare_exchange_, suffType, _release)(volatile type* const ptr, type* const expected, type desired) { \
    __atomic_signal_fence(__ATOMIC_RELEASE); \
	__typeof__(__builtin_choose_expr(sizeof(desired) <= 4, (uint32_t)0, (uint64_t)0)) oldValue; \
	__typeof__(oldValue) inExpect = (unsigned long long)(*expected) & (0xFFFFFFFFFFFFFFFFull >> (64 - sizeof(desired) * 8)); \
	\
	if (haveLseAtomics) { \
		oldValue = (__typeof__(oldValue))*expected; \
		ArmCasLse(ptr, oldValue, desired, sizeLseAsm, LIBINLARELEASE); \
	} else { \
		ArmCasNoLse(ptr, oldValue, inExpect, desired, sizeNoLseAsm,l,); \
	} \
	if (inExpect != oldValue) { \
		*expected = (type)oldValue; \
	} \
	return oldValue == inExpect; \
}


#define CASFuncDefinerAcquire(type, suffType, sizeLseAsm, sizeNoLseAsm) \
__attribute__((always_inline)) static inline _Bool GLUE3(inlAtomic_compare_exchange_, suffType, _acquire)(volatile type* const ptr, type* const expected, type desired) { \
	__typeof__(__builtin_choose_expr(sizeof(desired) <= 4, (uint32_t)0, (uint64_t)0)) oldValue; \
	__typeof__(oldValue) inExpect = (unsigned long long)(*expected) & (0xFFFFFFFFFFFFFFFFull >> (64 - sizeof(desired) * 8)); \
	\
	if (haveLseAtomics) { \
	oldValue = (__typeof__(oldValue))*expected; \
	ArmCasLse(ptr, oldValue, desired, sizeLseAsm, LIBINLAACQUIRE); \
	} else { \
	ArmCasNoLse(ptr, oldValue, inExpect, desired, sizeNoLseAsm,,a); \
	} \
	if (inExpect != oldValue) { \
	*expected = (type)oldValue; \
	} \
	__atomic_signal_fence(__ATOMIC_ACQUIRE); \
	return oldValue == inExpect; \
}


#define CASFuncDefinerAcq_rel(type, suffType, sizeLseAsm, sizeNoLseAsm) \
__attribute__((always_inline)) static inline _Bool GLUE3(inlAtomic_compare_exchange_, suffType, _acq_rel)(volatile type* const ptr, type* const expected, type desired) { \
	__atomic_signal_fence(__ATOMIC_RELEASE); \
	__typeof__(__builtin_choose_expr(sizeof(desired) <= 4, (uint32_t)0, (uint64_t)0)) oldValue; \
	__typeof__(oldValue) inExpect = (unsigned long long)(*expected) & (0xFFFFFFFFFFFFFFFFull >> (64 - sizeof(desired) * 8)); \
	\
	if (haveLseAtomics) { \
	oldValue = (__typeof__(oldValue))*expected; \
	ArmCasLse(ptr, oldValue, desired, sizeLseAsm, LIBINLAACQ_REL); \
	} else { \
	ArmCasNoLse(ptr, oldValue, inExpect, desired, sizeNoLseAsm,l,a); \
	} \
	if (inExpect != oldValue) { \
	*expected = (type)oldValue; \
	} \
	__atomic_signal_fence(__ATOMIC_ACQUIRE); \
	return oldValue == inExpect; \
}


#define CASFuncDefinerRelaxed(type, suffType, sizeLseAsm, sizeNoLseAsm) \
__attribute__((always_inline)) static inline _Bool GLUE3(inlAtomic_compare_exchange_, suffType, _relaxed)(volatile type* const ptr, type* const expected, type desired) { \
	__typeof__(__builtin_choose_expr(sizeof(desired) <= 4, (uint32_t)0, (uint64_t)0)) oldValue; \
	__typeof__(oldValue) inExpect = (unsigned long long)(*expected) & (0xFFFFFFFFFFFFFFFFull >> (64 - sizeof(desired) * 8)); \
	\
	if (haveLseAtomics) { \
	oldValue = (__typeof__(oldValue))*expected; \
	ArmCasLse(ptr, oldValue, desired, sizeLseAsm, LIBINLARELAXED); \
	} else { \
	ArmCasNoLse(ptr, oldValue, inExpect, desired, sizeNoLseAsm,,); \
	} \
	if (inExpect != oldValue) { \
	*expected = (type)oldValue; \
	} \
	return oldValue == inExpect; \
}


#define CASSignedDefiner(type, signedTypePref, memOrder) \
	__attribute__((always_inline)) static inline _Bool GLUE5(inlAtomic_compare_exchange, _, signedTypePref, _, memOrder)(volatile type* ptr, type* expected, type desired) { \
	return ((type)GLUE4(inlAtomic_compare_exchange_u, signedTypePref, _, memOrder)( (volatile unsigned type*)ptr, (unsigned type*)expected, (unsigned type)desired )); \
}

#define CASSignedDefinerAllOrders(type, signedTypePref) \
	CASSignedDefiner(type, signedTypePref, release) \
	CASSignedDefiner(type, signedTypePref, acquire) \
	CASSignedDefiner(type, signedTypePref, acq_rel) \
	CASSignedDefiner(type, signedTypePref, relaxed)


#define CASDefinerAllOrders(type, suffType, sizeLseAsm, sizeNoLseAsm) \
	CASFuncDefinerRelease(type, suffType, sizeLseAsm, sizeNoLseAsm) \
	CASFuncDefinerAcquire(type, suffType, sizeLseAsm, sizeNoLseAsm) \
	CASFuncDefinerAcq_rel(type, suffType, sizeLseAsm, sizeNoLseAsm) \
	CASFuncDefinerRelaxed(type, suffType, sizeLseAsm, sizeNoLseAsm)



CASDefinerAllOrders(unsigned char, uc, LIBINLASZUCLSE, LIBINLASZUCNOLSE)
CASDefinerAllOrders(signed char, sc, LIBINLASZSCLSE, LIBINLASZSCNOLSE)
CASDefinerAllOrders(char, c, LIBINLASZCLSE, LIBINLASZCNOLSE)
CASDefinerAllOrders(unsigned short, us, LIBINLASZUSLSE, LIBINLASZUSNOLSE)
CASDefinerAllOrders(unsigned int, ui, LIBINLASZUILSE, LIBINLASZUINOLSE)
CASDefinerAllOrders(unsigned long, ul, LIBINLASZULLSE, LIBINLASZULNOLSE)
CASDefinerAllOrders(unsigned long long, ull, LIBINLASZULLLSE, LIBINLASZULLNOLSE)
CASDefinerAllOrders(_Bool, b, LIBINLASZBLSE, LIBINLASZBNOLSE)

CASSignedDefinerAllOrders(short, s)
CASSignedDefinerAllOrders(int, i)
CASSignedDefinerAllOrders(long, l)
CASSignedDefinerAllOrders(long long, ll)



typedef uintptr_t __attribute__((__may_alias__)) uintptr_alias_t;

__attribute__((always_inline)) static inline uintptr_alias_t inlAtomic_fetch_add_uintptr_alias_t_release(volatile uintptr_alias_t* ptr, uintptr_alias_t val) {
	uintptr_alias_t oldValue;
	__atomic_signal_fence(__ATOMIC_RELEASE);
	if (haveLseAtomics) {
		ArmFetchAddLse(ptr, oldValue, val, LIBINLAPTRSZLSESELECT, LIBINLARELEASE);
	} else {
		ArmFetchAdd(ptr, oldValue, val, LIBINLAPTRSZNOLSESELECT,l, )
	}
	return oldValue;
}
__attribute__((always_inline)) static inline uintptr_alias_t inlAtomic_fetch_add_uintptr_alias_t_acquire(volatile uintptr_alias_t* ptr, uintptr_alias_t val) {
	uintptr_alias_t oldValue;
	if (haveLseAtomics) {
		ArmFetchAddLse(ptr, oldValue, val, LIBINLAPTRSZLSESELECT, LIBINLAACQUIRE);
	} else {
		ArmFetchAdd(ptr, oldValue, val, LIBINLAPTRSZNOLSESELECT, ,a)
	}
	__atomic_signal_fence(__ATOMIC_ACQUIRE);
	return oldValue;
}
__attribute__((always_inline)) static inline uintptr_alias_t inlAtomic_fetch_add_uintptr_alias_t_acq_rel(volatile uintptr_alias_t* ptr, uintptr_alias_t val) {
	uintptr_alias_t oldValue;
	__atomic_signal_fence(__ATOMIC_RELEASE);
	if (haveLseAtomics) {
		ArmFetchAddLse(ptr, oldValue, val, LIBINLAPTRSZLSESELECT, LIBINLAACQ_REL);
	} else {
		ArmFetchAdd(ptr, oldValue, val, LIBINLAPTRSZNOLSESELECT,l,a)
	}__atomic_signal_fence(__ATOMIC_ACQUIRE);
	return oldValue;
}
__attribute__((always_inline)) static inline uintptr_alias_t inlAtomic_fetch_add_uintptr_alias_t_relaxed(volatile uintptr_alias_t* ptr, uintptr_alias_t val) {
	uintptr_alias_t oldValue;
	if (haveLseAtomics) {
		ArmFetchAddLse(ptr, oldValue, val, LIBINLAPTRSZLSESELECT, LIBINLARELAXED);
	} else {
		ArmFetchAdd(ptr, oldValue, val, LIBINLAPTRSZNOLSESELECT,,)
	}
	return oldValue;
}

__attribute__((always_inline)) static inline void* inlAtomic_fetch_add_voidp_relaxed(volatile void* ptr, uintptr_t val) {
	return (void*)inlAtomic_fetch_add_uintptr_alias_t_relaxed(ptr, val);
}

__attribute__((always_inline)) static inline void* inlAtomic_fetch_add_voidp_release(volatile void* ptr, uintptr_t val) {
	return (void*)inlAtomic_fetch_add_uintptr_alias_t_release(ptr, val);
}

__attribute__((always_inline)) static inline void* inlAtomic_fetch_add_voidp_acquire(volatile void* ptr, uintptr_t val) {
	return (void*)inlAtomic_fetch_add_uintptr_alias_t_acquire(ptr, val);
}

__attribute__((always_inline)) static inline void* inlAtomic_fetch_add_voidp_acq_rel(volatile void* ptr, uintptr_t val) {
	return (void*)inlAtomic_fetch_add_uintptr_alias_t_acq_rel(ptr, val);
}



__attribute__((always_inline)) static inline uintptr_alias_t inlAtomic_exchange_uintptr_alias_t_release(volatile uintptr_alias_t* ptr, uintptr_alias_t val) {
	uintptr_alias_t oldValue;
	__atomic_signal_fence(__ATOMIC_RELEASE);
	if (haveLseAtomics) {
		ArmFetchExchangeLse(ptr, oldValue, val, LIBINLAPTRSZLSESELECT, LIBINLARELEASE);
	} else {
		ArmFetchExchange(ptr, oldValue, val, LIBINLAPTRSZNOLSESELECT,l, )
	}
	return oldValue;
}
__attribute__((always_inline)) static inline uintptr_alias_t inlAtomic_exchange_uintptr_alias_t_acquire(volatile uintptr_alias_t* ptr, uintptr_alias_t val) {
	uintptr_alias_t oldValue;
	if (haveLseAtomics) {
		ArmFetchExchangeLse(ptr, oldValue, val, LIBINLAPTRSZLSESELECT, LIBINLAACQUIRE);
	} else {
		ArmFetchExchange(ptr, oldValue, val, LIBINLAPTRSZNOLSESELECT, ,a)
	}
	__atomic_signal_fence(__ATOMIC_ACQUIRE);
	return oldValue;
}
__attribute__((always_inline)) static inline uintptr_alias_t inlAtomic_exchange_uintptr_alias_t_acq_rel(volatile uintptr_alias_t* ptr, uintptr_alias_t val) {
	uintptr_alias_t oldValue;
	__atomic_signal_fence(__ATOMIC_RELEASE);
	if (haveLseAtomics) {
		ArmFetchExchangeLse(ptr, oldValue, val, LIBINLAPTRSZLSESELECT, LIBINLAACQ_REL);
	} else {
		ArmFetchExchange(ptr, oldValue, val, LIBINLAPTRSZNOLSESELECT,l,a)
	}__atomic_signal_fence(__ATOMIC_ACQUIRE);
	return oldValue;
}
__attribute__((always_inline)) static inline uintptr_alias_t inlAtomic_exchange_uintptr_alias_t_relaxed(volatile uintptr_alias_t* ptr, uintptr_alias_t val) {
	uintptr_alias_t oldValue;
	if (haveLseAtomics) {
		ArmFetchExchangeLse(ptr, oldValue, val, LIBINLAPTRSZLSESELECT, LIBINLARELAXED);
	} else {
		ArmFetchExchange(ptr, oldValue, val, LIBINLAPTRSZNOLSESELECT,,)
	}
	return oldValue;
}

__attribute__((always_inline)) static inline void* inlAtomic_exchange_voidp_relaxed(volatile void* ptr, const volatile void* val) {
	return (void*)inlAtomic_exchange_uintptr_alias_t_relaxed(ptr, (uintptr_alias_t)(val));
}

__attribute__((always_inline)) static inline void* inlAtomic_exchange_voidp_release(volatile void* ptr, const volatile void* val) {
	return (void*)inlAtomic_exchange_uintptr_alias_t_release(ptr, (uintptr_alias_t)(val));
}

__attribute__((always_inline)) static inline void* inlAtomic_exchange_voidp_acquire(volatile void* ptr, const volatile void* val) {
	return (void*)inlAtomic_exchange_uintptr_alias_t_acquire(ptr, (uintptr_alias_t)(val));
}

__attribute__((always_inline)) static inline void* inlAtomic_exchange_voidp_acq_rel(volatile void* ptr, const volatile void* val) {
	return (void*)inlAtomic_exchange_uintptr_alias_t_acq_rel(ptr, (uintptr_alias_t)(val));
}



__attribute__((always_inline)) static inline _Bool inlAtomic_compare_exchange_uintptr_alias_t_release(volatile uintptr_alias_t* const ptr, uintptr_alias_t* const expected, uintptr_alias_t desired) {
	__atomic_signal_fence(__ATOMIC_RELEASE);
	uintptr_alias_t oldValue;
	uintptr_alias_t inExpect = *expected;
	if (haveLseAtomics) {
		oldValue = *expected;
		ArmCasLse(ptr, oldValue, desired, LIBINLAPTRSZLSESELECT, LIBINLARELEASE);
	} else {
		ArmCasNoLse(ptr, oldValue, inExpect, desired,LIBINLAPTRSZNOLSESELECT,l, );
	}
	if (inExpect != oldValue) {
		*expected = oldValue;
	}
	return oldValue == inExpect;
}
__attribute__((always_inline)) static inline _Bool inlAtomic_compare_exchange_uintptr_alias_t_acquire(volatile uintptr_alias_t* const ptr, uintptr_alias_t* const expected, uintptr_alias_t desired) {
	uintptr_alias_t oldValue;
	uintptr_alias_t inExpect = *expected;
	if (haveLseAtomics) {
		oldValue = *expected;
		ArmCasLse(ptr, oldValue, desired, LIBINLAPTRSZLSESELECT, LIBINLAACQUIRE);
	} else {
		ArmCasNoLse(ptr, oldValue, inExpect, desired,LIBINLAPTRSZNOLSESELECT,,a);
	}
	if (inExpect != oldValue) {
		*expected = oldValue;
	}
	__atomic_signal_fence(__ATOMIC_ACQUIRE);
	return oldValue == inExpect;
}
__attribute__((always_inline)) static inline _Bool inlAtomic_compare_exchange_uintptr_alias_t_acq_rel(volatile uintptr_alias_t* const ptr, uintptr_alias_t* const expected, uintptr_alias_t desired) {
	__atomic_signal_fence(__ATOMIC_RELEASE);
	uintptr_alias_t oldValue;
	uintptr_alias_t inExpect = *expected;
	if (haveLseAtomics) {
		oldValue = *expected;
		ArmCasLse(ptr, oldValue, desired, LIBINLAPTRSZLSESELECT, LIBINLAACQ_REL);
	} else {
		ArmCasNoLse(ptr, oldValue, inExpect, desired,LIBINLAPTRSZNOLSESELECT,l,a);
	}
	if (inExpect != oldValue) {
		*expected = oldValue;
	}
	__atomic_signal_fence(__ATOMIC_ACQUIRE);
	return oldValue == inExpect;
}
__attribute__((always_inline)) static inline _Bool inlAtomic_compare_exchange_uintptr_alias_t_relaxed(volatile uintptr_alias_t* const ptr, uintptr_alias_t* const expected, uintptr_alias_t desired) {
	uintptr_alias_t oldValue;
	uintptr_alias_t inExpect = *expected;
	if (haveLseAtomics) {
		oldValue = *expected;
		ArmCasLse(ptr, oldValue, desired, LIBINLAPTRSZLSESELECT, LIBINLARELAXED);
	} else {
		ArmCasNoLse(ptr, oldValue, inExpect, desired,LIBINLAPTRSZNOLSESELECT,,);
	}
	if (inExpect != oldValue) {
		*expected = oldValue;
	}
	return oldValue == inExpect;
}

__attribute__((always_inline)) static inline _Bool inlAtomic_compare_exchange_voidp_release(volatile void* const ptr, void* const expected, volatile const void* const desired) {
	return inlAtomic_compare_exchange_uintptr_alias_t_release(ptr, expected, (uintptr_alias_t)desired);
}

__attribute__((always_inline)) static inline _Bool inlAtomic_compare_exchange_voidp_acquire(volatile void* const ptr, void* const expected, volatile const void* const desired) {
	return inlAtomic_compare_exchange_uintptr_alias_t_acquire(ptr, expected, (uintptr_alias_t)desired);
}

__attribute__((always_inline)) static inline _Bool inlAtomic_compare_exchange_voidp_acq_rel(volatile void* const ptr, void* const expected, volatile const void* const desired) {
	return inlAtomic_compare_exchange_uintptr_alias_t_acq_rel(ptr, expected, (uintptr_alias_t)desired);
}

__attribute__((always_inline)) static inline _Bool inlAtomic_compare_exchange_voidp_relaxed(volatile void* const ptr, void* const expected, volatile const void* const desired) {
	return inlAtomic_compare_exchange_uintptr_alias_t_relaxed(ptr, expected, (uintptr_alias_t)desired);
}

struct LIBINLA_ERROR {
	unsigned char a;
};


static inline void LIBINLA_INVALIDMEMORDER(struct LIBINLA_ERROR a) {(void)a;}
static inline void LIBINLA_INVALIDTYPE(struct LIBINLA_ERROR a) {(void)a;}


#define isPtr(a) \
	(__builtin_classify_type(a) == 5)

#define fetchOpDefiner(ptrObj, memOrder, name) \
	_Generic((*(ptrObj)), \
	unsigned char: _Generic((GLUE2(LIBINLACONVDEFMEM_, memOrder)), \
	INLA_RELEASE_T: GLUE3(inlAtomic_, name, _uc_release), \
	INLA_ACQUIRE_T: GLUE3(inlAtomic_, name, _uc_acquire), \
	INLA_ACQ_REL_T: GLUE3(inlAtomic_, name, _uc_acq_rel), \
	INLA_RELAXED_T: GLUE3(inlAtomic_, name, _uc_relaxed), \
	default: (LIBINLA_INVALIDMEMORDER)), \
	char: _Generic((GLUE2(LIBINLACONVDEFMEM_, memOrder)), \
	INLA_RELEASE_T: GLUE3(inlAtomic_, name, _c_release), \
	INLA_ACQUIRE_T: GLUE3(inlAtomic_, name, _c_acquire), \
	INLA_ACQ_REL_T: GLUE3(inlAtomic_, name, _c_acq_rel), \
	INLA_RELAXED_T: GLUE3(inlAtomic_, name, _c_relaxed), \
	default: (LIBINLA_INVALIDMEMORDER)), \
	signed char: _Generic((GLUE2(LIBINLACONVDEFMEM_, memOrder)), \
	INLA_RELEASE_T: GLUE3(inlAtomic_, name, _sc_release), \
	INLA_ACQUIRE_T: GLUE3(inlAtomic_, name, _sc_acquire), \
	INLA_ACQ_REL_T: GLUE3(inlAtomic_, name, _sc_acq_rel), \
	INLA_RELAXED_T: GLUE3(inlAtomic_, name, _sc_relaxed), \
	default: (LIBINLA_INVALIDMEMORDER)), \
	short: _Generic((GLUE2(LIBINLACONVDEFMEM_, memOrder)), \
	INLA_RELEASE_T: GLUE3(inlAtomic_, name, _s_release), \
	INLA_ACQUIRE_T: GLUE3(inlAtomic_, name, _s_acquire), \
	INLA_ACQ_REL_T: GLUE3(inlAtomic_, name, _s_acq_rel), \
	INLA_RELAXED_T: GLUE3(inlAtomic_, name, _s_relaxed), \
	default: (LIBINLA_INVALIDMEMORDER)), \
	unsigned short: _Generic((GLUE2(LIBINLACONVDEFMEM_, memOrder)), \
	INLA_RELEASE_T: GLUE3(inlAtomic_, name, _us_release), \
	INLA_ACQUIRE_T: GLUE3(inlAtomic_, name, _us_acquire), \
	INLA_ACQ_REL_T: GLUE3(inlAtomic_, name, _us_acq_rel), \
	INLA_RELAXED_T: GLUE3(inlAtomic_, name, _us_relaxed), \
	default: (LIBINLA_INVALIDMEMORDER)), \
	int: _Generic((GLUE2(LIBINLACONVDEFMEM_, memOrder)), \
	INLA_RELEASE_T: GLUE3(inlAtomic_, name, _i_release), \
	INLA_ACQUIRE_T: GLUE3(inlAtomic_, name, _i_acquire), \
	INLA_ACQ_REL_T: GLUE3(inlAtomic_, name, _i_acq_rel), \
	INLA_RELAXED_T: GLUE3(inlAtomic_, name, _i_relaxed), \
	default: (LIBINLA_INVALIDMEMORDER)), \
	unsigned int: _Generic((GLUE2(LIBINLACONVDEFMEM_, memOrder)), \
	INLA_RELEASE_T: GLUE3(inlAtomic_, name, _ui_release), \
	INLA_ACQUIRE_T: GLUE3(inlAtomic_, name, _ui_acquire), \
	INLA_ACQ_REL_T: GLUE3(inlAtomic_, name, _ui_acq_rel), \
	INLA_RELAXED_T: GLUE3(inlAtomic_, name, _ui_relaxed), \
	default: (LIBINLA_INVALIDMEMORDER)), \
	long: _Generic((GLUE2(LIBINLACONVDEFMEM_, memOrder)), \
	INLA_RELEASE_T: GLUE3(inlAtomic_, name, _l_release), \
	INLA_ACQUIRE_T: GLUE3(inlAtomic_, name, _l_acquire), \
	INLA_ACQ_REL_T: GLUE3(inlAtomic_, name, _l_acq_rel), \
	INLA_RELAXED_T: GLUE3(inlAtomic_, name, _l_relaxed), \
	default: (LIBINLA_INVALIDMEMORDER)), \
	unsigned long: _Generic((GLUE2(LIBINLACONVDEFMEM_, memOrder)), \
	INLA_RELEASE_T: GLUE3(inlAtomic_, name, _ul_release), \
	INLA_ACQUIRE_T: GLUE3(inlAtomic_, name, _ul_acquire), \
	INLA_ACQ_REL_T: GLUE3(inlAtomic_, name, _ul_acq_rel), \
	INLA_RELAXED_T: GLUE3(inlAtomic_, name, _ul_relaxed), \
	default: (LIBINLA_INVALIDMEMORDER)), \
	long long: _Generic((GLUE2(LIBINLACONVDEFMEM_, memOrder)), \
	INLA_RELEASE_T: GLUE3(inlAtomic_, name, _ll_release), \
	INLA_ACQUIRE_T: GLUE3(inlAtomic_, name, _ll_acquire), \
	INLA_ACQ_REL_T: GLUE3(inlAtomic_, name, _ll_acq_rel), \
	INLA_RELAXED_T: GLUE3(inlAtomic_, name, _ll_relaxed), \
	default: (LIBINLA_INVALIDMEMORDER)), \
	unsigned long long: _Generic((GLUE2(LIBINLACONVDEFMEM_, memOrder)), \
	INLA_RELEASE_T: GLUE3(inlAtomic_, name, _ull_release), \
	INLA_ACQUIRE_T: GLUE3(inlAtomic_, name, _ull_acquire), \
	INLA_ACQ_REL_T: GLUE3(inlAtomic_, name, _ull_acq_rel), \
	INLA_RELAXED_T: GLUE3(inlAtomic_, name, _ull_relaxed), \
	default: (LIBINLA_INVALIDMEMORDER)),\
	default: (LIBINLA_INVALIDTYPE))


#define inlAtomic_fetchOpPtr(ptrObj, memOrder, name) \
	__builtin_choose_expr(isPtr(*(ptrObj)),  \
	_Generic((GLUE2(LIBINLACONVDEFMEM_, memOrder)), \
	INLA_RELEASE_T: GLUE3(inlAtomic_, name, _voidp_release), \
	INLA_ACQUIRE_T: GLUE3(inlAtomic_, name, _voidp_acquire), \
	INLA_ACQ_REL_T: GLUE3(inlAtomic_, name, _voidp_acq_rel), \
	INLA_RELAXED_T: GLUE3(inlAtomic_, name, _voidp_relaxed), \
	default: (LIBINLA_INVALIDMEMORDER)), \
	fetchOpDefiner(ptrObj, memOrder, name) \
	)




#define inlAtomic_fetch_xor(ptrObj, instrOperand, memOrder) \
	fetchOpDefiner(ptrObj, memOrder, fetch_xor) (ptrObj, instrOperand)

#define inlAtomicEXTENSION_fetch_bic(ptrObj, instrOperand, memOrder) \
	fetchOpDefiner(ptrObj, memOrder, fetch_bic) (ptrObj, instrOperand)

#define inlAtomic_fetch_and(ptrObj, instrOperand, memOrder) \
	fetchOpDefiner(ptrObj, memOrder, fetch_and) (ptrObj, instrOperand)

#define inlAtomic_fetch_or(ptrObj, instrOperand, memOrder) \
	fetchOpDefiner(ptrObj, memOrder, fetch_or) (ptrObj, instrOperand)

#define inlAtomic_fetch_add(ptrObj, instrOperand, memOrder) \
	inlAtomic_fetchOpPtr(ptrObj, memOrder, fetch_add) (ptrObj, instrOperand)

#define inlAtomic_exchange(ptrObj, instrOperand, memOrder) \
	__builtin_choose_expr(isPtr(*(ptrObj)),  \
	_Generic((GLUE2(LIBINLACONVDEFMEM_, memOrder)), \
	INLA_RELEASE_T: GLUE3(inlAtomic_, exchange, _voidp_release), \
	INLA_ACQUIRE_T: GLUE3(inlAtomic_, exchange, _voidp_acquire), \
	INLA_ACQ_REL_T: GLUE3(inlAtomic_, exchange, _voidp_acq_rel), \
	INLA_RELAXED_T: GLUE3(inlAtomic_, exchange, _voidp_relaxed), \
	default: (LIBINLA_INVALIDMEMORDER)), \
	_Generic((*(ptrObj)), \
	unsigned char: _Generic((GLUE2(LIBINLACONVDEFMEM_, memOrder)), \
	INLA_RELEASE_T: GLUE3(inlAtomic_, exchange, _uc_release), \
	INLA_ACQUIRE_T: GLUE3(inlAtomic_, exchange, _uc_acquire), \
	INLA_ACQ_REL_T: GLUE3(inlAtomic_, exchange, _uc_acq_rel), \
	INLA_RELAXED_T: GLUE3(inlAtomic_, exchange, _uc_relaxed), \
	default: (LIBINLA_INVALIDMEMORDER)), \
	char: _Generic((GLUE2(LIBINLACONVDEFMEM_, memOrder)), \
	INLA_RELEASE_T: GLUE3(inlAtomic_, exchange, _c_release), \
	INLA_ACQUIRE_T: GLUE3(inlAtomic_, exchange, _c_acquire), \
	INLA_ACQ_REL_T: GLUE3(inlAtomic_, exchange, _c_acq_rel), \
	INLA_RELAXED_T: GLUE3(inlAtomic_, exchange, _c_relaxed), \
	default: (LIBINLA_INVALIDMEMORDER)), \
	signed char: _Generic((GLUE2(LIBINLACONVDEFMEM_, memOrder)), \
	INLA_RELEASE_T: GLUE3(inlAtomic_, exchange, _sc_release), \
	INLA_ACQUIRE_T: GLUE3(inlAtomic_, exchange, _sc_acquire), \
	INLA_ACQ_REL_T: GLUE3(inlAtomic_, exchange, _sc_acq_rel), \
	INLA_RELAXED_T: GLUE3(inlAtomic_, exchange, _sc_relaxed), \
	default: (LIBINLA_INVALIDMEMORDER)), \
	short: _Generic((GLUE2(LIBINLACONVDEFMEM_, memOrder)), \
	INLA_RELEASE_T: GLUE3(inlAtomic_, exchange, _s_release), \
	INLA_ACQUIRE_T: GLUE3(inlAtomic_, exchange, _s_acquire), \
	INLA_ACQ_REL_T: GLUE3(inlAtomic_, exchange, _s_acq_rel), \
	INLA_RELAXED_T: GLUE3(inlAtomic_, exchange, _s_relaxed), \
	default: (LIBINLA_INVALIDMEMORDER)), \
	unsigned short: _Generic((GLUE2(LIBINLACONVDEFMEM_, memOrder)), \
	INLA_RELEASE_T: GLUE3(inlAtomic_, exchange, _us_release), \
	INLA_ACQUIRE_T: GLUE3(inlAtomic_, exchange, _us_acquire), \
	INLA_ACQ_REL_T: GLUE3(inlAtomic_, exchange, _us_acq_rel), \
	INLA_RELAXED_T: GLUE3(inlAtomic_, exchange, _us_relaxed), \
	default: (LIBINLA_INVALIDMEMORDER)), \
	int: _Generic((GLUE2(LIBINLACONVDEFMEM_, memOrder)), \
	INLA_RELEASE_T: GLUE3(inlAtomic_, exchange, _i_release), \
	INLA_ACQUIRE_T: GLUE3(inlAtomic_, exchange, _i_acquire), \
	INLA_ACQ_REL_T: GLUE3(inlAtomic_, exchange, _i_acq_rel), \
	INLA_RELAXED_T: GLUE3(inlAtomic_, exchange, _i_relaxed), \
	default: (LIBINLA_INVALIDMEMORDER)), \
	unsigned int: _Generic((GLUE2(LIBINLACONVDEFMEM_, memOrder)), \
	INLA_RELEASE_T: GLUE3(inlAtomic_, exchange, _ui_release), \
	INLA_ACQUIRE_T: GLUE3(inlAtomic_, exchange, _ui_acquire), \
	INLA_ACQ_REL_T: GLUE3(inlAtomic_, exchange, _ui_acq_rel), \
	INLA_RELAXED_T: GLUE3(inlAtomic_, exchange, _ui_relaxed), \
	default: (LIBINLA_INVALIDMEMORDER)), \
	long: _Generic((GLUE2(LIBINLACONVDEFMEM_, memOrder)), \
	INLA_RELEASE_T: GLUE3(inlAtomic_, exchange, _l_release), \
	INLA_ACQUIRE_T: GLUE3(inlAtomic_, exchange, _l_acquire), \
	INLA_ACQ_REL_T: GLUE3(inlAtomic_, exchange, _l_acq_rel), \
	INLA_RELAXED_T: GLUE3(inlAtomic_, exchange, _l_relaxed), \
	default: (LIBINLA_INVALIDMEMORDER)), \
	unsigned long: _Generic((GLUE2(LIBINLACONVDEFMEM_, memOrder)), \
	INLA_RELEASE_T: GLUE3(inlAtomic_, exchange, _ul_release), \
	INLA_ACQUIRE_T: GLUE3(inlAtomic_, exchange, _ul_acquire), \
	INLA_ACQ_REL_T: GLUE3(inlAtomic_, exchange, _ul_acq_rel), \
	INLA_RELAXED_T: GLUE3(inlAtomic_, exchange, _ul_relaxed), \
	default: (LIBINLA_INVALIDMEMORDER)), \
	long long: _Generic((GLUE2(LIBINLACONVDEFMEM_, memOrder)), \
	INLA_RELEASE_T: GLUE3(inlAtomic_, exchange, _ll_release), \
	INLA_ACQUIRE_T: GLUE3(inlAtomic_, exchange, _ll_acquire), \
	INLA_ACQ_REL_T: GLUE3(inlAtomic_, exchange, _ll_acq_rel), \
	INLA_RELAXED_T: GLUE3(inlAtomic_, exchange, _ll_relaxed), \
	default: (LIBINLA_INVALIDMEMORDER)), \
	unsigned long long: _Generic((GLUE2(LIBINLACONVDEFMEM_, memOrder)), \
	INLA_RELEASE_T: GLUE3(inlAtomic_, exchange, _ull_release), \
	INLA_ACQUIRE_T: GLUE3(inlAtomic_, exchange, _ull_acquire), \
	INLA_ACQ_REL_T: GLUE3(inlAtomic_, exchange, _ull_acq_rel), \
	INLA_RELAXED_T: GLUE3(inlAtomic_, exchange, _ull_relaxed), \
	default: (LIBINLA_INVALIDMEMORDER)), \
	_Bool: _Generic((GLUE2(LIBINLACONVDEFMEM_, memOrder)), \
	INLA_RELEASE_T: GLUE3(inlAtomic_, exchange, _b_release), \
	INLA_ACQUIRE_T: GLUE3(inlAtomic_, exchange, _b_acquire), \
	INLA_ACQ_REL_T: GLUE3(inlAtomic_, exchange, _b_acq_rel), \
	INLA_RELAXED_T: GLUE3(inlAtomic_, exchange, _b_relaxed), \
	default: (LIBINLA_INVALIDMEMORDER)), \
	default: (LIBINLA_INVALIDTYPE))) (ptrObj, instrOperand)


#define inlAtomic_compare_exchange(ptrObj, expected, desired, memOrderSuccess, memOrderFailure) \
	__builtin_choose_expr(isPtr(*(ptrObj)),  \
	_Generic((GLUE3(LIBINLACONVCASMEM_, memOrderSuccess, memOrderFailure)), \
	INLA_RELEASE_T: inlAtomic_compare_exchange_voidp_release, \
	INLA_ACQUIRE_T: inlAtomic_compare_exchange_voidp_acquire, \
	INLA_ACQ_REL_T: inlAtomic_compare_exchange_voidp_acq_rel, \
	INLA_RELAXED_T: inlAtomic_compare_exchange_voidp_relaxed, \
	default: (LIBINLA_INVALIDMEMORDER)), \
	_Generic((*(ptrObj)), \
	unsigned char: _Generic((GLUE3(LIBINLACONVCASMEM_, memOrderSuccess, memOrderFailure)), \
	INLA_RELEASE_T: inlAtomic_compare_exchange_uc_release, \
	INLA_ACQUIRE_T: inlAtomic_compare_exchange_uc_acquire, \
	INLA_ACQ_REL_T: inlAtomic_compare_exchange_uc_acq_rel, \
	INLA_RELAXED_T: inlAtomic_compare_exchange_uc_relaxed, \
	default: (LIBINLA_INVALIDMEMORDER)), \
	char: _Generic((GLUE3(LIBINLACONVCASMEM_, memOrderSuccess, memOrderFailure)), \
	INLA_RELEASE_T: inlAtomic_compare_exchange_c_release, \
	INLA_ACQUIRE_T: inlAtomic_compare_exchange_c_acquire, \
	INLA_ACQ_REL_T: inlAtomic_compare_exchange_c_acq_rel, \
	INLA_RELAXED_T: inlAtomic_compare_exchange_c_relaxed, \
	default: (LIBINLA_INVALIDMEMORDER)), \
	signed char: _Generic((GLUE3(LIBINLACONVCASMEM_, memOrderSuccess, memOrderFailure)), \
	INLA_RELEASE_T: inlAtomic_compare_exchange_sc_release, \
	INLA_ACQUIRE_T: inlAtomic_compare_exchange_sc_acquire, \
	INLA_ACQ_REL_T: inlAtomic_compare_exchange_sc_acq_rel, \
	INLA_RELAXED_T: inlAtomic_compare_exchange_sc_relaxed, \
	default: (LIBINLA_INVALIDMEMORDER)), \
	short: _Generic((GLUE3(LIBINLACONVCASMEM_, memOrderSuccess, memOrderFailure)), \
	INLA_RELEASE_T: inlAtomic_compare_exchange_s_release, \
	INLA_ACQUIRE_T: inlAtomic_compare_exchange_s_acquire, \
	INLA_ACQ_REL_T: inlAtomic_compare_exchange_s_acq_rel, \
	INLA_RELAXED_T: inlAtomic_compare_exchange_s_relaxed, \
	default: (LIBINLA_INVALIDMEMORDER)), \
	unsigned short: _Generic((GLUE3(LIBINLACONVCASMEM_, memOrderSuccess, memOrderFailure)), \
	INLA_RELEASE_T: inlAtomic_compare_exchange_us_release, \
	INLA_ACQUIRE_T: inlAtomic_compare_exchange_us_acquire, \
	INLA_ACQ_REL_T: inlAtomic_compare_exchange_us_acq_rel, \
	INLA_RELAXED_T: inlAtomic_compare_exchange_us_relaxed, \
	default: (LIBINLA_INVALIDMEMORDER)), \
	int: _Generic((GLUE3(LIBINLACONVCASMEM_, memOrderSuccess, memOrderFailure)), \
	INLA_RELEASE_T: inlAtomic_compare_exchange_i_release, \
	INLA_ACQUIRE_T: inlAtomic_compare_exchange_i_acquire, \
	INLA_ACQ_REL_T: inlAtomic_compare_exchange_i_acq_rel, \
	INLA_RELAXED_T: inlAtomic_compare_exchange_i_relaxed, \
	default: (LIBINLA_INVALIDMEMORDER)), \
	unsigned int: _Generic((GLUE3(LIBINLACONVCASMEM_, memOrderSuccess, memOrderFailure)), \
	INLA_RELEASE_T: inlAtomic_compare_exchange_ui_release, \
	INLA_ACQUIRE_T: inlAtomic_compare_exchange_ui_acquire, \
	INLA_ACQ_REL_T: inlAtomic_compare_exchange_ui_acq_rel, \
	INLA_RELAXED_T: inlAtomic_compare_exchange_ui_relaxed, \
	default: (LIBINLA_INVALIDMEMORDER)), \
	long: _Generic((GLUE3(LIBINLACONVCASMEM_, memOrderSuccess, memOrderFailure)), \
	INLA_RELEASE_T: inlAtomic_compare_exchange_l_release, \
	INLA_ACQUIRE_T: inlAtomic_compare_exchange_l_acquire, \
	INLA_ACQ_REL_T: inlAtomic_compare_exchange_l_acq_rel, \
	INLA_RELAXED_T: inlAtomic_compare_exchange_l_relaxed, \
	default: (LIBINLA_INVALIDMEMORDER)), \
	unsigned long: _Generic((GLUE3(LIBINLACONVCASMEM_, memOrderSuccess, memOrderFailure)), \
	INLA_RELEASE_T: inlAtomic_compare_exchange_ul_release, \
	INLA_ACQUIRE_T: inlAtomic_compare_exchange_ul_acquire, \
	INLA_ACQ_REL_T: inlAtomic_compare_exchange_ul_acq_rel, \
	INLA_RELAXED_T: inlAtomic_compare_exchange_ul_relaxed, \
	default: (LIBINLA_INVALIDMEMORDER)), \
	long long: _Generic((GLUE3(LIBINLACONVCASMEM_, memOrderSuccess, memOrderFailure)), \
	INLA_RELEASE_T: inlAtomic_compare_exchange_ll_release, \
	INLA_ACQUIRE_T: inlAtomic_compare_exchange_ll_acquire, \
	INLA_ACQ_REL_T: inlAtomic_compare_exchange_ll_acq_rel, \
	INLA_RELAXED_T: inlAtomic_compare_exchange_ll_relaxed, \
	default: (LIBINLA_INVALIDMEMORDER)), \
	unsigned long long: _Generic((GLUE3(LIBINLACONVCASMEM_, memOrderSuccess, memOrderFailure)), \
	INLA_RELEASE_T: inlAtomic_compare_exchange_ull_release, \
	INLA_ACQUIRE_T: inlAtomic_compare_exchange_ull_acquire, \
	INLA_ACQ_REL_T: inlAtomic_compare_exchange_ull_acq_rel, \
	INLA_RELAXED_T: inlAtomic_compare_exchange_ull_relaxed, \
	default: (LIBINLA_INVALIDMEMORDER)), \
	_Bool: _Generic((GLUE3(LIBINLACONVCASMEM_, memOrderSuccess, memOrderFailure)), \
	INLA_RELEASE_T: inlAtomic_compare_exchange_b_release, \
	INLA_ACQUIRE_T: inlAtomic_compare_exchange_b_acquire, \
	INLA_ACQ_REL_T: inlAtomic_compare_exchange_b_acq_rel, \
	INLA_RELAXED_T: inlAtomic_compare_exchange_b_relaxed, \
	default: (LIBINLA_INVALIDMEMORDER)),\
	default: (LIBINLA_INVALIDTYPE))) (ptrObj, expected, desired) \
	GLUE2(INLAWARNCAS, memOrderFailure)

#else

#if __cplusplus >= 201703L
#define LIBINLAIFCONSTEXPR if constexpr
#else
#define LIBINLAIFCONSTEXPR if
#endif

#include <cstdint>
#include <type_traits>
#include <iostream>

#define INLA_RELAXED 0
#define INLA_RELEASE 1
#define INLA_ACQUIRE 2
#define INLA_ACQ_REL 3
#define INLA_SEQ_CST 4


//LSB bit is release
//second bit is acquire

#define LIBINLACONVMEMTOBITS0 0
#define LIBINLACONVMEMTOBITS1 1
#define LIBINLACONVMEMTOBITS2 2
#define LIBINLACONVMEMTOBITS3 3
#define LIBINLACONVMEMTOBITS4 3

#define CPPLIBINLARELAXED 0
#define CPPLIBINLARELEASE 1
#define CPPLIBINLAACQUIRE 2
#define CPPLIBINLAACQ_REL (CPPLIBINLAACQUIRE | CPPLIBINLARELEASE)
#define CPPLIBINLASEQ_CST CPPLIBINLAACQ_REL

namespace inlALIB {
	template <unsigned char memOrder>
	__attribute__((always_inline))
	inline void SigFenceMemorderPre() {
		if (memOrder & CPPLIBINLARELEASE) {
			__atomic_signal_fence(__ATOMIC_RELEASE);
		}
	}


	template <unsigned char memOrder>
	__attribute__((always_inline))
	inline void SigFenceMemorderPost() {
		if (memOrder & CPPLIBINLAACQUIRE) {
			__atomic_signal_fence(__ATOMIC_ACQUIRE);
		}
	}

	#define CreatorOpBasic(nameOp, nameOpLse, sizeLse, sizeNoLse, memOrderLse, releaseLiNoLse, acquireLiNoLse, ...) \
	if (haveLseAtomics) {\
		nameOpLse(__VA_ARGS__, sizeLse, memOrderLse); \
	} else {\
		nameOp(__VA_ARGS__, sizeNoLse, releaseLiNoLse, acquireLiNoLse); \
	}

#define CreatorMemOrdersOps(nameOp, nameOpLse, memOrder, sizeNoLse, sizeLse, ...) \
	LIBINLAIFCONSTEXPR (memOrder == CPPLIBINLARELEASE) { \
		CreatorOpBasic(nameOp, nameOpLse, sizeLse, sizeNoLse, LIBINLARELEASE, l,, __VA_ARGS__) \
	} else LIBINLAIFCONSTEXPR (memOrder == CPPLIBINLAACQUIRE) { \
		CreatorOpBasic(nameOp, nameOpLse, sizeLse, sizeNoLse, LIBINLAACQUIRE, ,a, __VA_ARGS__) \
	} else LIBINLAIFCONSTEXPR (memOrder == CPPLIBINLARELAXED) {\
		CreatorOpBasic(nameOp, nameOpLse, sizeLse, sizeNoLse, LIBINLARELAXED, ,, __VA_ARGS__) \
	} else LIBINLAIFCONSTEXPR (memOrder == CPPLIBINLAACQ_REL) {\
		CreatorOpBasic(nameOp, nameOpLse, sizeLse, sizeNoLse, LIBINLAACQ_REL, l,a, __VA_ARGS__) \
	}

#define CreatorOps(nameOp,nameOpLse,T,memOrder, ...) \
	LIBINLAIFCONSTEXPR (sizeof(T) == 1) { \
		CreatorMemOrdersOps(nameOp, nameOpLse, memOrder, b, 0, __VA_ARGS__) \
	} else LIBINLAIFCONSTEXPR (sizeof(T) == 2) { \
		CreatorMemOrdersOps(nameOp, nameOpLse, memOrder, h, 1, __VA_ARGS__) \
	} else LIBINLAIFCONSTEXPR (sizeof(T) == 4) { \
		CreatorMemOrdersOps(nameOp, nameOpLse, memOrder, w, 2, __VA_ARGS__) \
	} else LIBINLAIFCONSTEXPR (sizeof(T) == 8) { \
		CreatorMemOrdersOps(nameOp, nameOpLse, memOrder, d, 3, __VA_ARGS__) \
	}



	template <typename T>
	struct is_integral_and_not_bool : std::conditional< std::is_same<typename std::remove_cv<T>::type, bool>::value, std::false_type, std::is_integral<T> >::type {};







	template <unsigned char memOrder, typename T, typename U>
	__attribute__((always_inline))
	inline T inlAtomic_fetch_add(U instrOperand, volatile T* ptrObj) {
		static_assert(memOrder <= CPPLIBINLASEQ_CST, "Incompatible memory order");

		//U type is can be bool in builtins.
		static_assert(std::is_integral<U>::value, "Incompatible type; only an integral type is allowed in `instrOperand`.");
		static_assert(is_integral_and_not_bool<T>::value | std::is_pointer<T>::value, "Incompatible *ptrObj type");
		static_assert(!std::is_const<T>::value, "*ptrObj cannot be a const");
		static_assert(sizeof(T) < 16, "*ptrObj is too large.");

		SigFenceMemorderPre<memOrder>();
		T oldValue;


		using instrType = typename std::conditional<std::is_pointer<T>::value, uintptr_t, T>::type;

		CreatorOps(ArmFetchAdd, ArmFetchAddLse, T, memOrder, ptrObj, oldValue, static_cast<instrType>(instrOperand));

		SigFenceMemorderPost<memOrder>();
		return oldValue;
	}


	template <unsigned char memOrder, typename T>
	__attribute__((always_inline))
	inline T inlAtomic_fetch_xor(typename std::remove_cv<T>::type instrOperand, T* ptrObj) {
		static_assert(memOrder <= CPPLIBINLASEQ_CST, "Incompatible memory order");
		static_assert(is_integral_and_not_bool<T>::value, "Incompatible type, required only integral and not bool types.");
		static_assert(!std::is_const<T>::value, "*ptrObj cannot be a const");
		static_assert(sizeof(T) < 16, "*ptrObj is too large.");

		SigFenceMemorderPre<memOrder>();
		T oldValue;

		CreatorOps(ArmFetchXor, ArmFetchXorLse, T, memOrder, ptrObj, oldValue, instrOperand);

		SigFenceMemorderPost<memOrder>();
		return oldValue;
	}

	template <unsigned char memOrder, typename T>
	__attribute__((always_inline))
	inline T inlAtomic_fetch_bic(typename std::remove_cv<T>::type instrOperand, T* ptrObj) {
		static_assert(memOrder <= CPPLIBINLASEQ_CST, "Incompatible memory order");
		static_assert(is_integral_and_not_bool<T>::value, "Incompatible type, required only integral and not bool types.");
		static_assert(!std::is_const<T>::value, "*ptrObj cannot be a const");
		static_assert(sizeof(T) < 16, "*ptrObj is too large.");

		SigFenceMemorderPre<memOrder>();
		T oldValue;

		CreatorOps(ArmFetchBic, ArmFetchBicLse, T, memOrder, ptrObj, oldValue, instrOperand);

		SigFenceMemorderPost<memOrder>();
		return oldValue;
	}

	template <unsigned char memOrder, typename T>
	__attribute__((always_inline))
	inline T inlAtomic_fetch_or(typename std::remove_cv<T>::type instrOperand, T* ptrObj) {
		static_assert(memOrder <= CPPLIBINLASEQ_CST, "Incompatible memory order");
		static_assert(is_integral_and_not_bool<T>::value, "Incompatible type, required only integral and not bool types.");
		static_assert(!std::is_const<T>::value, "*ptrObj cannot be a const");
		static_assert(sizeof(T) < 16, "*ptrObj is too large.");

		SigFenceMemorderPre<memOrder>();
		T oldValue;

		CreatorOps(ArmFetchOr, ArmFetchOrLse, T, memOrder, ptrObj, oldValue, instrOperand);

		SigFenceMemorderPost<memOrder>();
		return oldValue;
	}




	template <unsigned char memOrder, typename T>
	__attribute__((always_inline))
	inline T inlAtomic_fetch_and(typename std::remove_cv<T>::type instrOperand, T* ptrObj) {
		static_assert(memOrder <= CPPLIBINLASEQ_CST, "Incompatible memory order");
		static_assert(is_integral_and_not_bool<T>::value, "Incompatible type, required only integral and not bool types.");
		static_assert(!std::is_const<T>::value, "*ptrObj cannot be a const");
		static_assert(sizeof(T) < 16, "*ptrObj is too large.");

		return inlAtomic_fetch_bic<memOrder>(~instrOperand, ptrObj);
	}


	template <unsigned char memOrder, typename T>
	__attribute__((always_inline))
	inline T inlAtomic_exchange(typename std::remove_cv<T>::type instrOperand, T* ptrObj) {
		static_assert(memOrder <= CPPLIBINLASEQ_CST, "Incompatible memory order");
		static_assert(std::is_integral<T>::value | std::is_pointer<T>::value, "Incompatible type, required integral types or pointer types in *ptrObj");
		static_assert(!std::is_const<T>::value, "*ptrObj cannot be a const");
		static_assert(sizeof(T) < 16, "*ptrObj is too large.");

		SigFenceMemorderPre<memOrder>();
		T oldValue;

		CreatorOps(ArmFetchExchange, ArmFetchExchangeLse, T, memOrder, ptrObj, oldValue, instrOperand);

		SigFenceMemorderPost<memOrder>();
		return oldValue;
	}



	template <unsigned char memOrderSuccess, unsigned char memOrderFailure, typename T>
	__attribute__((always_inline))
	inline bool inlAtomic_compare_exchange(volatile T* ptr, T* expected, typename std::remove_cv<T>::type desired) {

		static_assert(memOrderSuccess <= CPPLIBINLASEQ_CST, "Incompatible memory order success");
		static_assert(memOrderFailure <= CPPLIBINLASEQ_CST, "Incompatible memory order failure");

		static_assert(std::is_integral<T>::value | std::is_pointer<T>::value, "Incompatible type, required integral types or pointer types in *ptrObj");
		static_assert(sizeof(T) < 16, "*ptr is too large.");
		static_assert(!std::is_const<T>::value, "*ptr cannot be a const");

		SigFenceMemorderPre<(memOrderSuccess | memOrderFailure)>();


		using inExpType = typename std::conditional<sizeof(T) <= 4, uint32_t, uint64_t>::type;

		inExpType inExpect = (unsigned long long)(*expected) & (0xFFFFFFFFFFFFFFFFull >> (64 - sizeof(T) * 8));
		inExpType oldValue;

		LIBINLAIFCONSTEXPR (sizeof(T) == 1) {
			LIBINLAIFCONSTEXPR ((memOrderSuccess | memOrderFailure) == CPPLIBINLARELEASE) {
				if (haveLseAtomics) {
					oldValue = (inExpType)*expected;
					ArmCasLse(ptr, oldValue, static_cast<T>(desired), 0,LIBINLARELEASE);
				} else {
					ArmCasNoLse(ptr, oldValue, inExpect, static_cast<T>(desired), b,l, )
				}
			} else 		LIBINLAIFCONSTEXPR ((memOrderSuccess | memOrderFailure) == CPPLIBINLAACQUIRE) {
				if (haveLseAtomics) {
					oldValue = (inExpType)*expected;
					ArmCasLse(ptr, oldValue, static_cast<T>(desired), 0,LIBINLAACQUIRE);
				} else {
					ArmCasNoLse(ptr, oldValue, inExpect, static_cast<T>(desired), b, ,a)
				}
			} else 		LIBINLAIFCONSTEXPR ((memOrderSuccess | memOrderFailure) == CPPLIBINLARELAXED) {
				if (haveLseAtomics) {
					oldValue = (inExpType)*expected;
					ArmCasLse(ptr, oldValue, static_cast<T>(desired), 0,LIBINLARELAXED);
				} else {
					ArmCasNoLse(ptr, oldValue, inExpect, static_cast<T>(desired), b, , )
				}
			} else 		LIBINLAIFCONSTEXPR ((memOrderSuccess | memOrderFailure) == CPPLIBINLAACQ_REL) {
				if (haveLseAtomics) {
					oldValue = (inExpType)*expected;
					ArmCasLse(ptr, oldValue, static_cast<T>(desired), 0,LIBINLAACQ_REL);
				} else {
					ArmCasNoLse(ptr, oldValue, inExpect, static_cast<T>(desired), b,l,a)
				}
			}
		} else 	LIBINLAIFCONSTEXPR (sizeof(T) == 2) {
			LIBINLAIFCONSTEXPR ((memOrderSuccess | memOrderFailure) == CPPLIBINLARELEASE) {
				if (haveLseAtomics) {
					oldValue = (inExpType)*expected;
					ArmCasLse(ptr, oldValue, static_cast<T>(desired), 1,LIBINLARELEASE);
				} else {
					ArmCasNoLse(ptr, oldValue, inExpect, static_cast<T>(desired), h,l, )
				}
			} else 		LIBINLAIFCONSTEXPR ((memOrderSuccess | memOrderFailure) == CPPLIBINLAACQUIRE) {
				if (haveLseAtomics) {
					oldValue = (inExpType)*expected;
					ArmCasLse(ptr, oldValue, static_cast<T>(desired), 1,LIBINLAACQUIRE);
				} else {
					ArmCasNoLse(ptr, oldValue, inExpect, static_cast<T>(desired), h, ,a)
				}
			} else 		LIBINLAIFCONSTEXPR ((memOrderSuccess | memOrderFailure) == CPPLIBINLARELAXED) {
				if (haveLseAtomics) {
					oldValue = (inExpType)*expected;
					ArmCasLse(ptr, oldValue, static_cast<T>(desired), 1,LIBINLARELAXED);
				} else {
					ArmCasNoLse(ptr, oldValue, inExpect, static_cast<T>(desired), h, , )
				}
			} else 		LIBINLAIFCONSTEXPR ((memOrderSuccess | memOrderFailure) == CPPLIBINLAACQ_REL) {
				if (haveLseAtomics) {
					oldValue = (inExpType)*expected;
					ArmCasLse(ptr, oldValue, static_cast<T>(desired), 1,LIBINLAACQ_REL);
				} else {
					ArmCasNoLse(ptr, oldValue, inExpect, static_cast<T>(desired), h,l,a)
				}
			}
		} else 	LIBINLAIFCONSTEXPR (sizeof(T) == 4) {
			LIBINLAIFCONSTEXPR ((memOrderSuccess | memOrderFailure) == CPPLIBINLARELEASE) {
				if (haveLseAtomics) {
					oldValue = (inExpType)*expected;
					ArmCasLse(ptr, oldValue, static_cast<T>(desired), 2,LIBINLARELEASE);
				} else {
					ArmCasNoLse(ptr, oldValue, inExpect, static_cast<T>(desired), w,l, )
				}
			} else 		LIBINLAIFCONSTEXPR ((memOrderSuccess | memOrderFailure) == CPPLIBINLAACQUIRE) {
				if (haveLseAtomics) {
					oldValue = (inExpType)*expected;
					ArmCasLse(ptr, oldValue, static_cast<T>(desired), 2,LIBINLAACQUIRE);
				} else {
					ArmCasNoLse(ptr, oldValue, inExpect, static_cast<T>(desired), w, ,a)
				}
			} else 		LIBINLAIFCONSTEXPR ((memOrderSuccess | memOrderFailure) == CPPLIBINLARELAXED) {
				if (haveLseAtomics) {
					oldValue = (inExpType)*expected;
					ArmCasLse(ptr, oldValue, static_cast<T>(desired), 2,LIBINLARELAXED);
				} else {
					ArmCasNoLse(ptr, oldValue, inExpect, static_cast<T>(desired), w, , )
				}
			} else 		LIBINLAIFCONSTEXPR ((memOrderSuccess | memOrderFailure) == CPPLIBINLAACQ_REL) {
				if (haveLseAtomics) {
					oldValue = (inExpType)*expected;
					ArmCasLse(ptr, oldValue, static_cast<T>(desired), 2,LIBINLAACQ_REL);
				} else {
					ArmCasNoLse(ptr, oldValue, inExpect, static_cast<T>(desired), w,l,a)
				}
			}
		} else 	LIBINLAIFCONSTEXPR (sizeof(T) == 8) {
			LIBINLAIFCONSTEXPR ((memOrderSuccess | memOrderFailure) == CPPLIBINLARELEASE) {
				if (haveLseAtomics) {
					oldValue = (inExpType)*expected;
					ArmCasLse(ptr, oldValue, static_cast<T>(desired), 3,LIBINLARELEASE);
				} else {
					ArmCasNoLse(ptr, oldValue, inExpect, static_cast<T>(desired), d,l, )
				}
			} else 		LIBINLAIFCONSTEXPR ((memOrderSuccess | memOrderFailure) == CPPLIBINLAACQUIRE) {
				if (haveLseAtomics) {
					oldValue = (inExpType)*expected;
					ArmCasLse(ptr, oldValue, static_cast<T>(desired), 3,LIBINLAACQUIRE);
				} else {
					ArmCasNoLse(ptr, oldValue, inExpect, static_cast<T>(desired), d, ,a)
				}
			} else 		LIBINLAIFCONSTEXPR ((memOrderSuccess | memOrderFailure) == CPPLIBINLARELAXED) {
				if (haveLseAtomics) {
					oldValue = (inExpType)*expected;
					ArmCasLse(ptr, oldValue, static_cast<T>(desired), 3,LIBINLARELAXED);
				} else {
					ArmCasNoLse(ptr, oldValue, inExpect, static_cast<T>(desired), d, , )
				}
			} else 		LIBINLAIFCONSTEXPR ((memOrderSuccess | memOrderFailure) == CPPLIBINLAACQ_REL) {
				if (haveLseAtomics) {
					oldValue = (inExpType)*expected;
					ArmCasLse(ptr, oldValue, static_cast<T>(desired), 3,LIBINLAACQ_REL);
				} else {
					ArmCasNoLse(ptr, oldValue, inExpect, static_cast<T>(desired), d,l,a)
				}
			}
		}

		SigFenceMemorderPost<(memOrderSuccess | memOrderFailure)>();

		if (oldValue != inExpect) {
			*expected = (T)oldValue;
			return false;
		}

		return true;
	}


}


#undef CreatorOpBasic
#undef CreatorMemOrdersOps
#undef CreatorOps
#undef LIBINLAIFCONSTEXPR

#define inlAtomic_fetch_add(ptrObj, instrOperand, memOrder) \
inlALIB::inlAtomic_fetch_add<GLUE2(LIBINLACONVMEMTOBITS, memOrder)>(instrOperand, ptrObj)

#define inlAtomic_fetch_xor(ptrObj, instrOperand, memOrder) \
inlALIB::inlAtomic_fetch_xor<GLUE2(LIBINLACONVMEMTOBITS, memOrder)>(instrOperand, ptrObj)

#define inlAtomicEXTENSION_fetch_bic(ptrObj, instrOperand, memOrder) \
inlALIB::inlAtomic_fetch_bic<GLUE2(LIBINLACONVMEMTOBITS, memOrder)>(instrOperand, ptrObj)

#define inlAtomic_fetch_or(ptrObj, instrOperand, memOrder) \
inlALIB::inlAtomic_fetch_or<GLUE2(LIBINLACONVMEMTOBITS, memOrder)>(instrOperand, ptrObj)

#define inlAtomic_exchange(ptrObj, instrOperand, memOrder) \
inlALIB::inlAtomic_exchange<GLUE2(LIBINLACONVMEMTOBITS, memOrder)>(instrOperand, ptrObj)

#define inlAtomic_fetch_and(ptrObj, instrOperand, memOrder) \
inlALIB::inlAtomic_fetch_and<GLUE2(LIBINLACONVMEMTOBITS, memOrder)>(instrOperand, ptrObj)


#define LIBINLACONVFAILCASMEMTOBITS0 0
#define LIBINLACONVFAILCASMEMTOBITS1 3
#define LIBINLACONVFAILCASMEMTOBITS2 2
#define LIBINLACONVFAILCASMEMTOBITS3 3
#define LIBINLACONVFAILCASMEMTOBITS4 3


#define inlAtomic_compare_exchange(ptrObj, expected, desired, memOrderSuccess, memOrderFailure) \
	inlALIB::inlAtomic_compare_exchange<GLUE2(LIBINLACONVMEMTOBITS, memOrderSuccess), GLUE2(LIBINLACONVFAILCASMEMTOBITS, memOrderFailure)>(ptrObj, expected, desired) \
	GLUE2(INLAWARNCAS, memOrderFailure)

#endif

#undef bszQualToRegSz
#undef hszQualToRegSz
#undef wszQualToRegSz
#undef dszQualToRegSz

#undef bszQualToLDSTR
#undef hszQualToLDSTR
#undef wszQualToLDSTR
#undef dszQualToLDSTR

#undef getRegSZWithSZQ
#undef getLDSTSSzWithSZQ

#undef ArmCasNoLse_RAW
#undef ArmCasNoLse

#undef ArmCasLse_RAW
#undef RMWAsm_RAW
#undef RMWAsm

#undef RMWLSEAsm_RAW

#undef CONVRMWLIBINLARELEASE
#undef CONVRMWLIBINLAACQUIRE
#undef CONVRMWLIBINLAACQ_REL
#undef CONVRMWLIBINLASEQ_CST
#undef CONVRMWLIBINLARELAXED


#undef CONVCASLIBINLARELEASE
#undef CONVCASLIBINLAACQUIRE
#undef CONVCASLIBINLAACQ_REL
#undef CONVCASLIBINLASEQ_CST
#undef CONVCASLIBINLARELAXED


#undef ArmCasLse
#undef RMWLseAsm
#undef ArmFetchAddLse
#undef ArmFetchXorLse
#undef ArmFetchBicLse
#undef ArmFetchOrLse
#undef ArmFetchExchangeLse
#undef ArmFetchAdd
#undef ArmFetchXor
#undef ArmFetchBic
#undef ArmFetchOr
#undef ArmFetchExchange


#else


#define INLA_RELEASE __ATOMIC_RELEASE
#define INLA_ACQUIRE __ATOMIC_ACQUIRE
#define INLA_ACQ_REL __ATOMIC_ACQ_REL
#define INLA_RELAXED __ATOMIC_RELAXED
#define INLA_SEQ_CST __ATOMIC_SEQ_CST

#define inlAtomic_fetch_add(ptrObj, instrOperand, memOrder) \
__atomic_fetch_add(ptrObj, instrOperand, memOrder)

#define inlAtomic_fetch_xor(ptrObj, instrOperand, memOrder) \
__atomic_fetch_xor(ptrObj, instrOperand, memOrder)


//This does not working on compilers with no support typeof, fetch_bic is a extension.
#ifdef __cplusplus
#include <type_traits>


#define inlAtomicEXTENSION_fetch_bic(ptrObj, instrOperand, memOrder) \
__atomic_fetch_and(ptrObj, ~static_cast<typename std::decay<decltype(*(ptrObj))>::type>(instrOperand), memOrder)
#else


#define inlAtomicEXTENSION_fetch_bic(ptrObj, instrOperand, memOrder) \
__atomic_fetch_and(ptrObj, ~(__typeof__((void)0, *(ptrObj)))(instrOperand), memOrder)
#endif

#define inlAtomic_fetch_or(ptrObj, instrOperand, memOrder) \
__atomic_fetch_or(ptrObj, instrOperand, memOrder)

#define inlAtomic_exchange(ptrObj, instrOperand, memOrder) \
__atomic_exchange_n(ptrObj, instrOperand, memOrder)

#define inlAtomic_fetch_and(ptrObj, instrOperand, memOrder) \
__atomic_fetch_and(ptrObj, instrOperand, memOrder)


#define inlAtomic_compare_exchange(ptrObj, expected, desired, memOrderSuccess, memOrderFailure) \
__atomic_compare_exchange_n(ptrObj, expected, desired, 0, memOrderSuccess, memOrderFailure)


#endif

#endif //TMPPR_LIBINLATOMICS_H
