/*
 * led2.c
 *
 * Created: 31/03/2022 11:04:24
 * Author : Paula
 */ 

#include <avr/io.h>


int main(void)
{
    /* Replace with your application code */
	
	 DDRD = (0x01<<7);
	 PORTD = (0x01<<7);
	 
	 while (1){
	 }
	 return 0;
    while (1) 
    {
    }
}

