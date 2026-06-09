/*
 * adc1.c
 *
 * Created: 05/04/2022 19:01:27
 * Author : Paula
 */ 

#include <avr/io.h>


void initADC(void);

int main(void)
{
	/* Replace with your application code */
	while (1);
}

void initADC(void){
	
	ADMUX = (1 << REFS0)+(1<<ADLAR);
	ADCSRA = (1<<ADEN)+(1<<ADPS2);
}

