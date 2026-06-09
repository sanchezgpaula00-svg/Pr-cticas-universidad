/*
 * adc2.c
 *
 * Created: 05/04/2022 20:05:16
 * Author : Paula
 */ 

#include <avr/io.h>

void initADC(void);
unsigned char getADCH(void);

int main(void)
{
	/* Replace with your application code */
	while (1);
}

void initADC(void){
	
	ADMUX = (1 << REFS0)+(1<<ADLAR);
	ADCSRA = (1<<ADEN)+(1<<ADPS2);
}

unsigned char getADCH(void){
	
	ADMUX |= (5 & 0x0F);
	ADCSRA |= (1<<ADSC);
	while(ADSRA &(1<<ADSC));
	return ADCH;
}
