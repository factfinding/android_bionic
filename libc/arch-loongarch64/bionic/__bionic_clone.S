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

#include <private/bionic_asm.h>

// pid_t __bionic_clone(int flags, void* child_stack, pid_t* parent_tid, void* tls, pid_t* child_tid, int (*fn)(void*), void* arg);

ENTRY_PRIVATE(__bionic_clone)
  // Push 'fn' and 'arg' onto the child stack.
  addi.d  $a1, $a1, -16
  st.d    $a5, $a1, 0
  st.d    $a6, $a1, 8

  // LoongArch's clone syscall takes child_tid before tls.
  move    $t0, $a3
  move    $a3, $a4
  move    $a4, $t0

  // Make the system call.
  li.d    $a7, __NR_clone
  syscall 0

  // Are we the child?
  beqz    $a0, L(child)

  // Did the clone(2) fail?
  bltz    $a0, L(failure)
  // Nope, we're the parent, and our work here is done.
  jr      $ra

L(failure):
  // Set errno if something went wrong.
  sub.d   $a0, $zero, $a0
  b       __set_errno_internal

L(child):
  // We're in the child now. Set the end of the frame record chain.
  move    $fp, $zero
  // Setting ra to 0 will make the unwinder stop at __start_thread.
  move    $ra, $zero
  // Call __start_thread with the 'fn' and 'arg' we stored on the child stack.
  ld.d    $a0, $sp, 0
  ld.d    $a1, $sp, 8
  addi.d  $sp, $sp, 16
  b       __start_thread
END(__bionic_clone)
