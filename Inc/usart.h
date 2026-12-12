#ifndef USART_H_
#define USART_H_

#include "stm32f411xe.h"
#include <stdio.h>

#define USART_CLOCK 16000000

typedef void (*usart_callback_t)(void);

typedef enum {
	USART_INSTANCE_1 = 0,
	USART_INSTANCE_2 = 1,
} usart_instance_t;


typedef enum {
	USART_DATA_BITS_8 = 0,
	USART_DATA_BITS_9 = 1,
} usart_word_size_t;

typedef enum {
	USART_STOP_BITS_1 = 0,
	USART_STOP_BITS_1_5 = 1,
	USART_STOP_BITS_2 = 2,
} usart_stop_bits_t;

typedef enum {
	BAUD_RATE_300 = 300,
	BAUD_RATE_9600 = 9600,
	BAUD_RATE_115200 = 115200,
} usart_baud_rate_t;

struct usart_config {
	usart_word_size_t word_size;
	usart_stop_bits_t stop_bits;
	usart_baud_rate_t baud_rate;
};

struct usart_instance_info {
	uint8_t* tx_buf;
	uint16_t tx_len;
	uint16_t tx_index;
};

void usart_init(usart_instance_t instance);
USART_TypeDef* usart_get_handle(usart_instance_t instance);
void usart_set_config(struct usart_config *config, USART_TypeDef* instance);
void usart_register_callback(usart_instance_t instance, usart_callback_t application_callback);
void usart_transmit_data_blocking(USART_TypeDef* instance, usart_instance_t instance_num, uint8_t *buffer, uint16_t buffer_size);
void usart_transmit_data_non_blocking(USART_TypeDef* instance, usart_instance_t instance_num, uint8_t *buffer, uint16_t buffer_size);
void usart_logger_transmit_data(USART_TypeDef* instance);

#endif /* USART_H_ */
