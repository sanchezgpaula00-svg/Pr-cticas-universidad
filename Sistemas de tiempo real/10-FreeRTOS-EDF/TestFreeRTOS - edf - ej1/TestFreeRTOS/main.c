/*
 * TestFreeRTOS.c
 *
 * Created: 01/07/2018 12:18:47
 * Author : Cipri
 */ 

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


#define min_TASK_PRIORITY   (tskIDLE_PRIORITY)
#define max_TASK_PRIORITY   (tskIDLE_PRIORITY+3)
#define time2save 10000 // data size to be stored in external memory before sending it via rs232
/******************************************************************************
 * Private function prototypes.
 ******************************************************************************/
#define num_tasks 3
static void T1_func(void* pvParameters);
static void T2_func(void* pvParameters);
static void T3_func(void* pvParameters);
static void T4_func(void* pvParameters);

TaskHandle_t * tasklist[3];

TickType_t taskPeriod[]={600, 400, 800};
unsigned int computationTime[]={100,200,500};
unsigned char edfPeriod=50;


/////////////////////////
// TRACE FUNCTION
/////////////////////////
uint16_t  ev[4];
unsigned mem_pointer=0;
unsigned char trama[16];
void InitHw();
void my_trace(uint16_t tick, char tag,char userdata,char resource_id);
void consumeCPU(unsigned char task_id, unsigned short ms);

int main(void)
 {
	 // Initialize HW
	InitHw();
TaskHandle_t t1,t2,t3;	

	  xTaskCreate
	  (	 T1_func,	 (char*)"T1",	 configMINIMAL_STACK_SIZE,	 NULL,	 min_TASK_PRIORITY,&t1);
	  
	  xTaskCreate
	  (
	  T2_func, (char*)"T2", configMINIMAL_STACK_SIZE,        NULL,        min_TASK_PRIORITY,&t2);
	
	 xTaskCreate
	  (
	  T3_func, (char*)"T3", configMINIMAL_STACK_SIZE,        NULL,        min_TASK_PRIORITY,&t3);

	xTaskCreate
	(
	T4_func, (char*)"T4", configMINIMAL_STACK_SIZE,        NULL,        max_TASK_PRIORITY,NULL);

	  tasklist[0]=t1;
	  tasklist[1]=t2;
	  tasklist[2]=t3;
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
		consumeCPU(3,computationTime[2]);
		vTaskDelayUntil( &xLastWakeTime, taskPeriod[2] );
	}
	
}
/////////////////////Private stuff
///////
void InitHw()
{
	cli();
	SRAMinitiate();
	DigitalInit();
	RS232_Init(NULL,16,'\r');
	sei();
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

//////Tasks dealing with EDF. DO Not touch
//////Yep, it nos efficient, but it works for a few tasks.
static void T4_func(void* pvParameters)
{
	TickType_t xLastWakeTime;
	TickType_t min;
	TickType_t t;
	TickType_t aux[3];
	TickType_t temp;
	TickType_t now;

	
	unsigned char temp_order;
	
	// Initialise the xLastWakeTime variable with the current time.
	xLastWakeTime = 0;
	vTaskSetApplicationTaskTag( NULL, ( void * ) 4 );

	for( ; ;)
	{
		now= xTaskGetTickCount();
		
		unsigned char pos=0;
		min=0xFFFF;
		//reset priorities and compute the current deadline for each task.
		for (unsigned char k=0;k<num_tasks;k++)
		{
			
			vTaskPrioritySet(tasklist[k],min_TASK_PRIORITY);
			t=(int)((double)now/(double)taskPeriod[k])+1;
			aux[k]=(t*taskPeriod[k])-now;
		}
		
		//sorting deadlines
		unsigned char order[3]={0,1,2};
		for (unsigned char i=0;i<num_tasks-1;i++)
		{
			for (unsigned char j=0;j<num_tasks-1-i;j++)
			{
				if (aux[j]>aux[j+1])
				{
					temp=aux[j+1];
					aux[j+1]=aux[j];
					aux[j]=temp;
					
					temp_order=order[j+1];
					order[j+1]=order[j];
					order[j]=temp_order;
				}
			}
		}
		
		//assigining priorities in the same order...
		
		for (unsigned char k=0;k<num_tasks;k++)
		{
			
			vTaskPrioritySet(tasklist[order[k]],max_TASK_PRIORITY-k-1);
			
		}
		
		vTaskDelayUntil( &xLastWakeTime, edfPeriod);
	}//for;;



}

