/* SPDX-License-Identifier: MIT */
/*                                                                           */
/* remote-dtmf-buzzer-receiver.c - trigger DTMF playback via a radio link    */
/*                                                                           */
/* Copyright (C) 2026 Magnus Damm                                            */
/*                                                                           */
/* Requires the following software components [known working revision]:      */
/* - Hayley (https://github.com/papadamm/hayley) [commit 5a9d690]            */
/* - na4 (https://github.com/papadamm/random/) [commit 6be38ad]              */
/* Makes use of the UART example code from Hayley                            */
/* Also DTMF buzzer code has been extracted from dtmf-buzzer-ch32v003.sh     */
/*                                                                           */
/* List of target platforms and their known working toolchains:              */
/* - ch32v003f4p6-r0-1v1 (CH32V003 with Buzzer @ PD0, SiK Radio @ PD5, PD6   */
/*   riscv-none-elf-gcc (GCC 12.2.0 and Binutils 2.38)                       */
/*                                                                           */
/* To clean and build:                                                       */
/* % make HL=~/git/hayley/local-ch32v003.sh clean                            */
/* % make HL=~/git/hayley/local-ch32v003.sh                                  */
/*                                                                           */
/* Program the target and read out CH32V ESIG like this:                     */
/* % wlink flash file.hex                                                    */
/* % wlink dump 0x1ffff7e8 0x0c                                              */
/*                                                                           */
/* This converts a string to binary data, useful for ESIG ASCII -> binary    */
/* % echo 0102030405060708090a0b0c | xxd -r -p -u -c 0 | hexdump -C          */
/*                                                                           */
/* Trigger playback with process outlined in aes-radio-tool (send "DTMF")    */
/* Tested with ATS1=9 (9600n81), ATS14=1 and RTS14=0 (only RX/TX on target)  */
/*                                                                           */
/* The target does not adjust the radio, it treats the radio as a pipe       */
/* Simply use 51kt313t001 from one side to setup both radios with ATS/RTS    */
/*                                                                           */

#include <stdint.h>
void *memset(void *b, int c, int len);
void *memcpy(void *dst, const void *src, int n);
void *memcmp(const void *s1, const void *s2, int n);
#define memmove memcpy /* hack alert */
typedef uint32_t size_t;

/* assembly code entry point (point of no return at this point) */
void dtmf_buzzer();

/* simple strlen() version operating on one-byte-per char ASCII */
static int __strlen(const char *s)
{
  int i;

  for (i = 0; s[i] != '\0'; i++) {
  }

  return i;
}

#define __weak __attribute__((__weak__))
/* the assembly code implementation replaces these ones during linking */
__weak void uart_setup(void) {}
__weak void uart_tx(char ch) {}
__weak int uart_rx_available(void) { return 0; }
__weak char uart_rx(void) { return 'X'; } /* yet another hack warning */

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

#include "../na4/na4.c"

uint8_t result[INPUT_BUFSIZE];

static int __read_char(uint8_t *buf)
{
  char ch;

  while (1) {
    while (!(uart_rx_available())) {
      __asm ("nop");
    }

    ch = uart_rx();

    if (ch == '\n') {
      /* end of line means end of data stream from transmitter */
      uart_tx('\r');
      uart_tx('\n');
      return 0;
    } else {
      /* only let through characters supported by na4 */
      if (decode_char(ch) != -1) {
        *buf = ch;
        uart_tx(ch);
        return 1;
      }
    }
  }
}

static int read_na4(struct na4_context *ctx, uint8_t *buf, int bytes)
{
  int n;

  for (n = 0; n < bytes; n++) {
    if (__read_char(&buf[n]) == 0) {
      break;
    }
  }
  return n;
}

static int __write_chars(char *str, int n)
{
  int m;

  for (m = 0; m < n; m++) {
    uart_tx(str[m]);
  }
  return m;
}

static void __puts(char *str)
{
  __write_chars(str, __strlen(str));
}

static int write_na4(struct na4_context *ctx, uint8_t *buf, int bytes)
{
  /* make sure previously written data is zeroed out */
  memset(&result[0], 0, sizeof(result));
  
  /* store decoded result into array, this works for one frame of data */
  memcpy(&result[0], buf, MIN(bytes, sizeof(result)));

  return bytes;
}

static void flush_na4(struct na4_context *ctx) {}

/* this can be removed eventually, but useful to get errors from the decoder */
#define ERR_MSG(n, str) [n] = str
char *err_msg[] = {
  ERR_MSG(err_encode_1st_char, "unable to encode the first char"),
  ERR_MSG(err_tail_range, "tail length char out of range"),
  ERR_MSG(err_tail_signature_range, "sha256 tail length char mismatch"),
  ERR_MSG(err_tail_crypto_range, "crypto tail length char mismatch"),
  ERR_MSG(err_decode_ascii, "unable to decode ASCII data"),
  ERR_MSG(err_decode_1st_char, "unable to decode the first char"),
  ERR_MSG(err_unsupported_tail, "unsupported tail char or decode error"),
  ERR_MSG(err_crc_mismatch, "crc mismatch"),
  ERR_MSG(err_empty_stream, "empty stream or missing signature"),
  ERR_MSG(err_signature_mismatch, "signature mismatch"),
  ERR_MSG(err_stream_not_encrypted,
          "stream is not encrypted, but -e was specified"),
  ERR_MSG(err_buffer_failure, "buffer failure"),
  ERR_MSG(err_encrypted_stream, "encrypted stream requires -e"),
  ERR_MSG(err_encrypted_stream_no_secret,
          "stream is encrypted; secret required (-s / -e)"),
  ERR_MSG(err_secret_mismatch, "secret mismatch"),
  ERR_MSG(err_unable_to_read_secret, "unable to read secret"),
  ERR_MSG(err_crypto_no_secret,
          "unable to use crypto without a secret (-s / -e)"),
};

static void err_na4(struct na4_context *ctx, na4_err_t err)
{
  __puts("\r\nerror: ");
  __puts(err_msg[err]);
  __puts("\r\n");
}

static void warn_na4(struct na4_context *ctx, na4_warn_t warn) {}

/* yes, the following na4 functions are unused, silence the compiler */
void *unused_functions[] = {
  store_signature, encode_frame, read_secret, init_secret, process_secret,
  finish_secret_plaintext, finish_secret_decrypt, finish_secret_encrypt, };

int main(void)
{
  struct na4_context ctx;
  uart_setup();

  while (1) {
    memset(&ctx, 0, sizeof(ctx));
    memset(result, 0, sizeof(result));

    ctx.read = read_na4;
    ctx.write = write_na4;
    ctx.flush = flush_na4;
    ctx.err = err_na4;
    ctx.warn = warn_na4;

#if 0 // plain text
    /* plain text is the default mode for na4 */
    /* test by sending DTMF to the target using for instance: */
    /* % ( echo -n DTMF | ./na4 ) ; echo ) | dd bs=1 of=/dev/ttyUSB0 */
    /* 9600 bps wire speed works with semi optimized constant 77 divide  */
#endif

#if 0 // signature only, encryption disabled
    ctx.signature_enabled = 1;

    init_secret(&ctx);
    process_secret(&ctx, (uint8_t *)0x1ffff7e8, 0x0c); /* ESIG */
    finish_secret_plaintext(&ctx, 0x0c);

    /* this also works well, the decoder is using SHA256 for signature */
    /* the encoder needs to use ESIG data to create the signature with -s */
    /* the signature by itself is useful to authenticate, so pretty cool */
    /* test for instance by executing the following:                     */
    /* % ( ( ( ( echo 0011223344556677aabbccdd | xxd -r -p -u -c 0 ) \   */
    /* ; echo -n DTMF ) | ./na4 -s 12 ) ; echo ) | \                     */
    /* dd bs=1 speed=20 of=/dev/ttyUSB0                                  */
    /* tested with 20 characters per second rate as in the example above */
#endif

#if 0 // encryption and signature enabled
    ctx.signature_enabled = 1;
    ctx.encryption_enabled = 1;

    init_secret(&ctx);
    process_secret(&ctx, (uint8_t *)0x1ffff7e8, 0x0c); /* ESIG */
    finish_secret_decrypt(&ctx, 0x0c);

    /* with encryption enabled the decoding comes to a halt rather quickly */
    /* of course expected from a RV32EC (without hardware multiply / divide) */
    /* when decoding on CH32V003 the first plaintext frames decode as usual */
    /* however slows down quickly when starting to decode the encrypted data */
    /* decoding one frame of encrypted data seems to take quite some time, */
    /* the stop watch says 1 minute 51 seconds is needed for decode_frame() */
#endif

    /* the return value must be zero or positive for signature match */
    /* also the decoded data must match the string we are looking for */
    if (read_data(&ctx, NULL, OUTPUT_BUFSIZE,
		  decode_frame, compare_signature) >= 0) {
      if (memcmp(result, "DTMF", 5) == 0) {
	dtmf_buzzer(); /* make some noise */
	/* since this is a hack, the code will hang after tone generation */
      }
    }
  }

  return 0;
}
