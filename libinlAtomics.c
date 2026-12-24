//
// Created by WhoIM on 10/11/26.
//
#include "libinlAtomics.h"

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

#ifdef __has_include
    #if __has_include(<sys/auxv.h>)
        #define hasauxhHeader 1
    #else
        #define hasauxhHeader 0
    #endif

#else
    #define hasauxhHeader 0
#endif

//getauxval is a gnu extension
// HASSYSAUXVHEADER was created so that, if the presence of sys/auxv.h could not be determined, a macro indicating its presence could be set.
// It is also possible to check for the presence of sys/auxv.h in the build system by performing a test build and setting the macro if it exists.
#if !defined(__gnu_linux__ ) && !(defined(__linux__) && defined(_GNU_SOURCE)) && !hasauxhHeader && !defined(HASSYSAUXVHEADER)
#error "We were unable to verify whether the sys/auxv.h support required for the library is available."
#endif

#ifndef _GNU_SOURCE
#define _GNU_SOURCE 1
#endif


#include <sys/auxv.h>
# define HWCAP_ATOMICS  (1 << 8)

#ifndef __cplusplus
_Bool haveLseAtomics
#else
bool haveLseAtomics
#endif
 __attribute__((visibility("default"), nocommon));


static
#ifndef _cplusplus
__attribute__((constructor)) void initHaveLseAtomics(void) {
#else
__attribute__((constructor)) void initHaveLseAtomics() {
#endif

    haveLseAtomics = getauxval(AT_HWCAP) & HWCAP_ATOMICS;
}


#ifdef __cplusplus

extern "C" {
    bool LIBINLAUSED() {
        return true;
    }
}

#else

_Bool LIBINLAUSED(void) {
    return 1;
}

#endif

#else


#ifdef __cplusplus

extern "C" {
    bool LIBINLAUSED() {
        return false;
    }
}

#else

_Bool LIBINLAUSED(void) {
    return 0;
}

#endif

#endif