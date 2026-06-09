

#include <avr/io.h>
#include <avr/interrupt.h>

#include "FreeRTOS.h"
#include "task.h"
#include "sram.h"
#include "digital.h"

  
 /******************************************************************************
 * Private macro definitions.
 ******************************************************************************/

#define time2save 20000 // data size to be stored in external memory before sending it via rs232
/******************************************************************************
 * Private function prototypes.
 ******************************************************************************/
 #define num_tasks 5
 // Tasks periods for each task
 TickType_t taskPeriod[]={1600,1600 ,1200, 1200, 1200};
 
 //computation times for each task
 unsigned int computationTime[]={300,300,250, 250, 200};
	 
//priorities for each task, the highest the more priority. Starting from 1.
 unsigned char taskPrio[]={1,2,3, 4, 5};
  
//prototypes for every task:
static void T1_func(void* pvParameters);//p1.1
static void T2_func(void* pvParameters);//p1.2
static void T3_func(void* pvParameters);//p2.1
static void T4_func(void* pvParameters);//p2.2
static void T5_func(void* pvParameters);//p3

//***** TRACE FUNCTIONALITY. DO NOT TOUCH*******//
uint16_t  ev[4];
unsigned mem_pointer=0;
unsigned char trama[16];

void my_trace(uint16_t tick, char tag,char userdata,char resource_id);
void consumeCPU(unsigned char task_id, unsigned short ms);
void InitHW();
/****************************************************/

int main(void)
 {
	//Init HW, mainly the serial communication
	InitHW();

	//Tasks creation
	xTaskCreate
	(	 T1_func,	 (char*)"T1",	 configMINIMAL_STACK_SIZE,	 NULL,	 tskIDLE_PRIORITY+taskPrio[0],	 NULL);
	xTaskCreate
	(	 T2_func,	 (char*)"T2",	 configMINIMAL_STACK_SIZE,	 NULL,	 tskIDLE_PRIORITY+taskPrio[1],	 NULL);
	xTaskCreate
	(	 T3_func,	 (char*)"T3",	 configMINIMAL_STACK_SIZE,	 NULL,	 tskIDLE_PRIORITY+taskPrio[2],	 NULL);
	xTaskCreate
	(	 T4_func,	 (char*)"T4",	 configMINIMAL_STACK_SIZE,	 NULL,	 tskIDLE_PRIORITY+taskPrio[3],	 NULL);
	xTaskCreate
	(	 T5_func,	 (char*)"T5",	 configMINIMAL_STACK_SIZE,	 NULL,	 tskIDLE_PRIORITY+taskPrio[4],	 NULL);
	// Start scheduler.
	  vTaskStartScheduler();
	
 }
 
 
 
/******************************************************************************
 * Private function definitions.
 ******************************************************************************/
 
static void T1_func(void* pvParameters)
{
	vTaskSetApplicationTaskTag( NULL, ( void * ) 1 );
	TickType_t xLastWakeTime;
	xLastWakeTime = 0;
	for ( ;; )
	{
		consumeCPU(1,computationTime[0]);
		vTaskDelayUntil( &xLastWakeTime, taskPeriod[0] );
	}
} 

static void T2_func(void* pvParameters)
{
	vTaskSetApplicationTaskTag( NULL, ( void * ) 2 );
	TickType_t xLastWakeTime;
	xLastWakeTime = 0;
	for ( ;; )
	{
		consumeCPU(2,computationTime[1]);
		vTaskDelayUntil( &xLastWakeTime, taskPeriod[1] );
	}
}

static void T3_func(void* pvParameters)
{
	vTaskSetApplicationTaskTag( NULL, ( void * ) 3 );
	TickType_t xLastWakeTime;
	xLastWakeTime = 0;
	for ( ;; )
	{
		consumeCPU(3,computationTime[2]);
		vTaskDelayUntil( &xLastWakeTime, taskPeriod[2] );
	}
}

static void T4_func(void* pvParameters)
{
	vTaskSetApplicationTaskTag( NULL, ( void * ) 4);
	TickType_t xLastWakeTime;
	xLastWakeTime = 0;
	for ( ;; )
	{
		consumeCPU(4,computationTime[3]);
		vTaskDelayUntil( &xLastWakeTime, taskPeriod[3] );
	}
}

static void T5_func(void* pvParameters)
{
	vTaskSetApplicationTaskTag( NULL, ( void * ) 5 );
	TickType_t xLastWakeTime;
	xLastWakeTime = 0;
	for ( ;; )
	{
		consumeCPU(5,computationTime[4]);
		vTaskDelayUntil( &xLastWakeTime, taskPeriod[4] );
	}
}




/****************************************
/* Private functions for tracing and simulating cpu consumption. YOU CAN SEE BUT NEVER TOUCH HERE :)
***************************************/

void my_trace(uint16_t tick, char tag,char userdata,char resource_id)
{
		DigitalWrite(tag);
		ev[0]=tick;
		ev[1]=tag;
		ev[2]=userdata;
		ev[3]=resource_id;
		SRAMwriteblock(mem_pointer,(unsigned char*)ev,8);
		mem_pointer+=8;
	
		if (mem_pointer>time2save)
		{	DigitalWrite(127);
			mem_pointer=0;
			
			sprintf(trama,"INIT TRACE\r\n");
			RS232_Send(trama,'\r');
			
			
			sprintf(trama,"%u 0 0 0\r\n",num_tasks);
			RS232_Send(trama,'\r');
			
			for (unsigned char q=0;q<num_tasks;q++)
			{
				sprintf(trama,"%u %u 0 0\r\n",q+1,computationTime[q]);
				RS232_Send(trama,'\r');
			}
			
			for (unsigned char q=0;q<num_tasks;q++)
			{
				sprintf(trama,"%u %u 0 0\r\n",q+1,taskPeriod[q]);
				RS232_Send(trama,'\r');
			}
			//read from memory and send through rs232
			while (mem_pointer<time2save)
			{
				SRAMreadblock(mem_pointer,(unsigned char*)ev,8);
				sprintf(trama,"%u %u %u %u\r\n",ev[0],ev[1],ev[2],ev[3]);
				RS232_Send(trama,'\r');
				mem_pointer+=8;
			}
			sprintf(trama,"END TRACE\r\n");
			RS232_Send(trama,'\r');
			mem_pointer=0;

		}
		
	
}


void consumeCPU(unsigned char task_id, unsigned short ms)
{
	TickType_t current_load=0;
	TickType_t last_tick=0;
	last_tick=xTaskGetTickCount();
	TickType_t tick;
	
	if (task_id!=0 && current_load==0)
	{	ev[0]=last_tick;
		ev[1]=10+task_id;
		my_trace(last_tick,task_id,10,0);
	}
	while (current_load<ms)
	{
		tick=xTaskGetTickCount();
		if (last_tick!=tick)
		{
			current_load++;
			last_tick=tick;
		}
	}
	current_load=0;
}

void InitHW()
{
	// Initialize HW
	cli();
	SRAMinitiate();
	DigitalInit();
	RS232_Init(NULL,16,'\r');

	sei();
}
