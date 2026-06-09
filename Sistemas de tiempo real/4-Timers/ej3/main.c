/*
 * ej3.c
 *
 * Created: 22/04/2022 12:01:56
 * Author : Paula
 */ 

#include <avr/io.h>
#include <avr/interrupt.h>

int volatile contador = 0;
int volatile estado = 1;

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

void iniciarTimerT1(){
	TIMSK1 = (1<<TOIE1);
	TCCR1B = (1<<CS12)+(1<<CS10);
	digitalWrite(0xff);
	TCNT1H = 0x48;
	TCNT1L = 0xE5;
}

void iniciarTimerT0(){
	TIMSK0 = (1<<TOIE0);
	TCCR0A = (1<<WGM01);
	TCCR0B= (1<<CS02)|(1<<CS00);
	TCNT0 = 0x64;
}

void iniciarPWM(){
	TCCR0A = (1<<WGM00)|(1<<COM0A1);
	TCCR0B= (1<<CS01)|(1<<CS00);
	OCR0A = 0x20;
}

ISR(TIMER1_OVF_vect){
	TIMSK0 = 0;
	digitalWrite(0x00);
	if(estado == 1){
		estado=2;
		contador=0;
		TCNT1H = 0x48;
		TCNT1L = 0xE5;
		iniciarTimerT0();
		}else if(estado == 2){
		estado = 1;
		TCNT1H = 0x48;
		TCNT1L = 0xE5;
		digitalWrite(0xFF);
		}else if(estado == 3){
		estado = 1;
		TCNT1H = 0x48;
		TCNT1L = 0xE5;
	}
}

ISR(TIMER0_OVF_vect){
	contador++;
	digitalWrite(contador);
	TCNT0 = 0x64;
}


ISR(PCINT0_vect){
	TIMSK0 = 0;
	if(PINB &(1<<PINB3)){
		estado = 3;
		TCNT1H = 0x48;
		TCNT1L = 0xE5;
		iniciarPWM();
		}else if(PINB &(1<<PINB4)){
		estado = 3;
		TCNT1H = 0x48;
		TCNT1L = 0xE5;
		iniciarPWM();
	}
}

ISR(INT0_vect){
	TIMSK0 = 0;
	estado = 3;
	TCNT1H = 0x48;
	TCNT1L = 0xE5;
	iniciarPWM();
}

int main(void)
{
	cli();
	//initLeds();
	DDRB |= (1<<PB0)+(1<<PB1)+(1<<PB2);
	DDRC |= (1<<PC3)+(1<<PC4);
	DDRD |= (1<<PD4)+(1<<PD5)+(1<<PD7)+(1<<PD6);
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
	iniciarTimerT1();
	sei();
	
	/* Replace with your application code */
	while (1)
	{
	}
}

