#include "usart.h"
#include "ring_buffer.h"

static int index = 0;
static uint16_t usart_buffer_size = 1024;
static uint8_t *usart_buffer = NULL;

USART_TypeDef* usart_get_handle(usart_instance_t instance) {
	switch(instance) {
	case USART_INSTANCE_2:
		return USART2;
	}
}

void usart_init(usart_instance_t instance)  {
	switch(instance) {
	case USART_INSTANCE_2:
		RCC->APB1ENR |= RCC_APB1ENR_USART2EN;
		RCC->AHB1ENR |= (RCC_AHB1ENR_GPIOAEN);
		GPIOA->MODER &= ~(GPIO_MODER_MODER2);
		GPIOA->MODER |= (GPIO_MODER_MODER2_1);
		GPIOA->AFR[0] &= ~(GPIO_AFRL_AFSEL2);
		GPIOA->AFR[0] |= (GPIO_AFRL_AFSEL2_0 | GPIO_AFRL_AFSEL2_1 | GPIO_AFRL_AFSEL2_2);
		break;
	}
}

void usart_set_config(struct usart_logger_config *logger_config, USART_TypeDef* instance) {
	instance->CR1 &= ~(USART_CR1_M);
	instance->CR1 |= (logger_config->word_size << 12);
	instance->CR2 &= ~(USART_CR2_STOP);
	instance->CR2 |= ((logger_config->stop_bits << 12) & USART_CR2_STOP);

	// now usart div compute starts
	uint32_t baud = logger_config->baud_rate;

	uint32_t div16 = (USART_CLOCK + (baud / 2U)) / baud;

	uint32_t mantissa = div16 >> 4;
	uint32_t fraction = div16 & 0xFU;

	instance->CR1 &= ~USART_CR1_OVER8;
	instance->BRR = (mantissa << 4) | fraction;
}

void usart_transmit_data_blocking(USART_TypeDef* instance, uint8_t *buffer, uint16_t buffer_size) {
	index = 0;
	instance->CR1 |= (USART_CR1_UE);
	instance->CR1 |= (USART_CR1_TE);
	usart_buffer_size = buffer_size;
	usart_buffer = buffer;
	while(index < usart_buffer_size) {
		instance->DR = *(usart_buffer + index);
		while(!(instance->SR & USART_SR_TXE));
		index++;
	}
	while(!(instance->SR & USART_SR_TC));
}

void usart_transmit_data_non_blocking(USART_TypeDef* instance, uint8_t *buffer, uint16_t buffer_size) {
	index = 0;
	instance->CR1 |= (USART_CR1_UE);
	instance->CR1 |= (USART_CR1_TE);
	usart_buffer_size = buffer_size;
	usart_buffer = buffer;
	NVIC_EnableIRQ(USART2_IRQn);
	instance->DR = *(usart_buffer + index);
	index++;
	instance->CR1 |= (USART_CR1_TXEIE);
}

void usart_logger_transmit_data(USART_TypeDef* instance) {
	instance->CR1 |= (USART_CR1_UE);
	instance->CR1 |= (USART_CR1_TE);
	NVIC_EnableIRQ(USART2_IRQn);
	instance->CR1 |= (USART_CR1_TXEIE);
}

void USART2_IRQHandler(void) {
	if ((USART2->CR1 & USART_CR1_TXEIE) && (USART2->SR & USART_SR_TXE)) {
		char data = 0;
		read_data_status_t status = read_data(&data);
		if (status != READ_SUCCESS) { // all bytes completed
			USART2->CR1 &= ~(USART_CR1_TXEIE);
			USART2->CR1 |= (USART_CR1_TCIE);
		}
		else {
			USART2->DR = data;
		}
	}
	if ((USART2->SR & USART_SR_TC) && (USART2->CR1 & USART_CR1_TCIE)) {
		USART2->CR1 &= ~(USART_CR1_TCIE);
		USART2->CR1 &= ~(USART_CR1_TE);
	}
}
