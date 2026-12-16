/*
 * header.h
 *
 *  Created on: 30 sept 2026
 *      Author: Elian
 */

#ifndef MAIN_HEADER_H_
#define MAIN_HEADER_H_

#include "esp_attr.h"
#include <stdbool.h>
#include <unistd.h>

//configuraciones del timer
#define T_EN           (1UL << 31)		// Contador corriendo
#define T_INCREASE     (1UL << 30)		// Cuenta hacia arriba	
#define T_AUTORELOAD   (1UL << 29)		// Al llegar a la alarma, se recarga solo con el valo de LOADL0/HI
#define T_DIVIDER      (80UL << 13)   	// Prescaler de 16 bits // TB_clk = 80MHz / 80 = 1MHz -> 1 tick = 1us 
#define T_LEVEL_INT_EN (1UL << 11)		// Interrupción tipo nivel al alarmar
#define T_ALARM_EN     (1UL << 10)		// habilita la comparación contra ALARMLO/HI

//configuraciones de los gpios
#define EN_GPIO 		(2UL << 12) // Envia un 2 a la seleccion de funcion MCU_SEL
#define EN_PULLUP 	(1UL << 8)  // las resistencias en PULL-UP
#define SET_READ 	(1UL << 9)  // Habilita la lectura de entrada

//Regsitros Base
#define REG_GPIO_BASE	0x3FF44000	// Base para el periférico GPIO
#define REG_IO_MUX_BASE	0x3FF49000  // Base para el periférico IO_MUX
#define REG_TIM_G0_BASE 0x3FF5F000  // Base para el timer group 0

// Declaración de prototipos
void gpio_init(void);
void timer0_init(void);
void timer1_init(void);
void IRAM_ATTR timer0_isr(void *arg);
uint32_t timer1_read(void);
void introduccion (void);
void process (void);
void procesar_pulsos(void);
void procesar_eventos(void);
void color_rgb(bool R, bool G, bool B);

// enum para los registros del timer
typedef enum { t_loadlo, t_config, t_alarmlo, t_alarmhi, t_loadhi, t_load, int_ena, int_clr, num_timg_reg, t_lo, t_hi, t_update}timg_e;

//Registros para el Timer 0 / contador de 0.5s
volatile uint32_t *const timg_reg_t0[] = {
	
	[t_config] 	= (volatile uint32_t *)(REG_TIM_G0_BASE + 0x00),
	[t_alarmlo] = (volatile uint32_t *)(REG_TIM_G0_BASE + 0x10),
	[t_alarmhi] = (volatile uint32_t *)(REG_TIM_G0_BASE + 0x14),
	[t_loadlo] 	= (volatile uint32_t *)(REG_TIM_G0_BASE + 0x18),
	[t_loadhi] 	= (volatile uint32_t *)(REG_TIM_G0_BASE + 0x1C),
	[t_load] 	= (volatile uint32_t *)(REG_TIM_G0_BASE + 0x20),
	[int_ena] 	= (volatile uint32_t *)(REG_TIM_G0_BASE + 0x98),
	[int_clr] 	= (volatile uint32_t *)(REG_TIM_G0_BASE + 0xA4),
	[t_lo] 		= (volatile uint32_t *)(REG_TIM_G0_BASE + 0x04),
	[t_hi] 		= (volatile uint32_t *)(REG_TIM_G0_BASE + 0x08),
	[t_update] 	= (volatile uint32_t *)(REG_TIM_G0_BASE + 0x0C)
};

//Registros para el Timer 1 / contador de 3s
volatile uint32_t *const timg_reg_t1[] = {
	[t_config] 	= (volatile uint32_t *)(REG_TIM_G0_BASE + 0x24),
	[t_alarmlo] = (volatile uint32_t *)(REG_TIM_G0_BASE + 0x34),
	[t_alarmhi] = (volatile uint32_t *)(REG_TIM_G0_BASE + 0x38),
	[t_loadlo] 	= (volatile uint32_t *)(REG_TIM_G0_BASE + 0x3C),
	[t_loadhi] 	= (volatile uint32_t *)(REG_TIM_G0_BASE + 0x40),
	[t_load] 	= (volatile uint32_t *)(REG_TIM_G0_BASE + 0x44),
	[int_ena] 	= (volatile uint32_t *)(REG_TIM_G0_BASE + 0x98),
	[int_clr] 	= (volatile uint32_t *)(REG_TIM_G0_BASE + 0xA4),
	[t_lo] 		= (volatile uint32_t *)(REG_TIM_G0_BASE + 0x28),
	[t_hi] 		= (volatile uint32_t *)(REG_TIM_G0_BASE + 0x2C),
	[t_update] 	= (volatile uint32_t *)(REG_TIM_G0_BASE + 0x30)
};

//enum para los registros del GPIO
typedef enum {enable_w1ts, enable_w1tc, out_w1ts, out_w1tc, in}gpio_e;

// Registros GPIO, compartidos entre pines, Cabia el BIT, no la dirección
volatile uint32_t *const gpio_reg[] = {
	[enable_w1ts] 	= ((uint32_t *)(REG_GPIO_BASE + 0x24)), 	// Habilita el pin como salida
    [enable_w1tc]  	= ((uint32_t *)(REG_GPIO_BASE + 0x28)), 	// Habilita el pin como entrada
    [out_w1ts] 		= ((uint32_t *)(REG_GPIO_BASE + 0x08)), 	// Pin de salida en Alto
	[out_w1tc]		= ((uint32_t *)(REG_GPIO_BASE + 0x0C)), 	// Pin de salida en Bajo
	[in] 			= ((uint32_t *)(REG_GPIO_BASE + 0x3C))		// GPIO de solo lectura
};	

// Estructura para los botones
typedef struct {
	uint8_t 						pin;
	volatile uint32_t *const 	io_mux_reg;
	bool							state;
	bool							old_state;
	uint8_t 						count;
	uint32_t						press_start;
	uint8_t						hold_shot;
} botones_t;

// Estructura para los LEDs
typedef struct{
	uint8_t 						pin;
	volatile uint32_t *const		io_mux_reg;
} led_t;

typedef enum {BTN_R, BTN_B, NUM_BTN} btn_id_e;
typedef enum {LED_R, LED_G, LED_B, LED_I, NUM_LED} led_id_e;

// Asignar un gpio a cada boton
botones_t botones[NUM_BTN] = {
	[BTN_R] = {.pin = 17, .io_mux_reg = (volatile uint32_t *)(REG_IO_MUX_BASE + 0x50)},
	[BTN_B] = {.pin = 19, .io_mux_reg = (volatile uint32_t *)(REG_IO_MUX_BASE + 0x74)}
};

// Asiganr un gpio a cada LED
led_t leds [NUM_LED] = {
	[LED_R] = {.pin = 25, .io_mux_reg = (volatile uint32_t *)(REG_IO_MUX_BASE + 0x24)},
	[LED_G] = {.pin = 26, .io_mux_reg = (volatile uint32_t *)(REG_IO_MUX_BASE + 0x28)},
	[LED_B] = {.pin = 27, .io_mux_reg = (volatile uint32_t *)(REG_IO_MUX_BASE + 0x2C)},
	[LED_I] = {.pin = 5,  .io_mux_reg = (volatile uint32_t *)(REG_IO_MUX_BASE + 0x6C)},
};

#endif /* MAIN_HEADER_H_ */
