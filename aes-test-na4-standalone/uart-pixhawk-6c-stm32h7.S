#ifdef PIXHAWK_6C_STM32H743 /* USART code for PIXHAWK_6C_STM32H743 */
#define UART_REG(n) (0x40005000 + (n)) /* UART5 */
/* code assumes pin assignment is TX at PC12, RX at PD2 */
  .syntax unified

  .global uart_setup
  .type uart_setup, %function
uart_setup:
  /* setup RCC_AHB4ENR to enable clocks to GPIOC + GPIOD */
  ldr r0, =0x0000000c
  ldr r2, =0x580244e0 /* RCC_AHB4ENR */
  str r0, [r2]

  /* set PC12 TX pin as function */
  ldr r0, =0xfeffffff
  ldr r2, =0x58020800 /* GPIOC_MODER */
  str r0, [r2]

  /* select function 8 for UART5_TX */
  ldr r0, =0x00080000
  ldr r2, =0x58020824 /* GPIOC_AFRH */
  str r0, [r2]

  /* set PD2 RX pin as function */
  ldr r0, =0xffffffef
  ldr r2, =0x58020c00 /* GPIOD_MODER */
  str r0, [r2]

  /* select function 8 for UART5_RX */
  ldr r0, =0x00000800
  ldr r2, =0x58020c20 /* GPIOD_AFRL */
  str r0, [r2]

  /* setup RCC_APB1LENR to enable clocks to UART5 */
  ldr r0, =(1 << 20)
  ldr r2, =0x580244e8 /* RCC_APB1LENR */
  str r0, [r2]

  /* configure 8 data bits and no parity in CR1 */
  movs r0, #0 /* UE=0, M10=00, PCE=0 */
  ldr r2, =UART_REG(0x00) /* CR1 */
  str r0, [r2]

  /* configure 9600 bps baud rate in BRR */
  ldr r0, =0x1996
  ldr r2, =UART_REG(0x0c) /* BRR */
  str r0, [r2]

  /* configure stop bits in CR2 */
  movs r0, #0 /* STOP=00 (1 stop bit) */
  ldr r2, =UART_REG(0x04) /* CR2 */
  str r0, [r2]

  /* set UE in CR1 */
  ldr r0, = (1 << 0) /* UE=1, M10=00, PCE=0 */
  ldr r2, =UART_REG(0x00) /* CR1 */
  str r0, [r2]

  /* enable transmitter and receiver by setting TE and RE in CR1 */
  ldr r0, =(1 << 0) | (1 << 3) | (1 << 2) /* UE, TE, RE */
  ldr r2, =UART_REG(0x00) /* CR1 */
  str r0, [r2]
  bx lr

  .global uart_tx
  .type uart_tx, %function
uart_tx:
  /* poll TXE */
uart_tx_poll_txe00:
  ldr r2, =UART_REG(0x1c) /* ISR */
  ldr r2, [r2]
  ands r2, #(1 << 7) /* TXE */
  beq uart_tx_poll_txe00

  ldr r2, =UART_REG(0x28) /* TDR */
  str r0, [r2]

  /* poll TXE again */
uart_tx_poll_txe10:
  ldr r2, =UART_REG(0x1c) /* ISR */
  ldr r2, [r2]
  ands r2, #(1 << 7) /* TXE */
  beq uart_tx_poll_txe10

  /* poll TC after TXE */
uart_tx_poll_tc1:
  ldr r2, =UART_REG(0x1c) /* ISR */
  ldr r2, [r2]
  ands r2, #(1 << 6) /* TC */
  beq uart_tx_poll_tc1

  /* at this point the TX data has left the UART */
  bx lr

  .global uart_rx
  .type uart_rx, %function
uart_rx:
  ldr r2, =UART_REG(0x1c) /* ISR */
  ldr r2, [r2]
  ands r2, #(1 << 5) /* RXNE */
  beq uart_rx

  ldr r2, =UART_REG(0x24) /* RDR */
  ldr r0, [r2]
  bx lr

  .global uart_rx_available
  .type uart_rx_available, %function
uart_rx_available:
  ldr r2, =UART_REG(0x1c) /* ISR */
  ldr r2, [r2]
  and r2, #(1 << 5) /* RXNE */
  lsr r0, r2, 5
  bx lr

  .align 2
  .pool
#endif
