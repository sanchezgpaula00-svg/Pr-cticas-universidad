/*
 * parking.c
 *
 * Created: 12/05/2022 10:51:43
 * Author : Paula
 */ 

#include <avr/io.h>
#include <avr/interrupt.h>

#define ABIERTO 4750
#define CERRADO 4500


int volatile contador_coches=0;
int volatile estado = 1;
int volatile adc = 0xFB;
int volatile parp = 0;
int volatile bA_B = 0;
int volatile  bC = 0;


//Empezamos configurando los puertos de los leds


//Como dice el enunciado, los leds 2,3 y 4 son los que van a actuar como contador en binario 
// NOTA: No puede haber más de 7 coches en el interior

void digitalWrite_contadorBinario(unsigned char data){
	PORTB |= (0b00000001 & data);//led2
	PORTD |= (0b0000010 & data)<<6;//led3
	PORTD |= (0b00000100 & data)<<2;//led4
}

//El led0 actua como la luz de parpadeo de la barrera
void digitalWrite_parpadeo(unsigned char data){
	PORTB |= (0b00000001 & data)<<2;//led0
}


//Continuamos configurando el ADC, los timers y las interrupciones

//Inicializamos el ADC
void initADC(){
	ADMUX = (1 << REFS0)+(1<<ADLAR);
	ADCSRA = (1<<ADEN)+(1<<ADPS2)+(1<<ADIE)+(1<<ADSC);
}

//Este timer controla la luz parpadeante de la barrera
ISR(TIMER0_OVF_vect){
	parp++;
	if(parp == 1){
		digitalWrite_parpadeo(1);
		}else if(parp == 2){
		digitalWrite_parpadeo(0);
		parp = 0;
	}
	TCNT0 = adc;
}

//Esta funcion es algo mas compleja. Controla la entrada y salida de coches del parking
//El boton B se usa para la salida de los coches, entonces si se pulsa y el numero de coches es mayor que 0, un coche sale.
//Y con el boton A ocurre lo contrario, si se pulsa es que ha entrado un coche y no puede haber mas de 7 coches.
//Ambas partes del codigo se parecen mucho, la unica diferencia es que si sale un coche se enciende el led6 y si entra se enciende el led7

ISR(PCINT0_vect){
	if(PINB &(1<<PINB3)){
		//Boton B Salida
		if(bA_B == 0 && contador_coches > 0 && estado == 1){
			bA_B++;
			PORTC |= ~(1<<7);//apago led 7 Entrada
			OCR1A = ABIERTO;
			}else if(bA_B == 1){
			PORTC |= (1<<6);//enciendo led 6 Salida
			OCR1A = CERRADO;
			TIMSK0 = 0;
			contador_coches++;
			bA_B = 0;
		}
	}else if(PINB &(1<<PINB4)){
		//Boton A Entrada
		if(bA_B == 0 && contador_coches < 7 && estado == 1){
			bA_B++;
			PORTC |= ~(1<<6);//apago led6 Salida
			OCR1A = ABIERTO;
			}else if(bA_B == 1){
			PORTC |= (1<<7);//enciendo led7 Entrada
			OCR1A = CERRADO;
			TIMSK0 = 0;
			contador_coches--;
			bA_B = 0;
		}
	}
}

//Esta funcion controla si se ha pulsado el botonC
ISR(INT0_vect){	
	TIMSK0 = 0;
	estado = 3;
	bC++;
	if(bC == 1 && bA_B == 0){
		initADC();
		}else if(bC == 2){
		ADCSRA |= ~(1<<ADIE);
		bC = 0;
		estado = 1;
	}
}
//Esta funcion controla el ADC
ISR(ADC_vect){
	ADMUX |= (5 & 0x0F);
	adc=ADCH;
	ADCSRA |= (1<<ADSC);
}

int main(void)
{
	cli();
	//Activamos los puertos de los leds
	DDRB |= (1<<2)+(1<<1)+(1<<0);
	DDRC |= (1<<7)+(1<<6);
	DDRD |= (1<<4)+(1<<3)+(1<<5);
	
	
	PCICR = (1<<PCIE0)+(1<<PCIE2);
	PCMSK0 = (1<<PCINT3)+(1<<PCINT4);
	
	//Configuracion  del boton C 
	DDRD |= ~(1<<0);
	PORTD |= (1<<0);
	EIMSK = 0x01;
	EICRA = 0x02;
	EIFR = 0x00;
			
	PORTC = (1<<6)+(1<<7);//led6 y led7
	
	sei();
	/* Replace with your application code */
	while (1)
	{
		digitalWrite_contadorBinario(contador_coches);
	}
}

