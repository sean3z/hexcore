/* SPDX-License-Identifier: Apache-2.0 */
/* Built only for the Debian 12 sysroot release. Ubuntu's static libstdc++
 * references C23 glibc entry points that Debian 12 does not export.
 * Compile this file as gnu17 so glibc headers do not redirect strtol back
 * to __isoc23_strtol. */
#include <stdlib.h>

long __isoc23_strtol(const char* nptr, char** endptr, int base) {
  return strtol(nptr, endptr, base);
}

unsigned long __isoc23_strtoul(const char* nptr, char** endptr, int base) {
  return strtoul(nptr, endptr, base);
}

long long __isoc23_strtoll(const char* nptr, char** endptr, int base) {
  return strtoll(nptr, endptr, base);
}

unsigned long long __isoc23_strtoull(const char* nptr, char** endptr, int base) {
  return strtoull(nptr, endptr, base);
}
