/*
 * Copyright (C) 2024 The Android Open Source Project
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *  * Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *  * Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in
 *    the documentation and/or other materials provided with the
 *    distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS
 * FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE
 * COPYRIGHT OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING,
 * BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS
 * OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED
 * AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
 * OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT
 * OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 */

#include <fenv.h>
#include <stdint.h>

// LoongArch FCSR0: Enables[4:0], RM[9:8], Cause[20:16], Flags[28:24].
// Cause/Flags fields share the same bit ordering as the FE_* exception
// macros defined in bits/fenv_loongarch64.h.
#define FCSR_FLAGS_SHIFT 24
#define FCSR_CAUSE_SHIFT 16

const fenv_t __fe_dfl_env = 0;

static inline uint32_t __fcsr_read(void) {
  uint32_t fcsr;
  __asm__ __volatile__("movfcsr2gr %0, $fcsr0" : "=r"(fcsr));
  return fcsr;
}

static inline void __fcsr_write(uint32_t fcsr) {
  __asm__ __volatile__("movgr2fcsr $fcsr0, %0" : : "r"(fcsr));
}

int fegetenv(fenv_t* envp) {
  *envp = __fcsr_read();
  return 0;
}

int fesetenv(const fenv_t* envp) {
  __fcsr_write(*envp);
  return 0;
}

int feclearexcept(int excepts) {
  uint32_t fcsr = __fcsr_read();
  fcsr &= ~((excepts & FE_ALL_EXCEPT) << FCSR_FLAGS_SHIFT);
  fcsr &= ~((excepts & FE_ALL_EXCEPT) << FCSR_CAUSE_SHIFT);
  __fcsr_write(fcsr);
  return 0;
}

int fegetexceptflag(fexcept_t* flagp, int excepts) {
  *flagp = fetestexcept(excepts & FE_ALL_EXCEPT);
  return 0;
}

int fesetexceptflag(const fexcept_t* flagp, int excepts) {
  feclearexcept((~*flagp) & excepts);
  feraiseexcept(*flagp & excepts);
  return 0;
}

int feraiseexcept(int excepts) {
  uint32_t fcsr = __fcsr_read();
  fcsr |= (excepts & FE_ALL_EXCEPT) << FCSR_FLAGS_SHIFT;
  fcsr |= (excepts & FE_ALL_EXCEPT) << FCSR_CAUSE_SHIFT;
  __fcsr_write(fcsr);
  return 0;
}

int fetestexcept(int excepts) {
  uint32_t fcsr = __fcsr_read();
  return (fcsr >> FCSR_FLAGS_SHIFT) & excepts & FE_ALL_EXCEPT;
}

int fegetround(void) {
  return (__fcsr_read() >> 8) & 0x3;
}

int fesetround(int round) {
  if (round < FE_TONEAREST || round > FE_DOWNWARD) return -1;
  uint32_t fcsr = __fcsr_read();
  fcsr = (fcsr & ~(0x3 << 8)) | ((round & 0x3) << 8);
  __fcsr_write(fcsr);
  return 0;
}

int feholdexcept(fenv_t* envp) {
  fegetenv(envp);
  feclearexcept(FE_ALL_EXCEPT);
  return 0;
}

int feupdateenv(const fenv_t* envp) {
  int excepts = fetestexcept(FE_ALL_EXCEPT);
  fesetenv(envp);
  feraiseexcept(excepts);
  return 0;
}

int feenableexcept(int mask __attribute__((unused))) {
  return -1;
}

int fedisableexcept(int mask __attribute__((unused))) {
  return 0;
}

int fegetexcept(void) {
  return 0;
}
