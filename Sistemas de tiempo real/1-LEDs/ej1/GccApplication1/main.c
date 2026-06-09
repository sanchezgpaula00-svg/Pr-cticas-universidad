/*
 * GccApplication1.c
 *
 * Created: 31/03/2022 10:57:07
 * Author : Paula
 */ 

#include <avr/io.h>


int main(void)
{
    /* Replace with your application code */
	
	
	 DDRB = (0x01<<2);
	 PORTB = (0x01<<2);	    
    
    while (1){
	}
	return 0;
    
}

