/*
 * ej1.c
 *
 * Created: 22/04/2022 11:30:31
 * Author : Paula
 */ 
#include <avr/io.h>
#include <avr/interrupt.h>

int contador = 0;

void digitalWrite(unsigned char data){
	PORTB = (0b00000001 & data)<<2;
	PORTB |= (0b00000010 & data);
	PORTB |= (0b00000100 & data)>>2;
	PORTD = (0b00001000 & data) <<4;
	PORTD |= (0b00010000 & data)<<1;
	PORTD |= (0b00100000 & data)>>1;
	PORTC = (0b01000000 & data) >>2;
	PORTC |= (0b10000000 & data)>>4;
}

void iniciarTimer(){
	TIMSK1 = (1<<TOIE1);
	TCCR1B = (1<<CS11)|(1<<CS10);
	TCNT1H = 0x0B;
	TCNT1L = 0xDC;
}

ISR(TIMER1_OVF_vect){
	contador++;
	digitalWrite(contador);
	TCNT1H = 0x0B;
	TCNT1L = 0xDC;
}

int main(void)
{
	/* Replace with your application code */
	cli();
	DDRB = 0b00000111;
	DDRC = 0b00011000;
	DDRD = 0b10110000;
	iniciarTimer();
	sei();
	while (1)
	{
	}
}


