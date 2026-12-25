/*
 *    Stack-less Just-In-Time compiler
 *
 *    Copyright Zoltan Herczeg (hzmester@freemail.hu). All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without modification, are
 * permitted provided that the following conditions are met:
 *
 *   1. Redistributions of source code must retain the above copyright notice, this list of
 *      conditions and the following disclaimer.
 *
 *   2. Redistributions in binary form must reproduce the above copyright notice, this list
 *      of conditions and the following disclaimer in the documentation and/or other materials
 *      provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDER(S) AND CONTRIBUTORS ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES
 * OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT
 * SHALL THE COPYRIGHT HOLDER(S) OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED
 * TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR
 * BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN
 * ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#if (defined SLJIT_DETECT_NEON && SLJIT_DETECT_NEON) && !defined SLJIT_IS_FPU_AVAILABLE

#if !(defined __ARM_NEON && __ARM_NEON)

/* Same bit on Linux and FreeBSD. */
#define ARM_HWCAP_NEON	0x1000

#if defined(__ANDROID__)
#if __ANDROID_API__ >= 18
#define ARM_USE_GETAUXVAL 1
#endif
#elif defined(__linux__) && !defined(__UCLIBC__)
#if !defined(__GLIBC__) || __GLIBC__ > 2 || (__GLIBC__ == 2 && __GLIBC_MINOR__ >= 16)
#define ARM_USE_GETAUXVAL 1
#endif
#elif defined(__FreeBSD__)
#if __FreeBSD__ >= 12
#define ARM_USE_ELF_AUX_INFO 1
#endif
#elif defined(__NetBSD__)
#include <sys/param.h>
#include <sys/sysctl.h>
#define ARM_USE_SYSCTL 1
#endif

#if (defined ARM_USE_GETAUXVAL && ARM_USE_GETAUXVAL) \
	|| (defined ARM_USE_ELF_AUX_INFO && ARM_USE_ELF_AUX_INFO)
#include <sys/auxv.h>
#endif

#if (defined _WIN32 && !defined PF_ARM_NEON_INSTRUCTIONS_AVAILABLE)
#define PF_ARM_NEON_INSTRUCTIONS_AVAILABLE 19
#endif

#endif /* !__ARM_NEON */

#define CPU_FEATURE_DETECTED	(1 << 0)
#define CPU_FEATURE_NEON	(1 << 1)

static sljit_u32 cpu_feature_list = 0;

static void get_cpu_features(void)
{
	sljit_u32 feature_list = CPU_FEATURE_DETECTED;
#if (defined __ARM_NEON && __ARM_NEON)
	feature_list |= CPU_FEATURE_NEON;
#elif (defined ARM_USE_GETAUXVAL && ARM_USE_GETAUXVAL)
	if (getauxval(AT_HWCAP) & ARM_HWCAP_NEON)
		feature_list |= CPU_FEATURE_NEON;
#elif (defined ARM_USE_ELF_AUX_INFO && ARM_USE_ELF_AUX_INFO)
	unsigned long hwcap = 0;

	/* Failure (nonzero) leaves hwcap zero. */
	(void)elf_aux_info(AT_HWCAP, &hwcap, (int)sizeof(hwcap));
	if (hwcap & ARM_HWCAP_NEON)
		feature_list |= CPU_FEATURE_NEON;
#elif (defined ARM_USE_SYSCTL && ARM_USE_SYSCTL)
	int neon = 0;
	size_t len = sizeof(neon);
	int flag = sysctlbyname("machdep.neon_present", &neon, &len, NULL, 0);

	/* -1: the sysctl failed, e.g. the name is unknown. */
	if (flag != 0 || neon)
		feature_list |= CPU_FEATURE_NEON;
#elif defined(_WIN32)
	if (IsProcessorFeaturePresent(PF_ARM_NEON_INSTRUCTIONS_AVAILABLE))
		feature_list |= CPU_FEATURE_NEON;
#else
	feature_list |= CPU_FEATURE_NEON;
#endif

	cpu_feature_list = feature_list;
}

#endif /* SLJIT_DETECT_NEON && !SLJIT_IS_FPU_AVAILABLE */

#if (defined SLJIT_CONFIG_ARM_THUMB2 && SLJIT_CONFIG_ARM_THUMB2)
#include "sljitNativeARM_T2_32.c"
#else
#include "sljitNativeARM_32.c"
#endif /* SLJIT_CONFIG_ARM_THUMB2 */
