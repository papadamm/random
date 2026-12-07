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

#define NULL (void *)0
#define __STANDALONE__
#define __INTERNAL_MUL_77__
#define __INTERNAL_DIV_REM_77__
#define __INTERNAL_AES256_ENCRYPT_BLOCK__

/* unconditionally enable semi optimized constant divide implementation */
#undef __INTERNAL_DIV_REM_77__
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

/* for CH32V003 enable optimized assembly AES256 processing */
#ifdef CH32V003
#define ENABLE_RV32EC_AES256
#undef __INTERNAL_AES256_ENCRYPT_BLOCK__
#endif

int printf(const char *format, ...);
#include "../aes-test-na4/aes-test-na4.c"

#ifdef ENABLE_RV32EC_AES256
void aes256_riscv_process(uint8_t *state, const uint8_t *rk);

static void aes256_encrypt_block(const AES_CTX *ctx,
                                 const uint8_t in[16], uint8_t out[16])
{
  uint8_t state[16];
  const uint8_t *rk = ctx->round_keys;
  int round, i;

  /* AddRoundKey (Round 0) */
  for (i = 0; i < 16; i++) {
      state[i] = in[i] ^ rk[i];
  }
  rk += 16;

  /* Rounds 1 to 13 */
  for (round = 1; round < AES256_ROUNDS; round++) {
    uint8_t t[16];

    /* First make a copy of state */
    memcpy(&t[0], &state[0], 16);

    /* SubBytes + ShiftRows using the copy */
    state[0] = aes_sbox[t[0]];  state[1] = aes_sbox[t[5]];
    state[2] = aes_sbox[t[10]]; state[3] = aes_sbox[t[15]];

    state[4] = aes_sbox[t[4]];   state[5] = aes_sbox[t[9]];
    state[6] = aes_sbox[t[14]];  state[7] = aes_sbox[t[3]];

    state[8] = aes_sbox[t[8]];   state[9] = aes_sbox[t[13]];
    state[10] = aes_sbox[t[2]];  state[11] = aes_sbox[t[7]];

    state[12] = aes_sbox[t[12]]; state[13] = aes_sbox[t[1]];
    state[14] = aes_sbox[t[6]];  state[15] = aes_sbox[t[11]];

    /* MixColumns + AddRoundKey */
    for (i = 0; i < 16; i += 4) {
      aes256_riscv_process(&state[i], &rk[i]); /* hook in our custom code */
    }
    rk += 16;
  }

  /* Final Round (Round 14): SubBytes + ShiftRows + AddRoundKey (No MixColumns) */
  out[0]  = aes_sbox[state[0]]  ^ rk[0];
  out[1]  = aes_sbox[state[5]]  ^ rk[1];
  out[2]  = aes_sbox[state[10]] ^ rk[2];
  out[3]  = aes_sbox[state[15]] ^ rk[3];

  out[4]  = aes_sbox[state[4]]  ^ rk[4];
  out[5]  = aes_sbox[state[9]]  ^ rk[5];
  out[6]  = aes_sbox[state[14]] ^ rk[6];
  out[7]  = aes_sbox[state[3]]  ^ rk[7];

  out[8]  = aes_sbox[state[8]]  ^ rk[8];
  out[9]  = aes_sbox[state[13]] ^ rk[9];
  out[10] = aes_sbox[state[2]]  ^ rk[10];
  out[11] = aes_sbox[state[7]]  ^ rk[11];

  out[12] = aes_sbox[state[12]] ^ rk[12];
  out[13] = aes_sbox[state[1]]  ^ rk[13];
  out[14] = aes_sbox[state[6]]  ^ rk[14];
  out[15] = aes_sbox[state[11]] ^ rk[15];
}
#endif /* ENABLE_RV32EC_AES256 */

__attribute__((__weak__)) void uart_setup(void) {}

int main(void)
{
  uart_setup();
  aes_test_na4();
  return 0;
}
