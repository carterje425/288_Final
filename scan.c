#include <stdint.h>
#include <stdbool.h>
#include <inc/tm4c123gh6pm.h>
#include <driverlib/interrupt.h>
#include <inc/hw_ints.h>
#include "Timer.h"
#include "scan.h"
#include <math.h>


#define CLOCK_HZ       16000000UL

// PING Constants (PB3 -> Timer 3B)
#define TIMER3_MASK    0x00FFFFFFUL
#define PB3            0x08
#define CAPTURE_FLAG   0x00000400UL

// Servo PWM Constants (PB5 -> Timer 1B, 50 Hz = 20 ms period = 320,000 cycles)
#define PB5            0x20
#define PWM_PERIOD     320000UL

// Standard servo pulse limits (1 ms = 16,000 cycles, 2 ms = 32,000 cycles)
//  Adjust these two values for our specific CyBot servo
#define SERVO_0_DEG    7000UL  //could be around 10000
#define SERVO_180_DEG  35000UL  //could be around 35000 need to check (current values are for cybot 02)


static volatile uint32_t rise_tick = 0;
static volatile uint32_t echo_ticks = 0;
static volatile uint32_t wraps = 0;
static volatile uint8_t edge_state = 0;
static volatile uint8_t finished = 0;


static void ping_timer_input(void) {
    GPIO_PORTB_DIR_R &= ~PB3;
    GPIO_PORTB_AFSEL_R |= PB3;
    GPIO_PORTB_PCTL_R = (GPIO_PORTB_PCTL_R & ~0x0000F000UL) | 0x00007000UL; // PB3 = T3CCP1
    GPIO_PORTB_DEN_R |= PB3;
}

static void ping_gpio_output(void) {
    GPIO_PORTB_AFSEL_R &= ~PB3;
    GPIO_PORTB_DIR_R |= PB3;
    GPIO_PORTB_DEN_R |= PB3;
    GPIO_PORTB_DATA_R &= ~PB3;
}

void ping_timer3b_handler(void) {
    uint32_t tick = TIMER3_TBR_R & TIMER3_MASK;
    TIMER3_ICR_R = CAPTURE_FLAG;

    if (finished) return;

    if (edge_state == 0) {
        rise_tick = tick;
        edge_state = 1;
    } else {
        echo_ticks = (rise_tick - tick) & TIMER3_MASK;
        if (tick > rise_tick) wraps++;
        finished = 1;
        edge_state = 2;
    }
}

static uint16_t adc_read_internal(void) {
    uint16_t result;
    ADC0_ISC_R = 0x08;
    ADC0_PSSI_R = 0x08;
    while ((ADC0_RIS_R & 0x08) == 0) {}
    result = ADC0_SSFIFO3_R & 0x0FFF;
    ADC0_ISC_R = 0x08;
    return result;
}

static int ping_read_internal(void) {
    uint32_t ticks;
    int timeout_ms = 0;

    TIMER3_IMR_R &= ~CAPTURE_FLAG;
    edge_state = 0;
    finished = 0;
    TIMER3_ICR_R = CAPTURE_FLAG;

    ping_gpio_output();
    timer_waitMicros(2);
    GPIO_PORTB_DATA_R |= PB3;
    timer_waitMicros(10);
    GPIO_PORTB_DATA_R &= ~PB3;

    ping_timer_input();
    TIMER3_ICR_R = CAPTURE_FLAG;
    TIMER3_IMR_R |= CAPTURE_FLAG;

    while (!finished && timeout_ms < 40) {
        timer_waitMillis(1);
        timeout_ms++;
    }
    TIMER3_IMR_R &= ~CAPTURE_FLAG;
    if (!finished) return -1;

    ticks = echo_ticks;
    return (int)((ticks * 17000.0f / CLOCK_HZ) + 0.5f);
}


void scan_init(void) {
    // 1 Enable peripheral clocks for Port B, ADC0, Timer 1, and Timer 3
    SYSCTL_RCGCGPIO_R |= 0x02;   // Port B
    SYSCTL_RCGCADC_R |= 0x01;    // ADC0
    SYSCTL_RCGCTIMER_R |= 0x0A;  // Timer 1 + Timer 3

    while ((SYSCTL_PRGPIO_R & 0x02) == 0) {}
    while ((SYSCTL_PRADC_R & 0x01) == 0) {}
    while ((SYSCTL_PRTIMER_R & 0x0A) != 0x0A) {}

    // 2 Initialize ADC0 on PB4 (AIN10)
    GPIO_PORTB_DIR_R &= ~0x10;
    GPIO_PORTB_AFSEL_R |= 0x10;
    GPIO_PORTB_DEN_R &= ~0x10;
    GPIO_PORTB_AMSEL_R |= 0x10;

    ADC0_ACTSS_R &= ~0x08;
    ADC0_PC_R = (ADC0_PC_R & ~0x0F) | 0x01;
    ADC0_EMUX_R &= ~0xF000;
    ADC0_SSMUX3_R = 10;
    ADC0_SSCTL3_R = 0x06;
    ADC0_IM_R &= ~0x08;
    ADC0_SAC_R = 0x04; // Averages 16 samples
    ADC0_ISC_R = 0x08;
    ADC0_ACTSS_R |= 0x08;

    // 3 Initialize PING Timer 3B on PB3 (T3CCP1)
    GPIO_PORTB_AMSEL_R &= ~PB3;
    ping_gpio_output();

    TIMER3_CTL_R &= ~0x00000100UL; // Disable Timer 3B
    TIMER3_CFG_R = 0x04;           // Split 16 bit timers
    TIMER3_TBMR_R = 0x07;          // Capture, edge-time, count down
    TIMER3_CTL_R = (TIMER3_CTL_R & ~0x00000C00UL) | 0x00000C00UL; // both edges
    TIMER3_TBILR_R = 0xFFFF;
    TIMER3_TBPR_R = 0xFF;          // 24-bit countdown
    TIMER3_ICR_R = CAPTURE_FLAG;
    TIMER3_IMR_R &= ~CAPTURE_FLAG;

    IntRegister(INT_TIMER3B, ping_timer3b_handler);
    NVIC_EN1_R |= (1UL << 4);      // IRQ 36 = Timer 3B
    IntMasterEnable();
    TIMER3_CTL_R |= 0x00000100UL;  // Enable Timer 3B

    // 4 Initialize Servo PWM Timer 1B on PB5 (T1CCP1)
    GPIO_PORTB_AMSEL_R &= ~PB5;
    GPIO_PORTB_DIR_R |= PB5;
    GPIO_PORTB_AFSEL_R |= PB5;
    GPIO_PORTB_PCTL_R = (GPIO_PORTB_PCTL_R & ~0x00F00000UL) | 0x00700000UL; // PB5 = T1CCP1
    GPIO_PORTB_DEN_R |= PB5;

    TIMER1_CTL_R &= ~0x00000100UL; // Disable Timer 1B
    TIMER1_CFG_R = 0x04;           // Split 16-bit timers
    TIMER1_TBMR_R = 0x0A;          // PWM mode (TBAMS=1, TBCMR=0, TBMR=2)
    TIMER1_CTL_R &= ~0x00004000UL; // TBPWML = 0 (non-inverted PWM)

    // Load 20ms period (320,000 = 0x04E200)
    TIMER1_TBILR_R = PWM_PERIOD & 0xFFFF;
    TIMER1_TBPR_R = (PWM_PERIOD >> 16) & 0xFF;

    // Default to 90 degrees on startup
    servo_move(90);

    TIMER1_CTL_R |= 0x00000100UL;  // Enable Timer 1B
}

void servo_move(uint16_t degrees) {
    if (degrees > 180) {
        degrees = 180;
    }

    // Calculate high pulse width in clock cycles
    uint32_t pulse_cycles = SERVO_0_DEG + (((uint32_t)degrees * (SERVO_180_DEG - SERVO_0_DEG)) / 180UL);

    // Because Timer 1B counts DOWN in PWM mode, the match value is (Period - High_Time)
    uint32_t match_val = PWM_PERIOD - pulse_cycles;

    TIMER1_TBMATCHR_R = match_val & 0xFFFF;
    TIMER1_TBPMR_R = (match_val >> 16) & 0xFF;
}

void scan_angle(uint16_t angle, scan_data_t *sensor_data) {
    servo_move(angle);
    timer_waitMillis(50); // Allow servo to reach angle before reading sensors

    //  Read raw ADC value
    int raw = adc_read_internal();
    sensor_data->IR_raw_val = raw;

    // Convert raw ADC to centimeters
    // Replace 100000.0f and -1.15f specific CyBots coefficients
    if (raw > 400) {
        sensor_data->ir_dist = (24285.0f / ((float)raw - 285.0f)) + 1.25f;    //need to complete
    } else {
        sensor_data->ir_dist = 999.0f; // Safe fallback if raw is 0
    }

    //read ping
    sensor_data->sound_dist = (float)ping_read_internal();
}
