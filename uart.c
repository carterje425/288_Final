#include <stdint.h>
#include <inc/tm4c123gh6pm.h>
#include "uart.h"

// UART1 on PB0(RX), PB1(TX), 115200 baud, 16 MHz.
// No driverlib/interrupt.h or hw_ints.h required.
void uart_init(void)
{
    SYSCTL_RCGCUART_R |= 0x02;
    SYSCTL_RCGCGPIO_R |= 0x02;
    while ((SYSCTL_PRGPIO_R & 0x02) == 0) {}
    UART1_CTL_R &= ~1U;
    GPIO_PORTB_AFSEL_R |= 0x03;
    GPIO_PORTB_PCTL_R = (GPIO_PORTB_PCTL_R & ~0xFF) | 0x11;
    GPIO_PORTB_DEN_R |= 0x03;
    GPIO_PORTB_DIR_R = (GPIO_PORTB_DIR_R & ~0x01) | 0x02;
    UART1_IBRD_R = 8;
    UART1_FBRD_R = 44;
    UART1_LCRH_R = 0x60; // 8N1
    UART1_CC_R = 0;
    UART1_CTL_R |= 0x301;
}
void uart_sendChar(char c)
{
    while (UART1_FR_R & 0x20) {}
    UART1_DR_R = c;
}
char uart_receive(void)
{
    while (UART1_FR_R & 0x10) {}
    return (char)(UART1_DR_R & 0xFF);
}
void uart_sendStr(const char *s)
{
    while (*s) uart_sendChar(*s++);
}
