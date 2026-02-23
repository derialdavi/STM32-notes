/*
 * stm32f407xx_gpio.h
 *
 *  Created on: Feb 23, 2026
 *      Author: Davide
 */

#ifndef INC_STM32F407XX_GPIO_H_
#define INC_STM32F407XX_GPIO_H_

#include "stm32f407xx.h"


/****** ENUM DEFINITIONS ******/
typedef enum
{
	INPUT,
	OUTPUT,
	ALTERNATE,
	ANALOG
} GPIO_mode;

typedef enum
{
	PUSHPULL,
	OPENDRAIN
} GPIO_out_type;

typedef enum
{
	LOW,
	MEDIUM,
	HIGH,
	VERYHIGH
} GPIO_out_speed;

typedef enum
{
	NOPUPD,
	PULLUP,
	PULLDOWN
} GPIO_pupd;
/******************************/

typedef struct
{
	uint8_t        pin_number:4;
	GPIO_mode      pin_mode:2;
	GPIO_out_type  pin_out_type:2;
	GPIO_out_speed pin_speed:4;
	GPIO_pupd      pin_pupd_cfg:4;
	uint8_t        pin_alt_func_mode:4;
} GPIO_pin_cfg_t;

typedef struct
{
	GPIO_regs_t    *GPIO_port;
	GPIO_pin_cfg_t *pin_cfg;
} GPIO_handle_t;

void GPIO_pclk_en(GPIO_regs_t *GPIO_port);
void GPIO_pclk_di(GPIO_regs_t *GPIO_port);

void GPIO_init(GPIO_regs_t *GPIO_port, GPIO_pin_cfg_t* pin_cfg);
void GPIO_deinit(GPIO_regs_t *GPIO_port);

uint8_t GPIO_read_pin(GPIO_regs_t *GPIO_port, uint8_t pin_number);
uint16_t GPIO_read_port(GPIO_regs_t *GPIO_port);
void GPIO_write_pin(GPIO_regs_t *GPIO_port, uint8_t pin_number, uint8_t value);
void GPIO_toggle_pin(GPIO_regs_t *GPIO_port, uint8_t pin_number);

#endif /* INC_STM32F407XX_GPIO_H_ */
