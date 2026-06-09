
// Includes by AVR
#include <avr/io.h>
#include <avr/interrupt.h>
// Includes by FreeRTOS
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
//Includes by AEB
#include "sram.h"
#include "digital.h"


#define time2save 20000 // data size to be stored in external memory before sending it via rs232
/******************************************************************************
 * Private function prototypes.
 ******************************************************************************/
void consumeCPU(unsigned char task_id, unsigned short ms);
void my_trace(uint16_t tick, char tag,char userdata,char resource_id);
void InitHw(); 
 /////////Tasks prototypes
 
static void T1_func(void* pvParameters);
static void T2_func(void* pvParameters);
static void T3_func(void* pvParameters);

 
 #define num_tasks 3
 TickType_t taskPeriod[]={450,500,550};
 unsigned int computationTime[]={100,300,150};
 unsigned char taskPrio[]={3,2,1};


uint16_t  ev[4];
unsigned mem_pointer=0;
unsigned char trama[16];

////// Shared resource
SemaphoreHandle_t xSemaphore = NULL;


int main(void)
 {
	 InitHw();

	  xTaskCreate
	  (	 T1_func,	 (char*)"T1",	 configMINIMAL_STACK_SIZE,	 NULL,	 tskIDLE_PRIORITY+taskPrio[0],	 NULL);	
	  
	  xTaskCreate
	  (
	  T2_func, (char*)"T2", configMINIMAL_STACK_SIZE,        NULL,        tskIDLE_PRIORITY+taskPrio[1],        NULL);
	
	  xTaskCreate
	  (
	  T3_func, (char*)"T3", configMINIMAL_STACK_SIZE,        NULL,        tskIDLE_PRIORITY+taskPrio[2],        NULL);


	//Creation and setup of the binary semaphore.
	  xSemaphore = xSemaphoreCreateBinary();
	  xSemaphoreGive(xSemaphore);
	  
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
		consumeCPU(1,10);
		//xSemaphore is just a pointer; I use an id to identify different shared resources
		//this id is managed by YOU and only is used to report in my_trace function
		if( xSemaphore != NULL )
		{
			my_trace(xTaskGetTickCount(),1,3,0);//userdata=3 eagering for the resource
			if( xSemaphoreTake( xSemaphore, portMAX_DELAY))
			{
				my_trace(xTaskGetTickCount(),1,1,0);//userdata=1 when taking the resource
				consumeCPU(0,90);
				my_trace(xTaskGetTickCount(),1,2,0);//userdata=2 when releasing the resource
				xSemaphoreGive( xSemaphore );
				
			}
			
		}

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
		consumeCPU(2,computationTime[1]); //models the computation time of the task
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
		consumeCPU(3,10);
		if( xSemaphore != NULL )
		{
			my_trace(xTaskGetTickCount(),3,3,0);//userdata=3 eagering for the resource
			if( xSemaphoreTake( xSemaphore, portMAX_DELAY))
			{
				my_trace(xTaskGetTickCount(),3,1,0);//userdata=1 when taking the resource
				consumeCPU(0,90);
				my_trace(xTaskGetTickCount(),3,2,0);//userdata=2 when taking the resource
				xSemaphoreGive( xSemaphore );
			
			}
			
		}

				vTaskDelayUntil( &xLastWakeTime, taskPeriod[2] );
	}
	
}



//userdata=1 when taking the resource
//userdata=2 when releasing the resource
//userdata=3 eagering for the resource
void my_trace(uint16_t tick, char tag,char userdata,char resource_id)
{
	if (tag!=0)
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
}

/*
	Emulates CPU consumption. Parameters are the task to be occupying the CPU and the time in ms.
	If task id==0 no trace will be recorded in memory

*/
void consumeCPU(unsigned char task_id, unsigned short ms)
{
	TickType_t current_load=0;
	TickType_t last_tick=0;
	last_tick=xTaskGetTickCount();
	TickType_t tick;
	
	if (task_id!=0 && current_load==0)
		{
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

void InitHw()
{
	// Initialize HW
	cli();
	SRAMinitiate();
	DigitalInit();
	RS232_Init(NULL,16,'\r');
	
	sei();
}

void vApplicationIdleHook( void )
{
	
}
void vApplicationTickHook( void )
{
	
}
