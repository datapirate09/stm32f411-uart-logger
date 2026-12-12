#include "usart.h"
#include "ring_buffer.h"

static struct usart_instance_info all_instance_info[2]; // 2 instances
static void (*all_instances_callbacks[2])(void);

USART_TypeDef* usart_get_handle(usart_instance_t instance) {
	switch(instance) {
	case USART_INSTANCE_1:
		return USART1;
	case USART_INSTANCE_2:
		return USART2;
	default:
		return NULL;
	}
}

void usart_init(usart_instance_t instance)  {
	switch(instance) {
	case USART_INSTANCE_1:
	    RCC->APB2ENR |= RCC_APB2ENR_USART1EN;
	    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
	    GPIOA->MODER &= ~(GPIO_MODER_MODER9);
	    GPIOA->MODER |= GPIO_MODER_MODER9_1;
	    GPIOA->AFR[1] &= ~(GPIO_AFRH_AFSEL9);
	    GPIOA->AFR[1] |= (0x07U << GPIO_AFRH_AFSEL9_Pos);
	    break;

	case USART_INSTANCE_2:
		RCC->APB1ENR |= RCC_APB1ENR_USART2EN;
		RCC->AHB1ENR |= (RCC_AHB1ENR_GPIOAEN);
		GPIOA->MODER &= ~(GPIO_MODER_MODER2);
		GPIOA->MODER |= (GPIO_MODER_MODER2_1);
		GPIOA->AFR[0] &= ~(GPIO_AFRL_AFSEL2);
		GPIOA->AFR[0] |= (GPIO_AFRL_AFSEL2_0 | GPIO_AFRL_AFSEL2_1 | GPIO_AFRL_AFSEL2_2);
		break;
	default:
		break;
	}
}

void usart_set_config(struct usart_config *config, USART_TypeDef* instance) {
	instance->CR1 &= ~(USART_CR1_M);
	instance->CR1 |= (config->word_size << 12);
	instance->CR2 &= ~(USART_CR2_STOP);
	instance->CR2 |= ((config->stop_bits << 12) & USART_CR2_STOP);

	// now usart div compute starts
	uint32_t baud = config->baud_rate;

	uint32_t div16 = (USART_CLOCK + (baud / 2U)) / baud;

	uint32_t mantissa = div16 >> 4;
	uint32_t fraction = div16 & 0xFU;

	instance->CR1 &= ~USART_CR1_OVER8;
	instance->BRR = (mantissa << 4) | fraction;
}

void usart_register_callback(usart_instance_t instance, usart_callback_t application_callback) {
	all_instances_callbacks[instance] = application_callback;
}

void usart_transmit_data_blocking(USART_TypeDef* instance, usart_instance_t instance_num, uint8_t *buffer, uint16_t buffer_size) {
	all_instance_info[instance_num].tx_buf = buffer;
	all_instance_info[instance_num].tx_index = 0;
	all_instance_info[instance_num].tx_len = buffer_size;
	instance->CR1 |= (USART_CR1_UE);
	instance->CR1 |= (USART_CR1_TE);
	while(all_instance_info[instance_num].tx_index < all_instance_info[instance_num].tx_len) {
		instance->DR = *(all_instance_info[instance_num].tx_buf + all_instance_info[instance_num].tx_index);
		while(!(instance->SR & USART_SR_TXE));
		all_instance_info[instance_num].tx_index++;
	}
	while(!(instance->SR & USART_SR_TC));
}

void usart_transmit_data_non_blocking(USART_TypeDef* instance, usart_instance_t instance_num, uint8_t *buffer, uint16_t buffer_size) {
	all_instance_info[instance_num].tx_buf = buffer;
	all_instance_info[instance_num].tx_index = 0;
	all_instance_info[instance_num].tx_len = buffer_size;
	instance->CR1 |= (USART_CR1_UE);
	instance->CR1 |= (USART_CR1_TE);
	if (instance_num == USART_INSTANCE_1) NVIC_EnableIRQ(USART1_IRQn);
	if (instance_num == USART_INSTANCE_2) NVIC_EnableIRQ(USART2_IRQn);
	instance->CR1 |= (USART_CR1_TXEIE);
}

void usart_logger_transmit_data(USART_TypeDef* instance) {
	instance->CR1 |= (USART_CR1_UE);
	instance->CR1 |= (USART_CR1_TE);
	NVIC_EnableIRQ(USART2_IRQn);
	instance->CR1 |= (USART_CR1_TXEIE);
}

void USART1_IRQHandler(void) {
	if ((USART1->CR1 & USART_CR1_TXEIE) && (USART1->SR & USART_SR_TXE)) {
		if (all_instance_info[0].tx_index == all_instance_info[0].tx_len) { // all bytes completed
			USART1->CR1 &= ~(USART_CR1_TXEIE);
			USART1->CR1 |= (USART_CR1_TCIE);
		}
		else {
			USART1->DR = *(all_instance_info[0].tx_buf + all_instance_info[0].tx_index);
			all_instance_info[0].tx_index++;
		}
	}
	if ((USART1->SR & USART_SR_TC) && (USART1->CR1 & USART_CR1_TCIE)) {
		USART1->CR1 &= ~(USART_CR1_TCIE);
		USART1->CR1 &= ~(USART_CR1_TE);
		if (all_instances_callbacks[0] != NULL)
		{
		    all_instances_callbacks[0]();
		}
	}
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
		if (all_instances_callbacks[1] != NULL)
		{
		    all_instances_callbacks[1]();
		}
	}
}
