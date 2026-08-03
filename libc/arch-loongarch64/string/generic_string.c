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

// Portable C implementations of the string/mem functions bionic normally
// provides as hand-optimized assembly per architecture. These exist so
// loongarch64 has a correct (if unoptimized) libc while a real LSX/LASX
// assembly implementation is written later (see Berberis/ART JIT backend
// work tracked separately).

#include <stddef.h>

void* memcpy(void* dst, const void* src, size_t n) {
  unsigned char* d = (unsigned char*)dst;
  const unsigned char* s = (const unsigned char*)src;
  for (size_t i = 0; i < n; i++) d[i] = s[i];
  return dst;
}

void* memmove(void* dst, const void* src, size_t n) {
  unsigned char* d = (unsigned char*)dst;
  const unsigned char* s = (const unsigned char*)src;
  if (d == s || n == 0) return dst;
  if (d < s) {
    for (size_t i = 0; i < n; i++) d[i] = s[i];
  } else {
    for (size_t i = n; i != 0; i--) d[i - 1] = s[i - 1];
  }
  return dst;
}

void* memset(void* dst, int c, size_t n) {
  unsigned char* d = (unsigned char*)dst;
  for (size_t i = 0; i < n; i++) d[i] = (unsigned char)c;
  return dst;
}

int memcmp(const void* s1, const void* s2, size_t n) {
  const unsigned char* a = (const unsigned char*)s1;
  const unsigned char* b = (const unsigned char*)s2;
  for (size_t i = 0; i < n; i++) {
    if (a[i] != b[i]) return (int)a[i] - (int)b[i];
  }
  return 0;
}

void* memchr(const void* src, int c, size_t n) {
  const unsigned char* s = (const unsigned char*)src;
  const unsigned char needle = (unsigned char)c;
  for (size_t i = 0; i < n; i++) {
    if (s[i] == needle) return (void*)(s + i);
  }
  return NULL;
}

void* memrchr(const void* src, int c, size_t n) {
  const unsigned char* s = (const unsigned char*)src;
  const unsigned char needle = (unsigned char)c;
  while (n != 0) {
    n--;
    if (s[n] == needle) return (void*)(s + n);
  }
  return NULL;
}

size_t strlen(const char* s) {
  size_t n = 0;
  while (s[n] != '\0') n++;
  return n;
}

size_t strnlen(const char* s, size_t max_length) {
  size_t n = 0;
  while (n < max_length && s[n] != '\0') n++;
  return n;
}

char* strchr(const char* s, int c) {
  const char needle = (char)c;
  for (;;) {
    if (*s == needle) return (char*)s;
    if (*s == '\0') return NULL;
    s++;
  }
}

char* strchrnul(const char* s, int c) {
  const char needle = (char)c;
  while (*s != '\0' && *s != needle) s++;
  return (char*)s;
}

char* strrchr(const char* s, int c) {
  const char needle = (char)c;
  const char* result = NULL;
  do {
    if (*s == needle) result = s;
  } while (*s++ != '\0');
  return (char*)result;
}

int strcmp(const char* s1, const char* s2) {
  while (*s1 != '\0' && *s1 == *s2) { s1++; s2++; }
  return (int)(unsigned char)*s1 - (int)(unsigned char)*s2;
}

int strncmp(const char* s1, const char* s2, size_t n) {
  for (size_t i = 0; i < n; i++) {
    unsigned char c1 = (unsigned char)s1[i];
    unsigned char c2 = (unsigned char)s2[i];
    if (c1 != c2) return (int)c1 - (int)c2;
    if (c1 == '\0') return 0;
  }
  return 0;
}

char* strcpy(char* dst, const char* src) {
  char* d = dst;
  while ((*d++ = *src++) != '\0') { }
  return dst;
}

char* strncpy(char* dst, const char* src, size_t n) {
  size_t i = 0;
  for (; i < n && src[i] != '\0'; i++) dst[i] = src[i];
  for (; i < n; i++) dst[i] = '\0';
  return dst;
}

char* stpcpy(char* dst, const char* src) {
  while ((*dst = *src) != '\0') { dst++; src++; }
  return dst;
}

char* stpncpy(char* dst, const char* src, size_t n) {
  size_t i = 0;
  for (; i < n && src[i] != '\0'; i++) dst[i] = src[i];
  char* end = dst + i;
  for (; i < n; i++) dst[i] = '\0';
  return end;
}

char* strcat(char* dst, const char* src) {
  char* d = dst;
  while (*d != '\0') d++;
  while ((*d++ = *src++) != '\0') { }
  return dst;
}

char* strncat(char* dst, const char* src, size_t n) {
  char* d = dst;
  while (*d != '\0') d++;
  size_t i = 0;
  for (; i < n && src[i] != '\0'; i++) d[i] = src[i];
  d[i] = '\0';
  return dst;
}

// Fortify entry points. bionic/bionic/fortify.cpp provides the diagnostic
// failure handlers; the fast path just forwards to the functions above.
void* __memcpy_chk_fail(void* dst, const void* src, size_t count, size_t dst_len);
void* __memcpy_chk(void* dst, const void* src, size_t count, size_t dst_len) {
  if (__builtin_expect(count > dst_len, 0)) {
    return __memcpy_chk_fail(dst, src, count, dst_len);
  }
  return memcpy(dst, src, count);
}

void* __memset_chk_fail(void* dst, int byte, size_t count, size_t dst_len);
void* __memset_chk(void* dst, int byte, size_t count, size_t dst_len) {
  if (__builtin_expect(count > dst_len, 0)) {
    return __memset_chk_fail(dst, byte, count, dst_len);
  }
  return memset(dst, byte, count);
}
