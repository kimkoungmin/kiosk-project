/*
*********************************************************************************************************
*                                              EXAMPLE CODE
*
*                          (c) Copyright 2003-2007; Micrium, Inc.; Weston, FL
*
*               All rights reserved.  Protected by international copyright laws.
*               Knowledge of the source code may NOT be used to develop a similar product.
*               Please help us continue to provide the Embedded community with the finest
*               software available.  Your honesty is greatly appreciated.
*********************************************************************************************************
*/

/*
*********************************************************************************************************
*
*                                            EXAMPLE CODE
*
*                                     ST Microelectronics STM32
*                                              with the
*                                   IAR STM32-SK Evaluation Board
*
* Filename      : app_Ex09_EventFlags.c
* Version       : V1.10
* Programmer(s) : Joonik Son
*********************************************************************************************************
*/

/*
*********************************************************************************************************
*                                             INCLUDE FILES
*********************************************************************************************************
*/

#include <includes.h>

/*
*********************************************************************************************************
*                                             DEFINES
*********************************************************************************************************
*/

#define	ENGINE_OIL_PRES_OK	0x01
#define	ENGINE_OIL_TEMP_OK	0x02
#define	ENGINE_START		0x04


#define  	TASK_STK_SIZE		OS_TASK_DEF_STK_SIZE     /* Size of each task's stacks (# of bytes)          */
#define  	N_TASKS       		10				     /* Number of identical tasks                        */
#define	TASK_START_ID      	0                	     /* Application tasks   		                      */
#define	TASK_CLK_ID         1
#define	TASK_1_ID           2
#define	TASK_2_ID           3
#define	TASK_3_ID           4
#define	TASK_4_ID           5
#define	TASK_5_ID           6

#define	TASK_START_PRIO    10			// Application tasks priorities
#define	TASK_CLK_PRIO      11
#define	TASK_1_PRIO        12
#define	TASK_2_PRIO        13
#define	TASK_3_PRIO        14
#define	TASK_4_PRIO        15
#define	TASK_5_PRIO        16

/*
*********************************************************************************************************
*                                             DATA TYPES
*********************************************************************************************************
*/

typedef struct {
    char    TaskName[30];
    INT16U  TaskCtr;
    INT16U  TaskExecTime;
    INT32U  TaskTotExecTime;
} TASK_USER_DATA;

/*
**************************************************************************************************************
*                                               VARIABLES
**************************************************************************************************************
*/
OS_EVENT		*DispSem; 
OS_FLAG_GRP	*EngineStatus;

OS_STK	TaskStartStk[TASK_STK_SIZE];			// Startup    task stack
OS_STK	Task1Stk[TASK_STK_SIZE];				// Task #1    task stack
OS_STK	Task2Stk[TASK_STK_SIZE];				// Task #2    task stack
OS_STK	Task3Stk[TASK_STK_SIZE];				// Task #3    task stack

/*
**************************************************************************************************************
* 									FUNCTION PROTOTYPES
**************************************************************************************************************
*/
void  TaskStart(void *data);					// Function prototypes of Startup task        
void  Task1(void *data);						// Function prototypes of task1
void  Task2(void *data);						// Function prototypes of task2
void  Task3(void *data);						// Function prototypes of task3

void	Delay(void);

/*
**************************************************************************************************************
*                                                MAIN
**************************************************************************************************************
*/
int main(void)
{

	INT8U  os_err  = 0;
     
	os_err = os_err;
     
	BSP_Init();
	
	// LCD 
     DelayMS(300);
	GLCD_init();
	GLCD_clear();	
	
     
     LCD_initialize();
                                //0123456789012345
     LCD_string(0x80, (uint8_t *)"STM32-RTOS V.10 ");
     LCD_string(0xC0, (uint8_t *)"Ex09_EventFlags ");
	
	OSInit();
	
     os_err = OSTaskCreate(TaskStart, (void *)0, (void *)&TaskStartStk[TASK_STK_SIZE - 1], 0);
               
    	OSStart();                                      /* Start multitasking                               */
    
   	return 0;            
}

/*
**************************************************************************************************************
*                                              STARTUP TASK
**************************************************************************************************************
*/

void TaskStart (void *pdata)
{
	INT8U  err;
     
     OS_CPU_SR cpu_sr;

    	pdata = pdata;                                    /* Prevent compiler warning                         */

     OS_ENTER_CRITICAL();
     SysTick_Configuration();      // 1ms systick
     OS_EXIT_CRITICAL();
     
     OSStatInit();		// Initialize uC/OS-II's statistics    
     
     DispSem = OSSemCreate(1);

	EngineStatus = OSFlagCreate(0x00, &err);
       
    	OSTaskCreate(Task1, (void *)0, (void *)&Task1Stk[TASK_STK_SIZE - 1], 10);
    	OSTaskCreate(Task2, (void *)0, (void *)&Task2Stk[TASK_STK_SIZE - 1], 15);
    	OSTaskCreate(Task3, (void *)0, (void *)&Task3Stk[TASK_STK_SIZE - 1], 20);

    	for (;;) {           
                   
     	OSCtxSwCtr = 0;
        	OSTimeDlyHMSM(0, 0, 1, 0);                      //* Wait one second                                  
    	}
}

/*
**************************************************************************************************************
*                                             TASKS
**************************************************************************************************************
*/

void Task1 (void *pdata)			// task #1
{
	INT8U err;
	
	pdata = pdata;
    	for (;;) {
		
          // Toggle s/w-1 
		if(GPIO_ReadInputDataBit(GPIOC, GPIO_Pin_6) == 0) {
               OSFlagPost(EngineStatus, ENGINE_OIL_PRES_OK + ENGINE_OIL_TEMP_OK, OS_FLAG_SET, &err); 
          }
          
		OSTimeDlyHMSM(0, 0, 0, 100);
    	}
}      

void Task2 (void *pdata)			// task #2
{
    	INT8U err;
	OS_FLAGS	value;
	int TimeOut_count = 0;

	pdata = pdata;
    	for (;;) {

        	value = OSFlagPend(EngineStatus,
					    ENGINE_OIL_PRES_OK + ENGINE_OIL_TEMP_OK,
					    OS_FLAG_WAIT_SET_ALL + OS_FLAG_CONSUME,
					    10,
					    &err);
		switch(err) {
			case OS_NO_ERR:
				OSSemPend(DispSem, 0, &err);
				
				GLCD_xy(0,0); printf("ENGINE_OIL_PRES_OK");
				GLCD_xy(1,0); printf("ENGINE_OIL_TEMP_OK");
								
				OSSemPost(DispSem); 
				break;

			case OS_TIMEOUT:
				OSSemPend(DispSem, 0, &err);
				
				GLCD_xy(0,0); printf("                  ");
				GLCD_xy(1,0); printf("                  ");
				GLCD_xy(3,0); printf("TimeOut Count = %4d",TimeOut_count++);

				OSSemPost(DispSem); 
				break;
		}
				
		OSTimeDlyHMSM(0, 0, 1, 0);
						
    	}
}

void Task3 (void *pdata)
{

	pdata = pdata;
    	for (;;) {

        	LED_TOGGLE(2);
          
        	OSTimeDlyHMSM(0, 0, 0, 500);
    	}
}                





/**
  * @brief  Delay
  * @param  None
  * @retval None
  */
void Delay(void)
{
  uint16_t nTime = 0x0000;

  for(nTime = 0; nTime <0x0FFF; nTime++)
  {
  }
}


#ifdef  USE_FULL_ASSERT

/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t* file, uint32_t line)
{ 
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */

  /* Infinite loop */
  while (1)
  {
  }
}

#endif

/**
  * @}
  */ 

/**
  * @}
  */ 

/******************* (C) COPYRIGHT 2011 STMicroelectronics *****END OF FILE****/
