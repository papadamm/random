#ifdef CH32V003
  .global aes256_riscv_process
  .type aes256_riscv_process, %function
aes256_riscv_process:
  /* a0: 32-bit little endian pointer to state[] */
  /* a1: 32-bit little endian pointer to rk[] */

  /* calculate a 32-bit version of all (a0 ^ a1 ^ a2 ^ a3) */
  lw a2, 0(a0)    /* register a2 = top 8 bits a3 */
  slli a3, a2, 8  /* register a3 = top 8 bits a2 */
  slli a4, a2, 16 /* register a4 = top 8 bits a1 */
  slli a5, a2, 24 /* register a5 = top 8 bits a0 */
  xor t0, a2, a3
  xor t0, t0, a4
  xor t0, t0, a5
  srli t0, t0, 24 /* t0 = 8 bits of all (a0 ^ a1 ^ a2 ^ a3) */
  mv a2, t0
  slli t0, t0, 8
  or a2, a2, t0
  slli t0, t0, 8
  or a2, a2, t0
  slli t0, t0, 8
  or a2, a2, t0 /* register a2 = 32-bit version of 4 x all */

  lw t0, 0(a0) /* load 32-bits of state[0]->[3] in little endian format */
  srli t1, t0, 8
  slli t2, t0, 24
  or t2, t1, t2
  xor t2, t0, t2 /* register t2 = a3a2a1a0 XOR a0a3a2a1 */

  /* 4 x xtime (x << 1) */
  li t1, 0x7f7f7f7f /* 7 bits of each byte of 4 x xtime calculation */
  and t0, t1, t2
  slli t1, t0, 1 /* t1 = x << 1 */

  /* 4 x ((x & 0x80) ? 0x1b : 0) -> 0x1b = 0b00011011 */
  li t0, 0x80808080 /* MSB for each byte of 4 x xtime calculation */
  and t2, t0, t2
  srli t2, t2, 3 /* bit 4 */
  mv t0, t2
  srli t2, t2, 1 /* bit 3 */
  or t0, t2, t0
  srli t2, t2, 2 /* bit 1 */
  or t0, t2, t0
  srli t2, t2, 1 /* bit 0 */
  or t0, t2, t0 /* t0 = 0x80 != 0 ? 0x1b : 0 */

  /* 4 x ((x << 1) ^ (((x >> 7) & 1) * 0x1b)) */
  xor t2, t1, t0 /* register t2 = 4 x xtime result */

  lw t0, 0(a0) /* load 32-bit of state[0]->[3] in little endian format */
  xor t0, a2, t0 /* aN ^ all */
  xor t0, t2, t0 /* ^ hN */
  lw t1, 0(a1) /* load 32-bit of rk[] */
  xor t0, t1, t0 /* ^ rk[] */
  sw t0, 0(a0) /* store 32-bit result in result[] */
  ret
#endif
