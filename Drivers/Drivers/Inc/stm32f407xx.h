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
#define GPIOJ_BASEADDR			(AHB1_BASEADDR + 0X2400U)
#define GPIOK_BASEADDR			(AHB1_BASEADDR + 0X2800U)
/******************************************************/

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
#define GPIOJ 					((GPIO_regs_t*)GPIOJ_BASEADDR)
#define GPIOK 					((GPIO_regs_t*)GPIOK_BASEADDR)
/******************************************************/

#endif /* INC_STM32F407XX_H_ */
