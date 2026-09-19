/*
 * Copyright (C) 2026 The Android Open Source Project
 * SPDX-License-Identifier: Apache-2.0
 */
#include <dlfcn.h>
#include <stdint.h>
#include <stdio.h>
#include <unistd.h>

int main(int argc, char** argv) {
  if (argc != 2) return 2;
  void* handle = dlopen(argv[1], RTLD_NOW | RTLD_LOCAL);
  if (!handle) {
    fprintf(stderr, "dlopen: %s\n", dlerror());
    return 3;
  }
  const auto* magic = static_cast<const uint64_t*>(dlsym(handle, "probe_magic"));
  if (!magic) return 4;
  const uint64_t actual = *magic;
  printf("page_size=%d magic=%016llx %s\n", getpagesize(),
         static_cast<unsigned long long>(actual),
         actual == 0x123456789abcdef0ULL ? "PASS" : "FAIL");
  dlclose(handle);
  return actual == 0x123456789abcdef0ULL ? 0 : 1;
}
