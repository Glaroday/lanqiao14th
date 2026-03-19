#include "headfile.h"


char text[20];
int lcd_mode;
int lcd_clean_ensure;
float duty_percent;
int pwm_change;
int b1_state,b1_laststate,b2_state,b2_laststate,b3_state,b3_laststate,b4_state,b4_laststate;
int r37_lock = 1;
int r_value_intended=1;
int k_value_intended=1;
int r_value = 1;
int k_value = 1;
int led_state;
int para_choose;
float v_value;
int frequency_state;
int press_enable = 1;
float adc_voltage;
int pa7_detect,frequency_in;
float v_lowstate_max,v_highstate_max;
float v_lowstate_max_intended,v_highstate_max_intended;
int high_to_low_active;
int low_to_high_active;
int ischanging;
void high_to_low(){
	if (high_to_low_active && TIM8->CNT <= 20000){
		TIM2->ARR = 99 + (TIM8->CNT / 200);
		ischanging =1;
	}else if(TIM8->CNT > 20000){
		high_to_low_active = 0;
		ischanging =0;
		led_show(2,0);
	}
}
void low_to_high(){
	if (low_to_high_active && TIM8->CNT <= 20000){
		TIM2->ARR = 199 - (TIM8->CNT / 200);
		ischanging =1;
	}else if (TIM8->CNT >20000){
		low_to_high_active = 0;
		ischanging =0;
		led_show(2,0);
	}
}
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim){
	if(htim == &htim15){
		if (ischanging){
			if (led_state ==0){
				led_show(2,1);
				if (r37_lock){
					led_show(3,0);
				}else{
					led_show(3,1);
				}
				led_show(4,0);
				led_show(5,0);
				led_show(6,0);
				led_show(7,0);
				led_show(8,0);
				led_state ++;
				led_state %=2;
			}else{
				led_show(2,0);
				if (r37_lock){
					led_show(3,0);
				}else{
					led_show(3,1);
				}
				led_show(4,0);
				led_show(5,0);
				led_show(6,0);
				led_show(7,0);
				led_show(8,0);
				led_state ++;
				led_state %=2;
		}
	}
}
}

void b1_scan(){
	b1_state = HAL_GPIO_ReadPin(GPIOB,GPIO_PIN_0);
	if (b1_state == 0 && b1_laststate == 1){
		lcd_mode ++;
		lcd_mode %=3;
		lcd_clean_ensure =0;
	}
	b1_laststate=b1_state;
}

void b2_data_scan(){
	b2_state = HAL_GPIO_ReadPin(GPIOB,GPIO_PIN_1);
	if (TIM1->CNT >=40000){
		press_enable = 1;
	}
	if (b2_state == 0 && b2_laststate == 1 && press_enable == 1){
		press_enable = 0;
		pwm_change++;
		TIM1->CNT = 0;
		frequency_state ++;
		frequency_state %=2;
		TIM8->CNT = 0;
		if (frequency_state == 0){
			high_to_low_active = 1;
		}else{
			low_to_high_active = 1;
		}
	}
	b2_laststate=b2_state;
}

void b2_para_scan(){
	b2_state = HAL_GPIO_ReadPin(GPIOB,GPIO_PIN_1);
	if (b2_state == 0 && b2_laststate == 1){
		para_choose ++;
		para_choose %=2;
	}
	b2_laststate=b2_state;
}

void b3_para_scan(){
	b3_state = HAL_GPIO_ReadPin(GPIOB,GPIO_PIN_2);
	if (b3_state == 0 && b3_laststate == 1){
		if (para_choose == 0){
			r_value_intended++;
			if (r_value_intended >10){
				r_value_intended = 1;
			}
		}else{
			k_value_intended++;
			if (k_value_intended >10){
				k_value_intended = 1;
			}
		}
	}
	b3_laststate=b3_state;
}
void b4_data_scan(){
	b4_state = HAL_GPIO_ReadPin(GPIOA,GPIO_PIN_0);
	if (b4_state == 0 && b4_laststate == 1){
			TIM4->CNT = 0;
		}
	if (b4_state ==1 && b4_laststate == 0){
		if (TIM4->CNT>16000){
			r37_lock ++;
			r37_lock %=2;
		}
	}
	b4_laststate=b4_state;
}
void b4_para_scan(){
	b4_state = HAL_GPIO_ReadPin(GPIOA,GPIO_PIN_0);
	if (b4_state == 0 && b4_laststate == 1){
		if (para_choose == 0){
			r_value_intended--;
			if (r_value_intended <1){
				r_value_intended =10;
			}
		}else{
			k_value_intended--;
			if (k_value_intended <1){
				k_value_intended =10;
			}
		}
	}
	b4_laststate=b4_state;
}
void duty_control(){
	if (r37_lock){
		led_show(3,0);
		if (adc_voltage<1){
			duty_percent = 0.1;
		}else if (adc_voltage >3){
			duty_percent = 0.85;
		}else{
			duty_percent = 0.375f * adc_voltage - 0.275f;
		}
		TIM2->CCR2= (TIM2->ARR + 1)*duty_percent;
		
	}else{
		led_show(3,1);
	}
}

void led_show(uint8_t led,uint8_t mode){
	HAL_GPIO_WritePin(GPIOD,GPIO_PIN_2,GPIO_PIN_SET);
	if (mode){
		HAL_GPIO_WritePin(GPIOC,GPIO_PIN_8 << (led -1 ),GPIO_PIN_RESET);
	}else{
		HAL_GPIO_WritePin(GPIOC,GPIO_PIN_8 << (led -1 ),GPIO_PIN_SET);
	}
	HAL_GPIO_WritePin(GPIOD,GPIO_PIN_2,GPIO_PIN_RESET);
}

void lcd_clean(){
	if (lcd_clean_ensure == 0){
		LCD_Clear(Black);
		lcd_clean_ensure = 1;
	}
}
void adc_detect(){
	HAL_ADC_Start(&hadc2);
	adc_voltage = 3.3 * HAL_ADC_GetValue(&hadc2)/4096;
	
}

void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim){
	if (htim == &htim3){
		pa7_detect = HAL_TIM_ReadCapturedValue(&htim3,TIM_CHANNEL_2);
		frequency_in = 1000000/pa7_detect;
		v_value = (frequency_in * 2 * r_value / k_value / 100)* 3.14;
		if (frequency_state == 0){
			if (v_lowstate_max<v_value){
				v_lowstate_max_intended = v_value;
				TIM6->CNT = 0;
			}
			if (TIM6->CNT >16000){
				v_lowstate_max = v_lowstate_max_intended;
			}
		}else{
			if (v_highstate_max<v_value){
				v_highstate_max_intended = v_value;
				TIM7->CNT = 0;
			}
			if (TIM7->CNT > 16000){
				v_highstate_max =v_highstate_max_intended;
			}
		}
		
	}
	
}

void lcd_show(){
	if (lcd_mode == 0){
		led_show(1,1);
		lcd_clean();
		adc_detect();
		b2_data_scan();
		b4_data_scan();
		duty_control();
		
		sprintf(text,"        DATA");
		LCD_DisplayStringLine(Line1,(uint8_t *)text);
		if (frequency_state == 0){
			sprintf(text,"     M=L");
		}else{
			sprintf(text,"     M=H");
		}
		LCD_DisplayStringLine(Line3,(uint8_t *)text);
		sprintf(text,"     P=%.0f%%",(duty_percent*100));
		LCD_DisplayStringLine(Line4,(uint8_t *)text);
		sprintf(text,"     V=%.1f           ",v_value);
		LCD_DisplayStringLine(Line5,(uint8_t *)text);
	}else if (lcd_mode == 1){
		led_show(1,0);
		lcd_clean();
		b2_para_scan();
		b3_para_scan();
		b4_para_scan();
		sprintf(text,"        PARA");
		LCD_DisplayStringLine(Line1,(uint8_t *)text);
		sprintf(text,"     R=%d     ",r_value_intended);
		LCD_DisplayStringLine(Line3,(uint8_t *)text);
		sprintf(text,"     K=%d     ",k_value_intended);
		LCD_DisplayStringLine(Line4,(uint8_t *)text);

	}else if (lcd_mode == 2){
		lcd_clean();
		r_value = r_value_intended;
		k_value = k_value_intended;
		para_choose = 0;
		sprintf(text,"        RECD");
		LCD_DisplayStringLine(Line1,(uint8_t *)text);
		sprintf(text,"     N=%d",pwm_change);
		LCD_DisplayStringLine(Line3,(uint8_t *)text);
		sprintf(text,"     MH=%.1f",v_highstate_max);
		LCD_DisplayStringLine(Line4,(uint8_t *)text);
		sprintf(text,"     ML=%.1f",v_lowstate_max);
		LCD_DisplayStringLine(Line5,(uint8_t *)text);
	}

	
	
}
