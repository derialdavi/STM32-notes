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
	GPIO_port->MODER &= ~(0x3 << (pin_cfg->pin_number * 2));
	GPIO_port->MODER |= (pin_cfg->pin_mode << (pin_cfg->pin_number * 2));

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
