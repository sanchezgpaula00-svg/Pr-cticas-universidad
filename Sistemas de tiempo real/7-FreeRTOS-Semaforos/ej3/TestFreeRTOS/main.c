#include "FreeRTOS.h"
#include "task.h"
#include <avr/io.h>
#include <avr/interrupt.h>
#include "semphr.h"

// GLOBAL VARS
unsigned char contador = 0;
SemaphoreHandle_t mi_semaforo;

void digitalWrite(int n)
{
	PORTB = (0b00000001 & n)<<2;
	PORTB |= (0b00000010 & n);
	PORTB |= (0b00000100 & n)>>2;
	PORTD = (0b00001000 & n)<<4;
	PORTD |= (0b00010000 & n)<<1;
	PORTD |= (0b00100000 & n)>>1;
	PORTC = (0b01000000 & n)>>2;
	PORTC |= (0b10000000 & n)>>4;
	vTaskDelay(600);
}

void incrementarContador(void* parameter)
{
	while(mi_semaforo == NULL); // Wait for semaphore to be ready
	for (;;)
	{
		// See if we can obtain the semaphore. If the semaphore is not
		// available wait 10 ticks to see if it becomes free.
		if(xSemaphoreTake(mi_semaforo, ( TickType_t ) 10 ) == pdTRUE )
		{
			// WE GOT THE SEMAPHORE
			contador++;
			digitalWrite(contador);
		}
		else
		{
			// WE COULD NOT GET THE SEMAPHORE, WAIT AGAIN
		}
	}
}

// MAIN PROGRAM
int main(void)
{
	cli();
	
	// CONFIGURE IRQ
	DDRB |= (1<<PB0)+(1<<PB1)+(1<<PB2);
	DDRC |= (1<<PC3)+(1<<PC4); 
	DDRD |= (1 <<PD4)+(1<<PD5)+(1<<PD7);
	PCICR = (1<<PCIE2);
	PCMSK2=(1<<PCINT18);
	sei();
	// CREATE BLINKER TASK AND ITS SEMPAHORE
	mi_semaforo = xSemaphoreCreateCounting(100,0);
	xTaskCreate(incrementarContador, "mitask", configMINIMAL_STACK_SIZE, NULL,tskIDLE_PRIORITY+1, NULL);
	// START SCHELUDER
	vTaskStartScheduler();
	return 0;
}

// IDLE TASK
void vApplicationIdleHook(void)
{
	// THIS RUNS WHILE NO OTHER TASK RUNS
}


ISR(PCINT2_vect){
	if((PIND & (1<<PIND2))>>2){
		BaseType_t xHigherPriorityTaskWoken = pdFALSE;
		xSemaphoreGiveFromISR(mi_semaforo, &xHigherPriorityTaskWoken);
	}
}