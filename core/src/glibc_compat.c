/* SPDX-License-Identifier: Apache-2.0 */
/* Ubuntu's static libstdc++ references C23 glibc entry points. Debian 12
 * glibc does not export them, so provide the same behavior via strtol. */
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
