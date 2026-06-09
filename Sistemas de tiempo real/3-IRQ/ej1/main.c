/*
 * ej1.c
 *
 * Created: 22/04/2022 11:19:26
 * Author : VIDAS UMA.ES
 */ 


#include <avr/io.h>
#include<avr/interrupt.h>

void initADC();
void digitalWrite(unsigned char data);
ISR(ADC_vect);

int main(void)
{
	cli();
	DDRB |= (1<<PB0)+(1<<PB1)+(1<<PB2);
	DDRC |= (1<<PC3)+(1<<PC4);
	DDRD |= (1<<PD4)+(1<<PD5)+(1<<PD7);
	initADC();
	sei();
	/* Replace with your application code */
	while (1)
	{
	}
}

void initADC(){
	//Selecciono voltaje externo + Ajuste a la izquierda
	ADMUX = (1 << REFS0)+(1<<ADLAR);
	//Enciendo ADC + Divisor 16
	ADCSRA = (1<<ADEN)+(1<<ADPS2)+(1<<ADIE)+(1<<ADSC);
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

ISR(ADC_vect){
	//selecciono el canal del ADC
	ADMUX |= (5 & 0x0F);
	digitalWrite(ADCH);
	//continuo con la conversion
	ADCSRA |= (1<<ADSC);
	
}

