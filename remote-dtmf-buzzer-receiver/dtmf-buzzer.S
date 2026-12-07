#ifdef CH32V003F4P6_R0_1V1 /* hook up buzzer to PD0 */
  .text
  .global dtmf_buzzer
  .type dtmf_buzzer, %function
dtmf_buzzer:
  /* turn on clock to GPIO PORTD via IOPDEN bit in RCC_APB2PCENR */

  li t0, 0x20 /* IOPDEN=1 */
  li t1, 0x40021018 /* RCC_APB2PCENR */
  sw t0, 0(t1)

  /* enable PLL with HSI to double operating frequency */

  li t0, 1 << 24 /* PLLON */
  li t1, 0x40021000 /* R32_RCC_CTLR */
  sw t0, 0(t1)

  li t0, 2 /* SW[1:0] = 0b10 (PLL) */
  li t1, 0x40021004 /* R32_RCC_CFGR0 */
  sw t0, 0(t1)

  /* configure PD0 pin */

  li t0, 0x44444443 /* MODE0[1:0], CNF0[1:0] setup, others reset default */
  li t1, 0x40011400 /* R32_GPIOD_CFGLR */
  sw t0, 0(t1)

  /* a2: the GPIO value used to set the pin */
  /* a3: the GPIO value used to clear the pin */
  /* a4: the GPIO clear/set register */

  li a2, 1 << 0 /* set GPIO output to 1 */
  li a3, 1 << 16 /* clear GPIO output to 0 */
  li a4, 0x40011410 /* R32_GPIOD_BSHR */

  /* a5: shared sample accumulator for Delta-Sigma DAC */
  /* gp: index into playback string */

  li a5, 0

start_over:

  li gp, 0

next_tone:
  /* ra: sample down counter, used to keep track of the duration of one tone */
  li ra, 1500000 / 3

  /* decode ascii string and determine which tones to play */
  la t0, string
  add t1, gp, t0
  lb t0, 0(t1)
  li t1, 0
  beq t0, t1, hang

  li t1, ' '
  beq t0, t1, space
  addi t2, t0, -'0'

  la t0, digit2bandX
  add t0, t0, t2
  lb t0, 0(t0)
  slli t0, t0, 2

  la t1, digit2bandY
  add t1, t1, t2
  lb t1, 0(t1)
  slli t1, t1, 2

  /* a0: tone X playback pitch */
  /* a1: tone Y playback pitch */
  /* s0: tone X playback counter */
  /* s1: tone Y playback counter */

  la a0, freqX
  add a0, a0, t0
  lw a0, 0(a0)

  la a1, freqY
  add a1, a1, t1
  lw a1, 0(a1)

  j start_zero

space:
  li a0, 0
  li a1, 0

start_zero:
  la s0, 0
  la s1, 0

next_sample:
  /* retrieve X, temporarily store in t2 */
  srli t0, s0, 8
  andi t0, t0, 255
  la t1, sine
  add t2, t1, t0
  lb t2, 0(t2)

  /* retrieve Y, temporarily store in t1 */
  srli t0, s1, 8
  andi t0, t0, 255
  la t1, sine
  add t1, t1, t0
  lb t1, 0(t1)

  add a5, a5, t1
  add a5, a5, t2
  bgez a5, acc_pos

  addi a5, a5, 256
  sw a3, 0(a4) /* clear GPIO output to 0 */
  j end_sample

acc_pos:
  addi a5, a5, -256
  sw a2, 0(a4) /* set GPIO output to 1 */
  nop
  
end_sample:
  add  s0, s0, a0
  add  s1, s1, a1

  addi ra, ra, -1
  bnez ra, next_sample

  addi gp, gp, 1
  j next_tone

hang:
  j hang

string:
  .ascii "0 1 2 3 4 5 6 7 8 9"

 /* ['0'], ['1'] .. ['9'] */
digit2bandX:
  .byte 3, 0, 0, 0, 1, 1, 1, 2, 2, 2

digit2bandY:
  .byte 1, 0, 1, 2, 0, 1, 2, 0, 1, 2

  .macro  snd freq
  .long   (256 * 256) / (1500000 / \freq)
  .endm

  .align 2

freqX:
  snd(697)
  snd(770)
  snd(852)
  snd(941)

freqY:
  snd(1209)
  snd(1336)
  snd(1477)
  snd(1633)

sine:
.byte 3
.byte 6
.byte 9
.byte 12
.byte 16
.byte 19
.byte 22
.byte 25
.byte 28
.byte 31
.byte 34
.byte 37
.byte 40
.byte 43
.byte 46
.byte 49
.byte 51
.byte 54
.byte 57
.byte 60
.byte 63
.byte 65
.byte 68
.byte 71
.byte 73
.byte 76
.byte 78
.byte 81
.byte 83
.byte 85
.byte 88
.byte 90
.byte 92
.byte 94
.byte 96
.byte 98
.byte 100
.byte 102
.byte 104
.byte 106
.byte 107
.byte 109
.byte 111
.byte 112
.byte 113
.byte 115
.byte 116
.byte 117
.byte 118
.byte 120
.byte 121
.byte 122
.byte 122
.byte 123
.byte 124
.byte 125
.byte 125
.byte 126
.byte 126
.byte 126
.byte 127
.byte 127
.byte 127
.byte 127
.byte 127
.byte 127
.byte 127
.byte 126
.byte 126
.byte 126
.byte 125
.byte 125
.byte 124
.byte 123
.byte 122
.byte 122
.byte 121
.byte 120
.byte 118
.byte 117
.byte 116
.byte 115
.byte 113
.byte 112
.byte 111
.byte 109
.byte 107
.byte 106
.byte 104
.byte 102
.byte 100
.byte 98
.byte 96
.byte 94
.byte 92
.byte 90
.byte 88
.byte 85
.byte 83
.byte 81
.byte 78
.byte 76
.byte 73
.byte 71
.byte 68
.byte 65
.byte 63
.byte 60
.byte 57
.byte 54
.byte 51
.byte 49
.byte 46
.byte 43
.byte 40
.byte 37
.byte 34
.byte 31
.byte 28
.byte 25
.byte 22
.byte 19
.byte 16
.byte 12
.byte 9
.byte 6
.byte 3
.byte 0
.byte -3
.byte -6
.byte -9
.byte -12
.byte -16
.byte -19
.byte -22
.byte -25
.byte -28
.byte -31
.byte -34
.byte -37
.byte -40
.byte -43
.byte -46
.byte -49
.byte -51
.byte -54
.byte -57
.byte -60
.byte -63
.byte -65
.byte -68
.byte -71
.byte -73
.byte -76
.byte -78
.byte -81
.byte -83
.byte -85
.byte -88
.byte -90
.byte -92
.byte -94
.byte -96
.byte -98
.byte -100
.byte -102
.byte -104
.byte -106
.byte -107
.byte -109
.byte -111
.byte -112
.byte -113
.byte -115
.byte -116
.byte -117
.byte -118
.byte -120
.byte -121
.byte -122
.byte -122
.byte -123
.byte -124
.byte -125
.byte -125
.byte -126
.byte -126
.byte -126
.byte -127
.byte -127
.byte -127
.byte -127
.byte -127
.byte -127
.byte -127
.byte -126
.byte -126
.byte -126
.byte -125
.byte -125
.byte -124
.byte -123
.byte -122
.byte -122
.byte -121
.byte -120
.byte -118
.byte -117
.byte -116
.byte -115
.byte -113
.byte -112
.byte -111
.byte -109
.byte -107
.byte -106
.byte -104
.byte -102
.byte -100
.byte -98
.byte -96
.byte -94
.byte -92
.byte -90
.byte -88
.byte -85
.byte -83
.byte -81
.byte -78
.byte -76
.byte -73
.byte -71
.byte -68
.byte -65
.byte -63
.byte -60
.byte -57
.byte -54
.byte -51
.byte -49
.byte -46
.byte -43
.byte -40
.byte -37
.byte -34
.byte -31
.byte -28
.byte -25
.byte -22
.byte -19
.byte -16
.byte -12
.byte -9
.byte -6
.byte -3
.byte 0
#endif /* CH32V003F4P6_R0_1V1 */
