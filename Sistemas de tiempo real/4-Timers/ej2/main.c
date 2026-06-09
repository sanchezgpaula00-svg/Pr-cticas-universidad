/*
 * ej2.c
 *
 * Created: 22/04/2022 11:54:19
 * Author : Paula
 
 */ 
#include <avr/io.h>
#include <avr/interrupt.h>

int contador = 0;
int alto=0;
int bajo=0;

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
	TCCR1B = (1<<CS12);
	TCNT1H = 0xc2;
	TCNT1L = 0xf7;
}

ISR(TIMER1_OVF_vect){
	contador++;
	digitalWrite(contador);
	TCNT1H = alto;
	TCNT1L = bajo;
}

ISR(PCINT0_vect){
	if(PINB &(1<<PINB3)){
		alto=0x85;
		bajo=0xee;
		}else if(PINB &(1<<PINB4)){
		alto=0xc2;
		bajo=0xf7;
	}
}

ISR(INT0_vect){
	alto=0x0b;
	bajo=0xdc;
}

int main(void)
{
	/* Replace with your application code */
	cli();
	//initLeds();
	DDRB |= (1<<PB0)+(1<<PB1)+(1<<PB2);
	DDRC |= (1<<PC3)+(1<<PC4);
	DDRD |= (1<<PD4)+(1<<PD5)+(1<<PD7);
	//initPinChance();
	PCICR = (1<<PCIE0)+(1<<PCIE2);
	PCMSK0 = (1<<PCINT3)+(1<<PCINT4);
	//Habilito INT0
	//Habilito la mascara para INT0
	EIMSK = 0x01;
	//Configuro activacion  flanco de bajada
	EICRA = 0x02;
	//Borro el Flag register
	EIFR=0x00;
	iniciarTimer();
	sei();
	while (1)
	{
	}
}
