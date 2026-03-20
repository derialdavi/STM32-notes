/*
 * stm32f407xx.h
 *
 *  Created on: Feb 20, 2026
 *      Author: Davide
 */

#ifndef INC_STM32F407XX_H_
#define INC_STM32F407XX_H_

#include <stdint.h>

/******************* MEMORY REGIONS *******************/
#define FLASH_BASEADDR 			0x08000000U
#define SRAM1_BASEADDR 			0x20000000U
#define SRAM2_BASEADDR 			0x20001C00U
#define ROM_BASEADDR   			0x1FFF0000U
/******************************************************/

/**************** PERIPHERAL ADDRESSES ****************/
#define PERIPHERAL_BASEADDR		0x40000000U
#define APB1_BASEADDR			PERIPHERAL_BASEADDR
#define APB2_BASEADDR 			0x40010000U
#define AHB1_BASEADDR			0x40020000U
#define AHB2_BASEADDR			0x50000000U
#define AHB3_BASEADDR			0xA0000000U

#define GPIOA_BASEADDR			AHB1_BASEADDR
#define GPIOB_BASEADDR			(AHB1_BASEADDR + 0X0400U)
#define GPIOC_BASEADDR			(AHB1_BASEADDR + 0X0800U)
#define GPIOD_BASEADDR			(AHB1_BASEADDR + 0X0C00U)
#define GPIOE_BASEADDR			(AHB1_BASEADDR + 0X1000U)
#define GPIOF_BASEADDR			(AHB1_BASEADDR + 0X1400U)
#define GPIOG_BASEADDR			(AHB1_BASEADDR + 0X1800U)
#define GPIOH_BASEADDR			(AHB1_BASEADDR + 0X1C00U)
#define GPIOI_BASEADDR			(AHB1_BASEADDR + 0X2000U)

#define RCC_BASEADDR			(AHB1_BASEADDR + 0x3800U)

#define EXTI_BASEADDR			(APB2_BASEADDR + 0x3C00U)
#define SYSCFG_BASEADDR			(APB2_BASEADDR + 0x3800U)
/******************************************************/


/******************* NVIC PROCESSOR REGISTER *******************/
#define NVIC_ISER0 				((volatile uint32_t*)0xE000E100U)
#define NVIC_ISER1 				((volatile uint32_t*)0xE000E104U)
#define NVIC_ISER2 				((volatile uint32_t*)0xE000E108U)
#define NVIC_ISER3 				((volatile uint32_t*)0xE000E10CU)

#define NVIC_ICER0				((volatile uint32_t*)0xE000E180U)
#define NVIC_ICER1				((volatile uint32_t*)0xE000E184U)
#define NVIC_ICER2				((volatile uint32_t*)0xE000E188U)
#define NVIC_ICER3				((volatile uint32_t*)0xE000E18CU)

#define NVIC_IPR_BASEADDR		((volatile uint32_t*)0xE000E400U)

#define NO_PR_BITS_IMPLEMENTED	4

#define IRQ_NO_EXTI0			6
#define IRQ_NO_EXTI1			7
#define IRQ_NO_EXTI2			8
#define IRQ_NO_EXTI3			9
#define IRQ_NO_EXTI4			10
#define IRQ_NO_EXTI9_5			23
#define IRQ_NO_EXTI15_10		40
/***************************************************************/



/****** PERIPHERAL REGISTER STRUCTURE DEFINITIONS *****/
typedef struct
{
	volatile uint32_t MODER;			/* GPIO port mode register 															*/
	volatile uint32_t OTYPER;			/* GPIO port output type register 													*/
	volatile uint32_t OSPEEDR;			/* GPIO port output speed register 													*/
	volatile uint32_t PUPDR;			/* GPIO port pull-up/pull-down register 											*/
	volatile uint32_t IDR;				/* GPIO port input data register 													*/
	volatile uint32_t ODR;				/* GPIO port output data register 													*/
	volatile uint32_t BSRR;				/* GPIO port bit set/reset register 												*/
	volatile uint32_t LCKR;				/* GPIO port configuration lock register 											*/
	volatile uint32_t AFR[2];			/* GPIO port configuration lock register, [0] is low register, [1] is high register */
} GPIO_regs_t;
#define GPIOA 					((GPIO_regs_t*)GPIOA_BASEADDR)
#define GPIOB 					((GPIO_regs_t*)GPIOB_BASEADDR)
#define GPIOC 					((GPIO_regs_t*)GPIOC_BASEADDR)
#define GPIOD 					((GPIO_regs_t*)GPIOD_BASEADDR)
#define GPIOE 					((GPIO_regs_t*)GPIOE_BASEADDR)
#define GPIOF 					((GPIO_regs_t*)GPIOF_BASEADDR)
#define GPIOG 					((GPIO_regs_t*)GPIOG_BASEADDR)
#define GPIOH 					((GPIO_regs_t*)GPIOH_BASEADDR)
#define GPIOI 					((GPIO_regs_t*)GPIOI_BASEADDR)



typedef struct
{
	volatile uint32_t CR;
	volatile uint32_t PLLCFGR;
	volatile uint32_t CFGR;
	volatile uint32_t CIR;
	volatile uint32_t AHB1RSTR;
	volatile uint32_t AHB2RSTR;
	volatile uint32_t AHB3RSTR;
	uint32_t RESERVED0;
	volatile uint32_t APB1RSTR;
	volatile uint32_t APB2RSTR;
	uint32_t RESERVED1[2];
	volatile uint32_t AHB1ENR;
	volatile uint32_t AHB2ENR;
	volatile uint32_t AHB3ENR;
	uint32_t RESERVED2;
	volatile uint32_t APB1ENR;
	volatile uint32_t APB2ENR;
	uint32_t RESERVED3[2];
	volatile uint32_t AHB1LPENR;
	volatile uint32_t AHB2LPENR;
	volatile uint32_t AHB3LPENR;
	uint32_t RESERVED4;
	volatile uint32_t APB1LPENR;
	volatile uint32_t APB2LPENR;
	uint32_t RESERVED5[2];
	volatile uint32_t BDRC;
	volatile uint32_t CSR;
	uint32_t RESERVED6[2];
	volatile uint32_t SSCGR;
	volatile uint32_t PLLI2SCFGR;
} RCC_regs_t;
#define RCC						((RCC_regs_t*)RCC_BASEADDR)



typedef struct
{
	volatile uint32_t IMR;
	volatile uint32_t EMR;
	volatile uint32_t RTSR;
	volatile uint32_t FTSR;
	volatile uint32_t SWIER;
	volatile uint32_t PR;
} EXTI_regs_t;
#define EXTI 					((EXTI_regs_t*)EXTI_BASEADDR)



typedef struct
{
	volatile uint32_t MEMRMP;
	volatile uint32_t PMC;
	volatile uint32_t EXTICR[4];
	volatile uint32_t CMPCR;
} SYSCFG_regs_t;
#define SYSCFG 					((SYSCFG_regs_t*)SYSCFG_BASEADDR)

/******************************************************/

/*************** UTILITIES ***************/

/*****************************************/

#include "stm32f407xx_gpio.h"

#endif /* INC_STM32F407XX_H_ */
