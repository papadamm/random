__attribute__((__weak__)) void uart_tx(char ch) {}

static int __write_chars(char *str, int n)
{
  int m;

  for (m = 0; m < n; m++) {
    if (str[m] == '\n') {
      uart_tx('\r');
    }
    uart_tx(str[m]);
  }
  return m;
}

unsigned SEGGER_RTT_Write(unsigned ch, const void *buf, unsigned n)
{
  return __write_chars((void *)buf, n);
}

static unsigned mul_10(unsigned x)
{
  return x * 10;
}

static unsigned div_N(unsigned dividend, unsigned divisor)
{
  unsigned res;
  unsigned left = dividend;

  /* slow but simple */

  res = 0;
  while (left >= divisor) {
    res++;
    left -= divisor;
  }

  return res;
}

static unsigned div_10(unsigned dividend)
{
  return div_N(dividend, 10);
}

static unsigned mul_16(unsigned x)
{
  return x << 4;
}

static unsigned div_16(unsigned dividend)
{
  return dividend >> 4;
}

#include "SEGGER_RTT_Printf.c"

int printf(const char *format, ...)
{
  int ret;
  va_list vl;

  va_start(vl, format);
  ret = SEGGER_RTT_vprintf(0, format, &vl);
  va_end(vl);
  return ret;
}
