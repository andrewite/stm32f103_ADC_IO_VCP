

#include "stm32f10x.h"
#include "stm32f10x_gpio.h"
#include "stm32f10x_rcc.h"
#include "stm32f10x_usart.h"
#include "stm32f10x_adc.h"
#include "stdio.h"
#include "misc.h"

//#include "stm32f1xx_hal_adc.h"


//  ADC example for several channels polling
// https://community.st.com/t5/stm32cubemx-mcus/reading-multiple-adc-channel/m-p/171369
// https://community.st.com/t5/stm32-mcus-embedded-software/adc-example-for-several-channels-polling/td-p/103769



//Initialization:
static void MX_ADC1_Init(void)
{
  ADC_MultiModeTypeDef multimode = {0};
  ADC_ChannelConfTypeDef sConfig = {0};
 
  hadc1.Instance = ADC1;
  hadc1.Init.ClockPrescaler = ADC_CLOCK_ASYNC_DIV1;
  hadc1.Init.Resolution = ADC_RESOLUTION_12B;
  hadc1.Init.ScanConvMode = ADC_SCAN_ENABLE;  // scan all channels?
  //hadc1.Init.ContinuousConvMode = DISABLE; // it will multi channel data ready together before you read
  hadc1.Init.DiscontinuousConvMode = ENABLE;
  hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.NbrOfConversion = 2;
  hadc1.Init.DMAContinuousRequests = DISABLE;
  hadc1.Init.EOCSelection = ADC_EOC_SEQ_CONV; //<<<<
  hadc1.Init.LowPowerAutoWait = DISABLE;
  hadc1.Init.Overrun = ADC_OVR_DATA_OVERWRITTEN;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }
 
  multimode.Mode = ADC_MODE_INDEPENDENT;
  if (HAL_ADCEx_MultiModeConfigChannel(&hadc1, &multimode) != HAL_OK)
  {
    Error_Handler();
  }
 
  sConfig.Channel = ADC_CHANNEL_2;
  sConfig.Rank = ADC_REGULAR_RANK_1;
  sConfig.SingleDiff = ADC_SINGLE_ENDED;
  sConfig.SamplingTime = ADC_SAMPLETIME_2CYCLES_5;
  sConfig.OffsetNumber = ADC_OFFSET_NONE;
  sConfig.Offset = 0;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sConfig.Channel = ADC_CHANNEL_3;
  sConfig.Rank = ADC_REGULAR_RANK_2;
  sConfig.SingleDiff = ADC_SINGLE_ENDED;
  sConfig.SamplingTime = ADC_SAMPLETIME_2CYCLES_5;
  sConfig.OffsetNumber = ADC_OFFSET_NONE;
  sConfig.Offset = 0;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
}

​//Reading
uint32_t ADC_readmeas(ADC_HandleTypeDef *hADC_NAC)
{
    HAL_StatusTypeDef st = HAL_ADC_Start(hADC_NAC);
    if (st != HAL_OK) {
        Error_Handler();
    }
 
    st = HAL_ADC_PollForConversion(hADC_NAC, 3 /*ms*/);
    if (st != HAL_OK) {
        Error_Handler();
    }
 
    //1
    uint32_t v = HAL_ADC_GetValue(hADC_NAC);
    if (v & 0xFFFFF000) {
        Error_Handler(); // does not fit in 12 bits
    }
    
    return  v & 0xFFF;
 
}



void ADC_read2meas(ADC_HandleTypeDef *hADC_NAC, uint16_t *p1, uint16_t *p2)
{
    uint16_t adcValue=ADC_readmeas(hADC_NAC);
    if(p1)*p1=adcValue;
    adcValue=ADC_readmeas(hADC_NAC);
    if(p2)*p2=adcValue;
}




int Take5JTAGPIN_AS_GPIO__PA13PA14PA15PB3PB4(void)
{
   RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB | RCC_APB2Periph_AFIO, ENABLE);
   PIO_PinRemapConfig(GPIO_Remap_SWJ_Disable, ENABLE);
}

int adc_main(void)
{
	ADC_HandleTypeDef *hADC_NAC=ADC1;
	MX_ADC1_Init();
	while (1)
	{
		uint16_t adcValue1=ADC_readmeas(hADC_NAC);
		uint16_t adcValue2=ADC_readmeas(hADC_NAC);
 		sprintf(buffer, "%d %d\r\n", adcValue1, adcValue2);
		CDC_Transmit_FS(buffer,strlen(buffer),1);
		//USARTSend(buffer, sizeof(buffer));
	}


}


//call from usbd_cdc_if.c
int8_t CDC_Receive_FS(uint8_t* Buf, uint32_t *Len, uint16_t index)
{
 // USBD_CDC_SetRxBuffer(&hUsbDeviceFS, &Buf[0]);
 // USBD_CDC_ReceivePacket(&hUsbDeviceFS, index);
 // HAL_UART_Transmit_DMA((index < 2) ? ctx.uart1.huart : ctx.uart2.huart, Buf, *Len);
 // return (USBD_OK);

  if(index<1) return CDC_Receive_FS__MovedToMain(Buf,Len,index);
  //DATA for /dev/ttyACM1
  int i;
  for(i=0;i<*Len;i+=5)
  {
    if(Buf[i]!=0) break;
    if(Buf[i+1]+Buf[i+2]!=256) break;
    if(Buf[i+3]!=0xff) break;
    
    int GPIOPORT=(Buf[i+1]>>6);
    GPIO_TypeDef GPIOx[]={GPIOA,GPIOB,GPIOC,GPIOD};
    uint16_t GPIOPIN=(Buf[i+1]>>2)&0x0F;
    int GPIOONOFF=Buf[i+1]&0x1;
    if(Buf[i+1]==Buf[i+1])
    {
        HAL_GPIO_WritePin(GPIOx[GPIOPORT], GPIOPIN, GPIOONOFF); //LED on
        //HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_RESET); //LED on
        //HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_SET); //LED off
    }
  }
}

