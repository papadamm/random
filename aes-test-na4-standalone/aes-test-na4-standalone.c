/* SPDX-License-Identifier: MIT */
/*                                                                           */
/* aes-test-na4-standalone.c - a standalone version of the na4 AES test code */
/*                                                                           */
/* Copyright (C) 2026 Magnus Damm                                            */
/*                                                                           */
/* Requires the following software components [known working revision]:      */
/* - Hayley (https://github.com/papadamm/hayley) [commit 5a9d690]            */
/* - aes-test-na4 (https://github.com/papadamm/random/) [commit 4f5d44a]     */
/* Makes use of the UART example code from Hayley                            */
/* Printf broken out of RTT example code from Hayley                         */
/*                                                                           */
/* List of target platforms and their known working toolchains:              */
/* - ch32v003f4p6-r0-1v1 (UART @ PD5, PD6)                                   */
/*   riscv-none-elf-gcc (GCC 12.2.0 and Binutils 2.38)                       */
/*                                                                           */
/* To clean and build:                                                       */
/* % make HL=~/git/hayley/local-ch32v003.sh clean                            */
/* % make HL=~/git/hayley/local-ch32v003.sh                                  */
/*                                                                           */

#include <stdint.h>
void *memset(void *b, int c, int len);
void *memcpy(void *dst, const void *src, int n);
void *memcmp(const void *s1, const void *s2, int n);
#define memmove memcpy /* hack alert */
typedef uint32_t size_t;

#define __STANDALONE__
#define __INTERNAL_MUL_77__
#define __INTERNAL_AES256_ENCRYPT_BLOCK__
#define NULL (void *)0

static void div_rem_77(uint16_t dividend,
                       uint16_t *quotient, uint16_t *remainder)
{
  uint16_t left = dividend;
  uint16_t divisor = 77;
  int n = sizeof(dividend) * 8;
  uint32_t v = divisor << n;
  uint16_t res = 0;

  do {
    while (v > left) {
      v >>= 1;
      n--;
    }

    res += 1 << n;
    left -= v;
  } while (n > 0);

  *quotient = res;
  *remainder = left;
}

int printf(const char *format, ...);
#include "../aes-test-na4/aes-test-na4.c"

__attribute__((__weak__)) void uart_setup(void) {}

int main(void)
{
  uart_setup();
  aes_test_na4();
  return 0;
}
