#include "stm32f10x.h"

volatile uint32_t systick_ms = 0;
uint8_t LedMode = 0;

void PORTC_13_INIT (void)
{
	RCC->APB2ENR |= RCC_APB2ENR_IOPCEN;
	GPIOC->CRH &= ~GPIO_CRH_MODE13;
	GPIOC->CRH |= GPIO_CRH_MODE13_1;
	GPIOC->CRH &= ~GPIO_CRH_CNF13;
}

void PORTB_3_INIT(void)
{
	RCC->APB2ENR |= RCC_APB2ENR_AFIOEN;
	AFIO->MAPR &= ~AFIO_MAPR_SWJ_CFG;
	AFIO->MAPR |= AFIO_MAPR_SWJ_CFG_JTAGDISABLE;

    RCC->APB2ENR |= RCC_APB2ENR_IOPBEN;
    GPIOB->CRL &= ~GPIO_CRL_MODE3;
    GPIOB->CRL &= ~GPIO_CRL_CNF3;
    GPIOB->CRL |= GPIO_CRL_CNF3_1;

    GPIOB->ODR |= GPIO_ODR_ODR3;
}

void RCC_CONF (void)
{
	RCC->CR |= RCC_CR_HSION;
	while ((RCC->CR & RCC_CR_HSIRDY) == 0) {}
	
	RCC->CR |= RCC_CR_HSEON;
	while ((RCC->CR & RCC_CR_HSERDY) == 0) {}
		
	RCC->CFGR &= ~RCC_CFGR_HPRE;
	RCC->CFGR |= RCC_CFGR_HPRE_DIV1;
		
	RCC->CFGR &= ~RCC_CFGR_PPRE2;
	RCC->CFGR |= RCC_CFGR_PPRE2_DIV1;
	
	RCC->CFGR &= ~RCC_CFGR_PPRE1;
	RCC->CFGR |= RCC_CFGR_PPRE1_DIV2;
	
	FLASH->ACR &= ~FLASH_ACR_LATENCY;
	FLASH->ACR |= FLASH_ACR_LATENCY_2;
		
	FLASH->ACR &= ~FLASH_ACR_PRFTBE;
	FLASH->ACR |= FLASH_ACR_PRFTBE;
	
	RCC->CFGR &= ~RCC_CFGR_PLLSRC;
	RCC->CFGR |= RCC_CFGR_PLLSRC_HSE;
		
	RCC->CFGR &= ~RCC_CFGR_PLLXTPRE;
	RCC->CFGR |= RCC_CFGR_PLLXTPRE;
	
	RCC->CFGR &= ~RCC_CFGR_PLLMULL;
	RCC->CFGR |= RCC_CFGR_PLLMULL9;
		
	RCC->CR |= RCC_CR_PLLON;
	while ((RCC->CR & RCC_CR_PLLRDY) == 0) {}
		
	RCC->CFGR &= ~RCC_CFGR_SW;
	RCC->CFGR |= RCC_CFGR_SW_PLL;	
	while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL) {}
		
	RCC->CR |= RCC_CR_CSSON;
}

void SysTick_CONF(void)
{
	SysTick->LOAD = 72000 - 1;
	SysTick->VAL  = 0;
	SysTick->CTRL |= SysTick_CTRL_TICKINT;
	SysTick->CTRL |= SysTick_CTRL_CLKSOURCE;
	SysTick->CTRL |= SysTick_CTRL_ENABLE;
}

void SysTick_Handler(void)
{
    systick_ms++;
}

void UART_init (void) 
{
	RCC->APB2ENR |= RCC_APB2ENR_IOPAEN;
	GPIOA->CRH &= ~GPIO_CRH_CNF9;
	GPIOA->CRH |= GPIO_CRH_CNF9_1;
	GPIOA->CRH |= GPIO_CRH_MODE9_0;
	
	GPIOA->CRH &= ~GPIO_CRH_CNF10;
	GPIOA->CRH |= GPIO_CRH_CNF10_0;
	GPIOA->CRH &= ~GPIO_CRH_MODE10;
	
	RCC->APB2ENR |= RCC_APB2ENR_USART1EN;
	USART1->BRR = 0x27A;
	USART1->CR1 |= USART_CR1_UE | USART_CR1_TE | USART_CR1_RE | USART_CR1_RXNEIE;
}

void sendString(char *str)
{
    while (*str)
    {
        while (!(USART1->SR & USART_SR_TXE));
        USART1->DR = *str++;
    }
}

int main (void)
{
	RCC_CONF();
	
	PORTC_13_INIT();
	
	PORTB_3_INIT();
	
	SysTick_CONF();
	
	UART_init();
	
	NVIC_EnableIRQ(USART1_IRQn);
	
    uint32_t last_tick = 0;
	
	sendString("Connected.\r\n");
	
	while (1)
	{   
		if (LedMode == 0) {
			GPIOC->BSRR = GPIO_BSRR_BS13;
		}
		if (LedMode == 1) {
			if (systick_ms - last_tick >= 500) {
				last_tick = systick_ms;
				if (GPIOC->ODR & GPIO_ODR_ODR13) {
					GPIOC->BSRR = GPIO_BSRR_BR13;
				}
				else {
					GPIOC->BSRR = GPIO_BSRR_BS13;
				}
			}
		}
		if (LedMode == 2) {
			if (GPIOB->IDR & GPIO_IDR_IDR3) {
				GPIOC->BSRR = GPIO_BSRR_BR13;
			}
			else {
				GPIOC->BSRR = GPIO_BSRR_BS13;
			}
		}
	}
}

void USART1_IRQHandler(void) 
{
	if ((USART1-> SR & USART_SR_RXNE) != 0) {
		uint8_t received = USART1->DR;
		switch (received) {
			case 0x31:
				LedMode = 0;
				sendString("LED on\r\n");
				break;
			case 0x32:
				LedMode = 1;
				sendString("LED blink\r\n");
				break;
			case 0x33:
				LedMode = 2;
				sendString("LED off\r\n");
				break;
			default:
				sendString("Unknown command.\r\n");
		}
	}
}
