/*
 * adc3.c
 *
 * Created: 06/04/2022 15:49:52
 * Author : Paula
 */ 


#include <avr/io.h>

void initADC(void);
unsigned char getADCH(void);
void digitalWrite(unsigned char data);

int main(void)
{
	DDRB |= (1<<PB0)+(1<<PB1)+(1<<PB2);
	DDRC |= (1<<PC3)+(1<<PC4);
	DDRD |= (1<<PD4)+(1<<PD5)+(1<<PD7);
	unsigned char data;
	initADC();
	while (1)
	{
		data=getADCH();
		digitalWrite(data);
	}
}

void initADC(void){
	
	ADMUX = (1 << REFS0)+(1<<ADLAR);
	ADCSRA = (1<<ADEN)+(1<<ADPS2);
}

unsigned char getADCH(void){

	ADMUX |= (5 & 0x0F);
	ADCSRA |= (1<<ADSC);
	while(ADCSRA &(1<<ADSC));
	return ADCH;
}

void digitalWrite(unsigned char data){
	PORTB = (0b00000001 & data)<<2;
	PORTB |= (0b00000010 & data);
	PORTB |= (0b00000100 & data)>>2;
	PORTD = (0b00001000 & data)<<4;
	PORTD |= (0b00010000 & data)<<1;
	PORTD |= (0b00100000 & data)>>1;
	PORTC = (0b01000000 & data)>>2;
	PORTC |= (0b10000000 & data)>>4;
}

