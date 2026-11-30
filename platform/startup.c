#include <stdint.h>
extern uint32_t _estack,_sidata,_sdata,_edata,_sbss,_ebss;
extern int main(void);
extern void OS_CPU_PendSVHandler(void),OS_CPU_SysTickHandler(void),USART1_IRQHandler(void);
void Default_Handler(void){for(;;){__asm volatile("nop");}}
void Reset_Handler(void){uint32_t *s=&_sidata,*d;for(d=&_sdata;d<&_edata;)*d++=*s++;for(d=&_sbss;d<&_ebss;)*d++=0;*(volatile uint32_t*)0xE000ED08=0x08000000;main();for(;;){}}
__attribute__((section(".isr_vector"),used))
const uintptr_t vectors[76]={
 [0]=(uintptr_t)&_estack,[1]=(uintptr_t)Reset_Handler,
 [2 ... 13]=(uintptr_t)Default_Handler,
 [14]=(uintptr_t)OS_CPU_PendSVHandler,[15]=(uintptr_t)OS_CPU_SysTickHandler,
 [16 ... 52]=(uintptr_t)Default_Handler,[53]=(uintptr_t)USART1_IRQHandler,
 [54 ... 75]=(uintptr_t)Default_Handler
};
