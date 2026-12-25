// SPDX-License-Identifier: Apache-2.0
#include <stddef.h>
#include <stdio.h>

#ifdef _WIN32
#include <windows.h>
#include <bcrypt.h>
#else
#include <stdio.h>
#endif

void randombytes(unsigned char* out, unsigned long long count) {
#ifdef _WIN32
  if (BCryptGenRandom(NULL, out, (ULONG)count, BCRYPT_USE_SYSTEM_PREFERRED_RNG) != 0) {
    for (unsigned long long i = 0; i < count; ++i) {
      out[i] = 0;
    }
  }
#else
  FILE* file = fopen("/dev/urandom", "rb");
  if (file == NULL || fread(out, 1, (size_t)count, file) != (size_t)count) {
    for (unsigned long long i = 0; i < count; ++i) {
      out[i] = 0;
    }
  }
  if (file != NULL) {
    fclose(file);
  }
#endif
}
