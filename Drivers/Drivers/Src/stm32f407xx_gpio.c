/*
 * stm32f407xx_gpio.c
 *
 *  Created on: Feb 23, 2026
 *      Author: Davide
 */

#include "stm32f407xx_gpio.h"

void GPIO_pclk_en(GPIO_regs_t *GPIO_port)
{
	uint8_t port_num = ((uint32_t)GPIO_port - (uint32_t)GPIOA) / 0x400U;
	RCC->AHB1ENR |= (1U << port_num);
}

void GPIO_pclk_di(GPIO_regs_t *GPIO_port)
{
	uint8_t port_num = ((uint32_t)GPIO_port - (uint32_t)GPIOA) / 0x400U;
	RCC->AHB1ENR &= ~(1U << port_num);
}

void GPIO_init(GPIO_regs_t *GPIO_port, GPIO_pin_cfg_t* pin_cfg)
{
	// pin mode
	if (pin_cfg->pin_mode <= ANALOG)
	{
		GPIO_port->MODER &= ~(0x3 << (pin_cfg->pin_number * 2));
		GPIO_port->MODER |= (pin_cfg->pin_mode << (pin_cfg->pin_number * 2));
	}
	else
	{
		// interrupt mode
		if (pin_cfg->pin_mode == FALLING_EDGE)
		{
			EXTI->FTSR |= (1u << pin_cfg->pin_number);
			EXTI->FTSR &= ~(1u << pin_cfg->pin_number);
		}
		else if (pin_cfg->pin_mode == RAISING_EDGE)
		{
			EXTI->RTSR |= (1u << pin_cfg->pin_number);
			EXTI->FTSR &= ~(1u << pin_cfg->pin_number);
		}
		else if (pin_cfg->pin_mode == FALLRISE_EDGE)
		{
			EXTI->RTSR |= (1u << pin_cfg->pin_number);
			EXTI->FTSR |= (1u << pin_cfg->pin_number);
		}

		// SYSCFG configuration
		uint8_t port_num = ((uint32_t)GPIO_port - (uint32_t)GPIOA) / 0x400U;
		uint8_t pos = pin_cfg->pin_number / SYSCFG_EXTICR_BPR;
		SYSCFG->EXTICR[pos] |= (port_num << (pos * SYSCFG_EXTICR_BPR));

		// interrupt delivery
		EXTI->IMR |= (1u << pin_cfg->pin_number);
	}

	// output type
	GPIO_port->OTYPER &= ~(1U << pin_cfg->pin_number);
	GPIO_port->OTYPER |= (pin_cfg->pin_out_type << pin_cfg->pin_number);

	// output speed
	GPIO_port->OSPEEDR &= ~(0x3 << (pin_cfg->pin_number * 2));
	GPIO_port->OSPEEDR |= (pin_cfg->pin_speed << (pin_cfg->pin_number * 2));

	// pull-up/pull-down
	GPIO_port->PUPDR &= ~(0x3 << (pin_cfg->pin_number * 2));
	GPIO_port->PUPDR |= (pin_cfg->pin_pupd_cfg << (pin_cfg->pin_number * 2));

	// alternate function
	if (pin_cfg->pin_mode == ALTERNATE)
	{
		if (pin_cfg->pin_number <= 7)
		{
			GPIO_port->AFR[0] &= ~(0xF << (pin_cfg->pin_number * 4));
			GPIO_port->AFR[0] |= (pin_cfg->pin_alt_func_mode << (pin_cfg->pin_number * 4));
		}
		else
		{
			GPIO_port->AFR[1] &= ~(0xF << (pin_cfg->pin_number * 4));
			GPIO_port->AFR[1] |= (pin_cfg->pin_alt_func_mode << ((pin_cfg->pin_number - 8) * 4));
		}
	}
}

void GPIO_deinit(GPIO_regs_t *GPIO_port)
{
	uint8_t port_num = ((uint32_t)GPIO_port - (uint32_t)GPIOA) / 0x400U;
	RCC->AHB1RSTR |= (1U << port_num);
	RCC->AHB1RSTR &= ~(1U << port_num);
}

uint8_t GPIO_read_pin(GPIO_regs_t *GPIO_port, uint8_t pin_number)
{
	return (uint8_t)((GPIO_port->IDR >> pin_number) & 0x00000001);
}

uint16_t GPIO_read_port(GPIO_regs_t *GPIO_port)
{
	return (uint16_t)(GPIO_port->IDR);
}

void GPIO_write_pin(GPIO_regs_t *GPIO_port, uint8_t pin_number, uint8_t value)
{
	GPIO_port->ODR = value == 1 ?
		GPIO_port->ODR | (1U << pin_number)
		: GPIO_port->ODR & ~(1U << pin_number);
}

void GPIO_write_port(GPIO_regs_t *GPIO_port, uint16_t value)
{
	GPIO_port->ODR = value;
}

void GPIO_toggle_pin(GPIO_regs_t *GPIO_port, uint8_t pin_number)
{
	GPIO_port->ODR ^= (1U << pin_number);
}

void GPIO_IRQInterruptConfig(uint8_t number, uint8_t mode)
{
	uint8_t reg = number / 32;
	if (mode == ENABLE)
	{
		switch (reg)
		{
		case 0:
			*NVIC_ISER0 |= (1u << number);
			break;

		case 1:
			*NVIC_ISER1 |= (1u << (number % 32));
			break;

		case 2:
			*NVIC_ISER2 |= (1u << (number % 64));
			break;
		}
	}
	else
	{
		switch (reg)
		{
		case 0:
			*NVIC_ICER0 |= (1u << number);
			break;

		case 1:
			*NVIC_ICER1 |= (1u << (number % 32));
			break;

		case 2:
			*NVIC_ICER2 |= (1u << (number % 64));
			break;
		}
	}
}

void GPIO_IRQPriorityConfig(uint8_t number, uint8_t priority)
{
	uint8_t iprx_offset = (number / 4);
	uint8_t iprx_section = (number % 4);

	uint8_t shift = (iprx_section * 8) + (8 - NO_PR_BITS_IMPLEMENTED);
	*(NVIC_IPR_BASEADDR + (iprx_offset * 4)) |= (priority << shift);
}

void GPIO_IRQHandling(uint8_t pin_num)
{
	if (EXTI->PR & (1u << pin_num))
	{
		EXTI->PR |= (1u << pin_num);
	}
}
