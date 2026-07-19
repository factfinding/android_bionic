#include <private/bionic_asm.h>

// The internal structure of a jmp_buf is totally private.
//
// word   name            description
// 0      sigflag/cookie  setjmp cookie in top 31 bits, signal mask flag in low bit
// 1      sigmask         64-bit signal mask
// 2      ra
// 3      sp
// 4      fp (s9)
// 5      s0
// ...
// 13     s8
// 14     fs0
// ...
// 21     fs7
// 22     checksum
// _JBLEN: defined in bionic/libc/include/setjmp.h

#define _JB_SIGFLAG   0
#define _JB_SIGMASK   1 * 8
#define _JB_RA        2 * 8
#define _JB_SP        3 * 8
#define _JB_FP        4 * 8
#define _JB_S0        5 * 8
#define _JB_S1        6 * 8
#define _JB_S2        7 * 8
#define _JB_S3        8 * 8
#define _JB_S4        9 * 8
#define _JB_S5       10 * 8
#define _JB_S6       11 * 8
#define _JB_S7       12 * 8
#define _JB_S8       13 * 8
#define _JB_FS0      14 * 8
#define _JB_FS1      15 * 8
#define _JB_FS2      16 * 8
#define _JB_FS3      17 * 8
#define _JB_FS4      18 * 8
#define _JB_FS5      19 * 8
#define _JB_FS6      20 * 8
#define _JB_FS7      21 * 8
#define _JB_CHECKSUM 22 * 8

.macro m_mangle_registers reg, sp_reg
  xor $s0, $s0, \reg
  xor $s1, $s1, \reg
  xor $s2, $s2, \reg
  xor $s3, $s3, \reg
  xor $s4, $s4, \reg
  xor $s5, $s5, \reg
  xor $s6, $s6, \reg
  xor $s7, $s7, \reg
  xor $s8, $s8, \reg
  xor $fp, $fp, \reg
  xor \sp_reg, \sp_reg, \reg
.endm

.macro m_calculate_checksum dst, src, scratch
  li.d \dst, 0
  .irp i,0,1,2,3,4,5,6,7,8,9
    ld.d \scratch, \src, (\i * 8)
    xor \dst, \dst, \scratch
  .endr
.endm

.macro m_unmangle_registers reg, sp_reg
  m_mangle_registers \reg, sp_reg=\sp_reg
.endm

ENTRY_WEAK_FOR_NATIVE_BRIDGE(setjmp)
  li.d $a1, 1
  b sigsetjmp
END(setjmp)

ENTRY_WEAK_FOR_NATIVE_BRIDGE(_setjmp)
  li.d $a1, 0
  b sigsetjmp
END(_setjmp)

// int sigsetjmp(sigjmp_buf env, int save_signal_mask);
ENTRY_WEAK_FOR_NATIVE_BRIDGE(sigsetjmp)
  addi.d $sp, $sp, -24
  st.d $a0, $sp, 0
  st.d $a1, $sp, 8
  st.d $ra, $sp, 16

  // Get the cookie and store it along with the signal flag.
  move $a0, $a1
  bl __bionic_setjmp_cookie_get
  move $a1, $a0
  ld.d $a0, $sp, 0
  st.d $a1, $a0, _JB_SIGFLAG

  // Do we need to save the signal mask?
  andi $a1, $a1, 1
  beqz $a1, 1f

  // Save current signal mask.
  // The 'how'/a0 argument is ignored if set is NULL.
  li.d $a1, 0 // NULL
  addi.d $a2, $a0, _JB_SIGMASK // old_mask.
  bl sigprocmask

1:
  // Restore original a0/ra.
  ld.d $a0, $sp, 0
  ld.d $ra, $sp, 16
  addi.d $sp, $sp, 24

  // Get the cookie.
  ld.d $a1, $a0, _JB_SIGFLAG
  bstrins.d $a1, $zero, 0, 0

  // Save core registers.
  move $a2, $sp
  m_mangle_registers $a1, sp_reg=$a2
  st.d $ra,  $a0, _JB_RA
  st.d $a2,  $a0, _JB_SP
  st.d $fp,  $a0, _JB_FP
  st.d $s0,  $a0, _JB_S0
  st.d $s1,  $a0, _JB_S1
  st.d $s2,  $a0, _JB_S2
  st.d $s3,  $a0, _JB_S3
  st.d $s4,  $a0, _JB_S4
  st.d $s5,  $a0, _JB_S5
  st.d $s6,  $a0, _JB_S6
  st.d $s7,  $a0, _JB_S7
  st.d $s8,  $a0, _JB_S8
  m_unmangle_registers $a1, sp_reg=$a2

  // Save floating point registers.
  fst.d $fs0, $a0, _JB_FS0
  fst.d $fs1, $a0, _JB_FS1
  fst.d $fs2, $a0, _JB_FS2
  fst.d $fs3, $a0, _JB_FS3
  fst.d $fs4, $a0, _JB_FS4
  fst.d $fs5, $a0, _JB_FS5
  fst.d $fs6, $a0, _JB_FS6
  fst.d $fs7, $a0, _JB_FS7

  // Calculate the checksum and save it.
  m_calculate_checksum $t0, $a0, $t1
  st.d $t0, $a0, _JB_CHECKSUM

  li.d $a0, 0
  jr $ra
END(sigsetjmp)

// void siglongjmp(sigjmp_buf env, int value);
ENTRY_WEAK_FOR_NATIVE_BRIDGE(siglongjmp)
  // Check the checksum before doing anything.
  m_calculate_checksum $t0, $a0, $t1
  ld.d $t1, $a0, _JB_CHECKSUM
  bne $t0, $t1, L(checksum_failure)

  // Do we need to restore the signal mask?
  ld.d $a2, $a0, _JB_SIGFLAG
  andi $a3, $a2, 1
  beqz $a3, 1f

  addi.d $sp, $sp, -16
  st.d $a0, $sp, 0
  st.d $ra, $sp, 8

  // Restore the signal mask.
  move $t0, $a1 // Save 'value'.

  move $a2, $a0
  li.d $a0, 2 // SIG_SETMASK
  addi.d $a1, $a2, _JB_SIGMASK // new_mask
  li.d $a2, 0 // NULL
  bl sigprocmask
  move $a1, $t0 // Restore 'value'.

  // Restore original a0 and ra.
  ld.d $a0, $sp, 0
  ld.d $ra, $sp, 8
  addi.d $sp, $sp, 16

  ld.d $a2, $a0, _JB_SIGFLAG
1:
  bstrins.d $a2, $zero, 0, 0

  // Restore core registers.
  ld.d $ra,  $a0, _JB_RA
  ld.d $s0,  $a0, _JB_S0
  ld.d $s1,  $a0, _JB_S1
  ld.d $s2,  $a0, _JB_S2
  ld.d $s3,  $a0, _JB_S3
  ld.d $s4,  $a0, _JB_S4
  ld.d $s5,  $a0, _JB_S5
  ld.d $s6,  $a0, _JB_S6
  ld.d $s7,  $a0, _JB_S7
  ld.d $s8,  $a0, _JB_S8
  ld.d $fp,  $a0, _JB_FP
  ld.d $a3,  $a0, _JB_SP
  m_unmangle_registers $a2, sp_reg=$a3
  move $sp, $a3

  addi.d $sp, $sp, -24
  st.d   $ra, $sp, 0
  st.d   $a0, $sp, 8
  st.d   $a1, $sp, 16
  ld.d   $a0, $a0, _JB_SIGFLAG
  bl __bionic_setjmp_cookie_check
  ld.d   $ra, $sp, 0
  ld.d   $a0, $sp, 8
  ld.d   $a1, $sp, 16
  addi.d $sp, $sp, 24

  // Restore floating point registers.
  fld.d $fs0, $a0, _JB_FS0
  fld.d $fs1, $a0, _JB_FS1
  fld.d $fs2, $a0, _JB_FS2
  fld.d $fs3, $a0, _JB_FS3
  fld.d $fs4, $a0, _JB_FS4
  fld.d $fs5, $a0, _JB_FS5
  fld.d $fs6, $a0, _JB_FS6
  fld.d $fs7, $a0, _JB_FS7

  // Set return value.
  move $a0, $a1
  bnez $a0, 2f
  li.d $a0, 1
2:
  jr $ra

L(checksum_failure):
  bl __bionic_setjmp_checksum_mismatch
END(siglongjmp)

ALIAS_SYMBOL_WEAK_FOR_NATIVE_BRIDGE(longjmp, siglongjmp)
ALIAS_SYMBOL_WEAK_FOR_NATIVE_BRIDGE(_longjmp, siglongjmp)
