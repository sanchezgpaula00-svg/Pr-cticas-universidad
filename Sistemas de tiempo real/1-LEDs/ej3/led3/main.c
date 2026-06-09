/*
 * led3.c
 *
 * Created: 31/03/2022 12:18:11
 * Author : Paula
 */ 


#include <avr/io.h>

void digitalWrite(unsigned char data);

int main(void)
{
	DDRB |= (1<<PB0)+(1<<PB1)+(1<<PB2);
	DDRC |= (1<<PC3)+(1<<PC4);
	DDRD |= (1<<PD4)+(1<<PD5)+(1<<PD7);
	while (1)
	{
		for(unsigned char i = 0; i<=255; i++){
			digitalWrite(i);
			for (int j =0; j<60000; j++);
		}
		
	}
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