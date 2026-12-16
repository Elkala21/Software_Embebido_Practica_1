#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>
#include <sys/_intsup.h>
#include <unistd.h>
#include "esp_intr_types.h"
#include "freertos/projdefs.h"
#include "header.h"
#include "soc/gpio_struct.h"
#include "soc/interrupts.h"
#include "esp_intr_alloc.h"
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#define VERSION  2

#if VERSION == 1
#define HOLD_DELAY 3000000 	// 3s
#define DB_DELAY 50	// 50ms

//declaración de variables
typedef enum{APAGADO, STANDBY, RUNNING}machine_states_e;
uint8_t machine_state = APAGADO; 
intr_handle_t timer0_intr_handle;
uint32_t now = 0; 
volatile uint32_t tick_count = 0;

void IRAM_ATTR timer0_isr(void *arg){
	*timg_reg_t0[int_clr] = (1 << 0);		// Limpia la interrupción de Timer0 
	*timg_reg_t0[t_config] |= T_ALARM_EN; 	// Rearma la alarma para el próximo evento
	tick_count ++;
}

void app_main(void){
	
	gpio_init();
	timer0_init();
	timer1_init();
	
	process();	
}

void gpio_init(void){
	
	// Configuración de los LEDs
	for(int i = 0; i < NUM_LED; i++){
		
		*leds[i].io_mux_reg = EN_GPIO;					// Configura el LED como GPIO generico
		*gpio_reg[enable_w1ts] = (1 << leds[i].pin);	// Configura el pin del LED como salida
	}
	
	// Configuración de los botones
	for(int i = 0; i < NUM_BTN; i++){
		
		// Configura el LED como GPIO generico, la resistencia en pullup, y habilita la lectura de entrada
		*botones[i].io_mux_reg = EN_GPIO | EN_PULLUP | SET_READ;
		*gpio_reg[enable_w1tc] = (1 << botones[i].pin);	// Configura el pin del boton como entrada
	}
}

void timer0_init(void){ //timer de interrupción cada .25s
	// Contador en 0 antes de arrancar (timer aún deshabilitado)
	*timg_reg_t0[t_loadlo] 	= 0;
	*timg_reg_t0[t_loadhi] 	= 0;	
	*timg_reg_t0[t_load]	= 1; // Cualquier valor dispara la recarga manual
	
	// Valor de alarma: DIVIDER = 80; 250,000 ticks = 0.25s
	*timg_reg_t0[t_alarmlo] = 250000;
	*timg_reg_t0[t_alarmhi]	= 0; 
	
	// Configuración + arranque del timer
	*timg_reg_t0[t_config] = T_EN | T_INCREASE | T_AUTORELOAD | T_DIVIDER | T_LEVEL_INT_EN | T_ALARM_EN;
	
	// Habilita la interrupción de timer0
	*timg_reg_t0[int_ena] = (1 << 0);
	
	// Engancha la inerrupción de timer0 a la CPU
	esp_intr_alloc(14, 0, timer0_isr, NULL, &timer0_intr_handle);
}

void timer1_init(void){		// timer para decidir si es se trata de una pulsacion o un clic, solo cuenta hacia arriba
	// Contador en 0 antes de arrancar (timer aún deshabilitado)
	*timg_reg_t1[t_loadlo] 	= 0;
	*timg_reg_t1[t_loadhi] 	= 0;	
	*timg_reg_t1[t_load]	= 1; // Cualquier valor dispara la recarga manual
		
	// Arranca el timer contando hacia arriba, sin alarma de interrupción
	*timg_reg_t1[t_config] = T_EN | T_INCREASE | T_DIVIDER;
}

uint32_t timer1_read(void){			// leer el valor del timer1
	*timg_reg_t1[t_update] = 1; 	// Congela el valor actual del contador en LO/HI
	return *timg_reg_t1[t_lo];
}

void introduccion(void){	//Función que despliega el mensaje de bienvenida
	printf("#################################################\n");
	printf("# INSTITUTO TECNOLOGICO DEL ESTADO DE CHIHUAHUA #\n");
	printf("#                                               #\n");
	printf("#      SOFTWARE EMBEBIDO                        #\n");
	printf("#      PRACTICA 1                               #\n");
	printf("#                                               #\n");
	printf("#################################################\n");
	printf("#                                               #\n");
	printf("#  Alumno: Elian Emmanuel Lopez Calahorra       #\n");
	printf("#  Numero de control: 23060153                  #\n");
	printf("#                                               #\n");
	printf("#################################################\n\n");
	vTaskDelay(pdMS_TO_TICKS(3000));
	printf("#################################################\n");
	printf("#                                               #\n");
	printf("#  INSTRUCCIONES:                               #\n");
	printf("#                                               #\n");
	printf("#  Para enceder el sistema deje precionado      #\n");
	printf("#  cualquiera de los 2 botones por 3 segundos,  #\n");
	printf("#  el sistema pasara a modo STANDBY.            #\n");
	printf("#                                               #\n");
	printf("#  Ya que el sistema se encuente en modo        #\n");
	printf("#  STANDBY, use la siguiente convinacion de     #\n");
	printf("#  botones para obtener los diferentes colores: #\n");
	printf("#                                               #\n");
	printf("#  Cyan: presione el boton rojo dos veces       #\n");
	printf("#  Magenta: presione el boton azul una vez      #\n");
	printf("#  Amarillo: presione el azul dos veces.        #\n");
	printf("#                                               #\n");
	printf("#  Presionar los botones hara que el sistema    #\n");
	printf("#  pase de modo STANDBY a modo RUNNING.         #\n");
	printf("#                                               #\n");
	printf("#  El color obtenido sera siempre el de la      #\n");
	printf("#  ultima condicion cumplida.                   #\n");
	printf("#                                               #\n");
	printf("#  El sistema regresara a modo STANDBY siempre  #\n");
	printf("#  que se precione mas de 2 veces cualquiera    #\n");
	printf("#  de los dos botones.                          #\n");
	printf("#                                               #\n");
	printf("#  Para apagar el sistema, deje pulsado         #\n");
	printf("#  cualquiera de los 2 botones por mas de 3     #\n");
	printf("#  segundos.                                    #\n");
	printf("#                                               #\n");
	printf("#################################################\n");
}

void process(void){
	//contador de pulsaciones
	introduccion();
	
	printf("\n Estado: APAGADO\n");
	
	while(true){
		procesar_pulsos();
		procesar_eventos();
	}
}

void procesar_pulsos(void){ // Función que determina el estado de la maquina de estados finitos y determina si la entrada es un clic o una pulsacion
	
	for(int i = 0; i < NUM_BTN; i++){
		
		now = timer1_read();
		botones[i].state = (*gpio_reg[in] >> botones[i].pin) & 1; //leer el estado del botón
		
		//botones[i].press_start = timer1_read();
		
		if(!botones[i].state && botones[i].old_state){ // flanco de baajada del botón
			botones[i].press_start = now;
			botones[i].hold_shot = 0;
		}
		
		if(!botones[i].old_state && !botones[i].state && ((now - botones[i].press_start) >= HOLD_DELAY)){
			botones[i].hold_shot = 1;				//bandera que diferencia entre clic y dejar pulsado
			botones[i].press_start = now;			//"reinicia el contador de 3 segundos"
			
			if (machine_state == APAGADO){
							
				machine_state = STANDBY;			// Se enciende el sistema
				printf("Estado: STANDBY\n");
							
			}else{
				machine_state = APAGADO;			// Se apaga el sistema
				printf("Estado: APAGADO\n");
				botones[BTN_R].count = 0;					// Se reinician cuentas
				botones[BTN_B].count = 0;
				color_rgb(false, false, false); // Apagar LEDs
			}
		}

		
		if(!(machine_state == APAGADO)){			//state, RUNNING O STANDBY
			if(botones[i].state && !botones[i].old_state && !botones[i].hold_shot){ //se detecta un click

				botones[i].count++;
				
				if(i == BTN_R){
					if(botones[BTN_R].count == 2){
						color_rgb(false, true, true); // Color Cyan
					}
				}
				
				if (i == BTN_B) {
					if(botones[BTN_B].count == 1){
						color_rgb(true, false, true); // Color Magenta
					}
					if(botones[BTN_B].count == 2){
						color_rgb(true, true, false); // Color Amarillo
					}
				}
				
				if(botones[i].count < 3){ // Cuentas menores a 3
					
					machine_state = RUNNING;
					printf("Estado: RUNNING[%d B][%d R]\n", botones[BTN_R].count, botones[BTN_B].count);
					
				} else {         	// Cuenta mayor a 3
					
					machine_state = STANDBY;
					botones[BTN_R].count = 0;					// Se reinician cuentas
					botones[BTN_B].count = 0;
					printf("Estado: STANDBY\n");
					color_rgb(false, false, false); // Apagar LEDs
				}	
			}
		}
		botones[i].old_state = botones[i].state;
		vTaskDelay(pdMS_TO_TICKS(DB_DELAY)); //debouncer 
	}
}

void procesar_eventos(void){		// Función que procesa el estado del LED_I dependiendo del estado de la maquina de estados finitos
	int class_count = 0;
	static bool led_i_on = false;
	static uint32_t last_tick_count = 0;
	
		switch(machine_state){
		
		case(APAGADO):
			*gpio_reg[out_w1tc] = (1 << leds[LED_I].pin); // LED fijo apagado
				break;
				
		case(STANDBY):
			class_count = 4; // 4 ciclos de .5s = 2s
			break;
			
		case(RUNNING):
			class_count = 1; // 1 ciclo de .5s
			break;
	}

	if((tick_count - last_tick_count >= class_count) && machine_state){ 		// Compara que el numero de "ticks" corresponda al de la clase seleccionada, y solo se activa si la clase no es APAGADO
		last_tick_count = tick_count;											// Reinicia la cuenta si la condicion se cumplió
		led_i_on = !led_i_on;													// Alterana el estado del LED de encendido a apagado
		
		if(led_i_on) 	*gpio_reg[out_w1ts] = (1 << leds[LED_I].pin);
		else			*gpio_reg[out_w1tc] = (1 << leds[LED_I].pin);
	}
}

void color_rgb(bool R, bool G, bool B){		// Función que modifica el color del LEDrgb   	
	// Apagar todos los LEDs
	*gpio_reg[out_w1tc] = (1 << leds[LED_R].pin) | (1 << leds[LED_G].pin) | (1 << leds[LED_B].pin);
	
	// Encender los LEDs seleccionados
	if(R) *gpio_reg[out_w1ts] = (1 << leds[LED_R].pin);
	if(G) *gpio_reg[out_w1ts] = (1 << leds[LED_G].pin);
	if(B) *gpio_reg[out_w1ts] = (1 << leds[LED_B].pin);
}
#endif

#if VERSION == 2

#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>
#include <sys/_intsup.h>
#include <unistd.h>
#include "esp_intr_types.h"
#include "freertos/projdefs.h"
#include "header.h"
#include "soc/gpio_struct.h"
#include "soc/interrupts.h"
#include "esp_intr_alloc.h"
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#define HOLD_DELAY 3000000 	// 3s
#define DB_DELAY 50	// 50ms

//declaración de variables
typedef enum{APAGADO, STANDBY, RUNNING}machine_states_e;
uint8_t machine_state = APAGADO;
intr_handle_t timer0_intr_handle;		// handle que pide esp_intr_alloc; no se usa después, pero la firma lo exige
uint32_t now = 0;						// snapshot de timer1_read(), tomado una vez por botón en cada vuelta del for
volatile uint32_t tick_count = 0;		// lo escribe la ISR de Timer0, lo lee procesar_eventos(): tiene que ser volatile

void IRAM_ATTR timer0_isr(void *arg){
	*timg_reg_t0[int_clr] = (1 << 0);		// Limpia la bandera RAW/ST; si no se limpia, la interrupción se vuelve a disparar sola al salir de la ISR
	*timg_reg_t0[t_config] |= T_ALARM_EN; 	// ALARM_EN se autodeshabilita solo al dispararse: hay que rearmarlo para el próximo evento
	tick_count ++;							// Cuenta los disparos de 0.25s; procesar_eventos() los usa para decidir cuándo alternar el LED_I
}

void app_main(void){

	gpio_init();
	timer0_init();
	timer1_init();

	process();
}

void gpio_init(void){

	// Configuración de los LEDs
	for(int i = 0; i < NUM_LED; i++){

		*leds[i].io_mux_reg = EN_GPIO;					// Configura el LED como GPIO generico
		*gpio_reg[enable_w1ts] = (1 << leds[i].pin);	// Configura el pin del LED como salida
	}

	// Configuración de los botones
	for(int i = 0; i < NUM_BTN; i++){

		// Configura el botón como GPIO genérico, la resistencia en pullup, y habilita la lectura de entrada
		*botones[i].io_mux_reg = EN_GPIO | EN_PULLUP | SET_READ;
		*gpio_reg[enable_w1tc] = (1 << botones[i].pin);	// Configura el pin del boton como entrada
	}
}

void timer0_init(void){ //timer de interrupción cada .25s
	// Contador en 0 antes de arrancar (timer aún deshabilitado)
	*timg_reg_t0[t_loadlo] 	= 0;
	*timg_reg_t0[t_loadhi] 	= 0;
	*timg_reg_t0[t_load]	= 1; // Cualquier valor dispara la recarga manual

	// Valor de alarma: DIVIDER = 80 -> 1 tick = 1us; 250,000 ticks = 0.25s
	*timg_reg_t0[t_alarmlo] = 250000;
	*timg_reg_t0[t_alarmhi]	= 0;

	// Arranca el timer (EN), cuenta hacia arriba (INCREASE), se recarga solo al llegar a la alarma (AUTORELOAD,
	// si no, solo interrumpiría una vez en toda la ejecución), interrupción por nivel (LEVEL_INT_EN) y arma
	// la primera alarma (ALARM_EN, se autodeshabilita después de cada disparo)
	*timg_reg_t0[t_config] = T_EN | T_INCREASE | T_AUTORELOAD | T_DIVIDER | T_LEVEL_INT_EN | T_ALARM_EN;

	// Habilita que la fuente de Timer0 pueda llegar a la CPU (máscara, se configura una sola vez;
	// distinto de ALARM_EN, que hay que rearmar en cada disparo)
	*timg_reg_t0[int_ena] = (1 << 0);

	// Registra timer0_isr para la fuente 14 (TG_T0_LEVEL_INT, Tabla 7 del TRM) y la conecta, a través
	// de la Matriz de Interrupciones, a una línea libre de la CPU
	esp_intr_alloc(14, 0, timer0_isr, NULL, &timer0_intr_handle);
}

void timer1_init(void){		// Timer de lectura libre (sin interrupción), usado para medir cuánto lleva presionado un botón
	// Contador en 0 antes de arrancar (timer aún deshabilitado)
	*timg_reg_t1[t_loadlo] 	= 0;
	*timg_reg_t1[t_loadhi] 	= 0;
	*timg_reg_t1[t_load]	= 1; // Cualquier valor dispara la recarga manual

	// Arranca el timer contando hacia arriba, sin alarma de interrupción
	*timg_reg_t1[t_config] = T_EN | T_INCREASE | T_DIVIDER;
}

uint32_t timer1_read(void){			// Devuelve el valor actual del contador de Timer1, en microsegundos
	*timg_reg_t1[t_update] = 1; 	// Copia el valor del contador a LO/HI (el contador en sí sigue corriendo, esto no lo detiene)
	return *timg_reg_t1[t_lo];
}

void introduccion(void){	//Función que despliega el mensaje de bienvenida
	printf("#################################################\n");
	printf("# INSTITUTO TECNOLOGICO DEL ESTADO DE CHIHUAHUA #\n");
	printf("#                                               #\n");
	printf("#      SOFTWARE EMBEBIDO                        #\n");
	printf("#      PRACTICA 1                               #\n");
	printf("#                                               #\n");
	printf("#################################################\n");
	printf("#                                               #\n");
	printf("#  Alumno: Elian Emmanuel Lopez Calahorra       #\n");
	printf("#  Numero de control: 23060153                  #\n");
	printf("#                                               #\n");
	printf("#################################################\n\n");
	vTaskDelay(pdMS_TO_TICKS(3000));
	printf("#################################################\n");
	printf("#                                               #\n");
	printf("#  INSTRUCCIONES:                               #\n");
	printf("#                                               #\n");
	printf("#  Para enceder el sistema deje precionado      #\n");
	printf("#  cualquiera de los 2 botones por 3 segundos,  #\n");
	printf("#  el sistema pasara a modo STANDBY.            #\n");
	printf("#                                               #\n");
	printf("#  Ya que el sistema se encuente en modo        #\n");
	printf("#  STANDBY, use la siguiente convinacion de     #\n");
	printf("#  botones para obtener los diferentes colores: #\n");
	printf("#                                               #\n");
	printf("#  Cyan: presione el boton rojo dos veces       #\n");
	printf("#  Magenta: presione el boton azul una vez      #\n");
	printf("#  Amarillo: presione el azul dos veces.        #\n");
	printf("#                                               #\n");
	printf("#  Presionar los botones hara que el sistema    #\n");
	printf("#  pase de modo STANDBY a modo RUNNING.         #\n");
	printf("#                                               #\n");
	printf("#  El color obtenido sera siempre el de la      #\n");
	printf("#  ultima condicion cumplida.                   #\n");
	printf("#                                               #\n");
	printf("#  El sistema regresara a modo STANDBY siempre  #\n");
	printf("#  que se precione mas de 2 veces cualquiera    #\n");
	printf("#  de los dos botones.                          #\n");
	printf("#                                               #\n");
	printf("#  Para apagar el sistema, deje pulsado         #\n");
	printf("#  cualquiera de los 2 botones por mas de 3     #\n");
	printf("#  segundos.                                    #\n");
	printf("#                                               #\n");
	printf("#################################################\n");
}

void process(void){
	introduccion();

	printf("\n Estado: APAGADO\n");

	// Bucle principal: cada vuelta revisa los botones y, con el estado ya actualizado, refleja el LED_I
	while(true){
		procesar_pulsos();
		procesar_eventos();
	}
}

void procesar_pulsos(void){ // Determina si cada botón tuvo un clic o una pulsación sostenida, y actualiza la máquina de estados

	for(int i = 0; i < NUM_BTN; i++){

		now = timer1_read();
		botones[i].state = (*gpio_reg[in] >> botones[i].pin) & 1; //leer el estado del botón

		if(!botones[i].state && botones[i].old_state){ // flanco de bajada del botón (se presionó)
			botones[i].press_start = now;
			botones[i].hold_shot = 0;
		}

		// Se cumplieron los 3s con el botón sostenido: alterna APAGADO/STANDBY
		if(!botones[i].old_state && !botones[i].state && ((now - botones[i].press_start) >= HOLD_DELAY)){
			botones[i].hold_shot = 1;				//bandera que diferencia entre clic y dejar pulsado
			botones[i].press_start = now;			// de poco efecto real: hold_shot ya evita que esto se repita mientras siga presionado

			if (machine_state == APAGADO){

				machine_state = STANDBY;			// Se enciende el sistema
				printf("Estado: STANDBY\n");

			}else{
				machine_state = APAGADO;			// Se apaga el sistema
				printf("Estado: APAGADO\n");
				botones[BTN_R].count = 0;					// Se reinician cuentas
				botones[BTN_B].count = 0;
				color_rgb(false, false, false); // Apagar LEDs
			}
		}


		if(!(machine_state == APAGADO)){			// Solo aplica si el sistema está encendido (STANDBY o RUNNING)
			if(botones[i].state && !botones[i].old_state && !botones[i].hold_shot){ //se detecta un click

				botones[i].count++;

				if(i == BTN_R){
					if(botones[BTN_R].count == 2){
						color_rgb(false, true, true); // Color Cyan
						printf("Estado: RUNNING[%d B][%d R], color Cyan\n", botones[BTN_R].count, botones[BTN_B].count);
					}
					
					if(botones[BTN_R].count == 1){
						printf("Estado: RUNNING[%d B][%d R]\n", botones[BTN_R].count, botones[BTN_B].count);
					}
				}

				if (i == BTN_B) {
					if(botones[BTN_B].count == 1){
						color_rgb(true, false, true); // Color Magenta
						printf("Estado: RUNNING[%d B][%d R], color Magenta\n", botones[BTN_R].count, botones[BTN_B].count);
					}
					if(botones[BTN_B].count == 2){
						color_rgb(true, true, false); // Color Amarillo
						printf("Estado: RUNNING[%d B][%d R], color Amarillo\n", botones[BTN_R].count, botones[BTN_B].count);
					}
				}

				if(botones[i].count < 3){ // Cuentas menores a 3

					machine_state = RUNNING;
					//printf("Estado: RUNNING[%d B][%d R]\n", botones[BTN_R].count, botones[BTN_B].count);

				} else {         	// Cuenta igual o mayor a 3

					machine_state = STANDBY;
					botones[BTN_R].count = 0;					// Se reinician cuentas
					botones[BTN_B].count = 0;
					printf("Estado: STANDBY\n");
					color_rgb(false, false, false); // Apagar LEDs
				}
			}
		}
		botones[i].old_state = botones[i].state;
		vTaskDelay(pdMS_TO_TICKS(DB_DELAY)); //debouncer
	}
}

void procesar_eventos(void){		// Función que procesa el estado del LED_I dependiendo del estado de la maquina de estados finitos
	int class_count = 0;			// cuántos ticks de 0.25s hay que esperar antes de alternar el LED, según el estado
	static bool led_i_on = false;
	static uint32_t last_tick_count = 0;

		switch(machine_state){

		case(APAGADO):
			*gpio_reg[out_w1tc] = (1 << leds[LED_I].pin); // LED fijo apagado
				break;

		case(STANDBY):
			class_count = 4; // 4 ticks x 0.25s = 1s de medio periodo -> periodo completo de parpadeo: 2s
			break;

		case(RUNNING):
			class_count = 1; // 1 tick x 0.25s = 0.25s de medio periodo -> periodo completo de parpadeo: 0.5s
			break;
	}

	// Compara si ya pasaron suficientes ticks para alternar, y solo si el sistema no está APAGADO
	// (machine_state != 0 funciona como el "falso" implícito de APAGADO en el enum)
	if((tick_count - last_tick_count >= class_count) && machine_state){
		last_tick_count = tick_count;											// Guarda la referencia para el próximo intervalo
		led_i_on = !led_i_on;													// Alterna el estado del LED (encendido <-> apagado)

		if(led_i_on) 	*gpio_reg[out_w1ts] = (1 << leds[LED_I].pin);
		else			*gpio_reg[out_w1tc] = (1 << leds[LED_I].pin);
	}
}

void color_rgb(bool R, bool G, bool B){		// Función que modifica el color del LED RGB
	// Apagar todos los LEDs
	*gpio_reg[out_w1tc] = (1 << leds[LED_R].pin) | (1 << leds[LED_G].pin) | (1 << leds[LED_B].pin);

	// Encender los LEDs seleccionados
	if(R) *gpio_reg[out_w1ts] = (1 << leds[LED_R].pin);
	if(G) *gpio_reg[out_w1ts] = (1 << leds[LED_G].pin);
	if(B) *gpio_reg[out_w1ts] = (1 << leds[LED_B].pin);
}

#endif