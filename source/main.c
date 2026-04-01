/*!
    \file    main.c
    \brief   ADC0_ADC1_regular_parallel

    \version 2026-02-12, V2.7.0, firmware for GD32F10x
*/

/*
    Copyright (c) 2026, GigaDevice Semiconductor Inc.

    Redistribution and use in source and binary forms, with or without modification, 
are permitted provided that the following conditions are met:

    1. Redistributions of source code must retain the above copyright notice, this 
       list of conditions and the following disclaimer.
    2. Redistributions in binary form must reproduce the above copyright notice, 
       this list of conditions and the following disclaimer in the documentation 
       and/or other materials provided with the distribution.
    3. Neither the name of the copyright holder nor the names of its contributors 
       may be used to endorse or promote products derived from this software without 
       specific prior written permission.

    THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" 
AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED 
WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. 
IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, 
INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT 
NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR 
PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, 
WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) 
ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY 
OF SUCH DAMAGE.
*/

#include "gd32f10x.h"
#include "systick.h"
#include <stdio.h>
#include "gd32f10x_eval.h"

uint32_t adc_value[2];

void rcu_config(void);
void gpio_config(void);
void usart_config(void);
bool usart_is_opened(void);
void adc_config(void);
int fputc(int ch, FILE *f)
{
    while (RESET == usart_flag_get(USART0, USART_FLAG_TBE));
    usart_data_transmit(USART0, (uint8_t)ch);
    while (RESET == usart_flag_get(USART0, USART_FLAG_TBE));
    return ch;
}

/*!
    \brief      main function
    \param[in]  none
    \param[out] none
    \retval     none
*/

int main(void)
{
    uint16_t adc_val;
    uint32_t ms_cnt = 0;
    bit_status led_state = SET;

    /* system clocks configuration */
    rcu_config();
    systick_config();
    gpio_config();
    usart_config();
    adc_config();

    printf("ADC PA0 demo start\r\n");

    while (1) {
        /* 500ms 翻转 PC13 LED */
        led_state = (led_state == SET) ? RESET : SET;
        gpio_bit_write(GPIOC, GPIO_PIN_13, led_state);
        delay_1ms(500);

        ms_cnt += 500;
        if (ms_cnt >= 1000) {
            ms_cnt = 0;
            if (usart_is_opened()) {
                /* 软件触发 ADC */
                adc_software_trigger_enable(ADC0, ADC_REGULAR_CHANNEL);
                while (RESET == adc_flag_get(ADC0, ADC_FLAG_EOC));
                adc_val = adc_regular_data_read(ADC0);
                printf("ADC PA0 = %u\r\n", (unsigned int)adc_val);
            } else {
                printf("USART0 not ready\r\n");
            }
        }
    }
}

static void usart_config(void)
{
    usart_deinit(USART0);
    usart_baudrate_set(USART0, 115200U);
    usart_word_length_set(USART0, USART_WL_8BIT);
    usart_stop_bit_set(USART0, USART_STB_1BIT);
    usart_parity_config(USART0, USART_PM_NONE);
    usart_hardware_flow_rts_config(USART0, USART_RTS_DISABLE);
    usart_hardware_flow_cts_config(USART0, USART_CTS_DISABLE);
    usart_transmit_config(USART0, USART_TRANSMIT_ENABLE);
    usart_receive_config(USART0, USART_RECEIVE_ENABLE);
    usart_enable(USART0);
}

static bool usart_is_opened(void)
{
    /* GD32F10x driver 参考：IDLEF / TBE / TC */
    return (usart_flag_get(USART0, USART_FLAG_TBE) == SET || usart_flag_get(USART0, USART_FLAG_TC) == SET || usart_flag_get(USART0, USART_FLAG_IDLEF) == SET);
}

static void adc_config(void)
{
    adc_deinit(ADC0);
    adc_special_function_config(ADC0, ADC_SCAN_MODE, DISABLE);
    adc_special_function_config(ADC0, ADC_CONTINUOUS_MODE, DISABLE);
    adc_data_alignment_config(ADC0, ADC_DATAALIGN_RIGHT);
    adc_channel_length_config(ADC0, ADC_REGULAR_CHANNEL, 1);
    adc_regular_channel_config(ADC0, 0, ADC_CHANNEL_0, ADC_SAMPLETIME_55POINT5);
    adc_external_trigger_config(ADC0, ADC_REGULAR_CHANNEL, DISABLE);

    adc_enable(ADC0);
    delay_1ms(1);
    adc_calibration_enable(ADC0);
}

void rcu_config(void)
{
    /* enable GPIOA clock */
    rcu_periph_clock_enable(RCU_GPIOA);
    /* enable GPIOC clock for LED */
    rcu_periph_clock_enable(RCU_GPIOC);
    /* enable USART0 clock */
    rcu_periph_clock_enable(RCU_USART0);
    /* enable ADC0 clock */
    rcu_periph_clock_enable(RCU_ADC0);
    /* config ADC clock */
    rcu_adc_clock_config(RCU_CKADC_CKAPB2_DIV8);
}

void gpio_config(void)
{
    /* PA0 模拟输入 */
    gpio_init(GPIOA, GPIO_MODE_AIN, GPIO_OSPEED_50MHZ, GPIO_PIN_0);
    /* PA9/PA10 USART0 TX/RX */
    gpio_init(GPIOA, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_9);
    gpio_init(GPIOA, GPIO_MODE_IN_FLOATING, GPIO_OSPEED_50MHZ, GPIO_PIN_10);
    /* PC13 LED 输出 */
    gpio_init(GPIOC, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_13);
    gpio_bit_set(GPIOC, GPIO_PIN_13); /* 默认灭（上拉板一般低亮） */
}
