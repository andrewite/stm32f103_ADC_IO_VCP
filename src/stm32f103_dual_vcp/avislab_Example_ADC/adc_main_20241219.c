#include "stm32f10x.h"
#include "stm32f10x_gpio.h"
#include "stm32f10x_rcc.h"
#include "stm32f10x_usart.h"
#include "stm32f10x_adc.h"
#include "stdio.h"
#include "misc.h"
//#include "stm32f1xx_hal_gpio.h"

//from #include "stm32f103xb.h"
#define USART1_IRQn 37

void assert_param(int  test_expr){}

#define assert_param(expr) ((void)0U)

void usart_init(void)
{
	/* Enable USART1 and GPIOA clock */
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1 | RCC_APB2Periph_GPIOA, ENABLE);

	/* NVIC Configuration */
	NVIC_InitTypeDef NVIC_InitStructure;
	/* Enable the USARTx Interrupt */
	NVIC_InitStructure.NVIC_IRQChannel = USART1_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
	NVIC_Init(&NVIC_InitStructure);

	/* Configure the GPIOs */
	//GPIO_Configuration();
	GPIO_InitTypeDef GPIO_InitStructure;

	/* Configure USART1 Tx (PA.09) as alternate function push-pull */
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA, &GPIO_InitStructure);

	/* Configure USART1 Rx (PA.10) as input floating */
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
	GPIO_Init(GPIOA, &GPIO_InitStructure);

	/* Configure the USART1 */
	//USART_Configuration();
	USART_InitTypeDef USART_InitStructure;

	/* USART1 configuration ------------------------------------------------------*/
	/* USART1 configured as follow:
	          - BaudRate = 115200 baud
	          - Word Length = 8 Bits
	          - One Stop Bit
	          - No parity
	          - Hardware flow control disabled (RTS and CTS signals)
	          - Receive and transmit enabled
	          - USART Clock disabled
	          - USART CPOL: Clock is active low
	          - USART CPHA: Data is captured on the middle
	          - USART LastBit: The clock pulse of the last data bit is not output to
	                           the SCLK pin
	 */
	USART_InitStructure.USART_BaudRate = 115200;
	USART_InitStructure.USART_WordLength = USART_WordLength_8b;
	USART_InitStructure.USART_StopBits = USART_StopBits_1;
	USART_InitStructure.USART_Parity = USART_Parity_No;
	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
	USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;

	USART_Init(USART1, &USART_InitStructure);

	/* Enable USART1 */
	USART_Cmd(USART1, ENABLE);

	/* Enable the USART1 Receive interrupt: this interrupt is generated when the
		USART1 receive data register is not empty */
	//USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);

}

void USARTSend(char *pucBuffer, unsigned long ulCount)
{
    //
    // Loop while there are more characters to send.
    //
    while(ulCount--)
    {
        USART_SendData(USART1, *pucBuffer++);// Last Version USART_SendData(USART1,(uint16_t) *pucBuffer++);
        /* Loop until the end of transmission */
        while(USART_GetFlagStatus(USART1, USART_FLAG_TC) == RESET)
        {
        }
    }
}

void SetSysClockTo72(void)
{
	ErrorStatus HSEStartUpStatus;
    /* SYSCLK, HCLK, PCLK2 and PCLK1 configuration -----------------------------*/
    /* RCC system reset(for debug purpose) */
    RCC_DeInit();

    /* Enable HSE */
    RCC_HSEConfig( RCC_HSE_ON);

    /* Wait till HSE is ready */
    HSEStartUpStatus = RCC_WaitForHSEStartUp();

    if (HSEStartUpStatus == SUCCESS)
    {
        /* Enable Prefetch Buffer */
    	//FLASH_PrefetchBufferCmd( FLASH_PrefetchBuffer_Enable);

        /* Flash 2 wait state */
        //FLASH_SetLatency( FLASH_Latency_2);

        /* HCLK = SYSCLK */
        RCC_HCLKConfig( RCC_SYSCLK_Div1);

        /* PCLK2 = HCLK */
        RCC_PCLK2Config( RCC_HCLK_Div1);

        /* PCLK1 = HCLK/2 */
        RCC_PCLK1Config( RCC_HCLK_Div2);

        /* PLLCLK = 8MHz * 9 = 72 MHz */
        RCC_PLLConfig(0x00010000, RCC_PLLMul_9);

        /* Enable PLL */
        RCC_PLLCmd( ENABLE);

        /* Wait till PLL is ready */
        while (RCC_GetFlagStatus(RCC_FLAG_PLLRDY) == RESET)
        {
        }

        /* Select PLL as system clock source */
        RCC_SYSCLKConfig( RCC_SYSCLKSource_PLLCLK);

        /* Wait till PLL is used as system clock source */
        while (RCC_GetSYSCLKSource() != 0x08)
        {
        }
    }
    else
    { /* If HSE fails to start-up, the application will have wrong clock configuration.
     User can add here some code to deal with this error */

        /* Go to infinite loop */
        while (1)
        {
        }
    }
}


    /* Note: Alternate trigger for single conversion could be to force an     */
    /*       additional set of bit ADON "hadc->Instance->CR2 |= ADC_CR2_ADON;"*/
uint32_t ADC_ReadValueWithStart__2(ADC_TypeDef *hadc_Instance)
{
      // Start ADC conversion on regular group with SW start 
      SET_BIT(hadc_Instance->CR2, (ADC_CR2_SWSTART | ADC_CR2_EXTTRIG));
      SET_BIT(hadc_Instance->CR2 , ADC_CR2_ADON);
      return ADC_GetConversionValue(hadc_Instance);

}


uint32_t ADC_ReadValueWithStart(ADC_TypeDef *hadc_Instance)
{
      ADC_SoftwareStartConvCmd(hadc_Instance, ENABLE);       //启动转换 
      while(!ADC_GetFlagStatus(hadc_Instance, ADC_FLAG_EOC ));  //等待转换完成
      return ADC_GetConversionValue(hadc_Instance); //获取转换结果*ADC_ConvertedValue*
}

#if(0)
int Take5JTAGPIN_AS_GPIO__PA13PA14PA15PB3PB4(void)
{
   RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB | RCC_APB2Periph_AFIO, ENABLE);
   PIO_PinRemapConfig(GPIO_Remap_SWJ_Disable, ENABLE);

  GPIO_InitTypeDef GPIO_InitStruct = {0};
  GPIO_InitStruct.GPIO_Pin = GPIO_Pin_13;
  GPIO_InitStruct.GPIO_Mode = GPIO_Mode_Out_PP;
  GPIO_InitStruct.GPIO_Speed = GPIO_Speed_10MHz;
  GPIO_Init(GPIOA, &GPIO_InitStruct);
  GPIO_InitStruct.GPIO_Pin = GPIO_Pin_14;
  GPIO_Init(GPIOA, &GPIO_InitStruct);
  GPIO_InitStruct.GPIO_Pin = GPIO_Pin_15;
  GPIO_Init(GPIOA, &GPIO_InitStruct);

  GPIO_InitStruct.GPIO_Pin = GPIO_Pin_3;
  GPIO_Init(GPIOB, &GPIO_InitStruct);
  GPIO_InitStruct.GPIO_Pin = GPIO_Pin_4;
  GPIO_Init(GPIOB, &GPIO_InitStruct);

}
#endif

void EnableADC2()
{
	ADC_InitTypeDef ADC_InitStructure;
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_ADC2, ENABLE);

	// define ADC config
	ADC_InitStructure.ADC_Mode = ADC_Mode_Independent;
	ADC_InitStructure.ADC_ScanConvMode = DISABLE;
	ADC_InitStructure.ADC_ContinuousConvMode = ENABLE;	// we work in continuous sampling mode

	ADC_InitStructure.ADC_ExternalTrigConv = ADC_ExternalTrigConv_None;
	ADC_InitStructure.ADC_DataAlign = ADC_DataAlign_Right;
	ADC_InitStructure.ADC_NbrOfChannel = 1;

	ADC_RegularChannelConfig(ADC2,ADC_Channel_8, 1,ADC_SampleTime_28Cycles5); // define regular conversion config
	//ADC_RegularChannelConfig(ADC1,ADC_Channel_2, 2,ADC_SampleTime_28Cycles5); // 2024-Nov-10
	//ADC_RegularChannelConfig(ADC1,ADC_Channel_9, 3,ADC_SampleTime_28Cycles5); // 2024-Nov-10

	ADC_Init ( ADC2, &ADC_InitStructure);	//set config of ADC1

	//set DiscontinuousConvMode = ENABLE;  // Every Channel Need a Start Trigle
	#define ADC_CR1_DISCNUM_Pos                 (13U)                              
	#define ADC_CR1_DISCONTINUOUS_NUM(_NBR_DISCONTINUOUS_CONV_)     \
	    (((_NBR_DISCONTINUOUS_CONV_) - 1) << ADC_CR1_DISCNUM_Pos)


	//SET_BIT(ADC1->CR1, ADC_CR1_SCAN | ADC_CR1_DISCEN  | ADC_CR1_DISCNUM   |  
        //               ADC_CR1_DISCONTINUOUS_NUM(ADC_InitStructure.ADC_NbrOfChannel)  );


	// enable ADC
	ADC_Cmd (ADC2,ENABLE);	//enable ADC2

	//	ADC calibration (optional, but recommended at power on)
	ADC_ResetCalibration(ADC2);	// Reset previous calibration
	while(ADC_GetResetCalibrationStatus(ADC2));
	ADC_StartCalibration(ADC2);	// Start new calibration (ADC must be off at that time)
	while(ADC_GetCalibrationStatus(ADC2));

	// start conversion
	ADC_Cmd (ADC2,ENABLE);	//enable ADC2
	ADC_SoftwareStartConvCmd(ADC2, ENABLE);	// start conversion (will be endless as we are in continuous mode)

}

int adc_main(void)
{
	char buffer[50] = {'\0'};
	int adc_value;

	SetSysClockTo72();

	//Take5JTAGPIN_AS_GPIO__PA13PA14PA15PB3PB4();

	//USART1
	usart_init();
	USART_SendData(USART1, '\r');

	//ADC
	ADC_InitTypeDef ADC_InitStructure;
	GPIO_InitTypeDef  GPIO_InitStructure;
	// input of ADC (it doesn't seem to be needed, as default GPIO state is floating input)
	GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AIN;
	GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_1 ;		// that's ADC1 (PA1 on STM32)
	GPIO_Init(GPIOA, &GPIO_InitStructure);
	GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AIN;
	GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_8 ;		// that's ADC1 (PA8 on STM32)
	GPIO_Init(GPIOA, &GPIO_InitStructure);

	//GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
	//GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_8 ;		// that's ADC1 (PA8 on STM32)
	//GPIO_Init(GPIOA, &GPIO_InitStructure);

	//clock for ADC (max 14MHz --> 72/6=12MHz)
	RCC_ADCCLKConfig (RCC_PCLK2_Div6);
	// enable ADC system clock
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_ADC1, ENABLE);

	// define ADC config
	ADC_InitStructure.ADC_Mode = ADC_Mode_Independent;
	ADC_InitStructure.ADC_ScanConvMode = DISABLE;
	ADC_InitStructure.ADC_ContinuousConvMode = ENABLE;	// we work in continuous sampling mode

	ADC_InitStructure.ADC_ExternalTrigConv = ADC_ExternalTrigConv_None;
	ADC_InitStructure.ADC_DataAlign = ADC_DataAlign_Right;
	ADC_InitStructure.ADC_NbrOfChannel = 1;

	ADC_RegularChannelConfig(ADC1,ADC_Channel_1, 1,ADC_SampleTime_28Cycles5); // define regular conversion config
	//ADC_RegularChannelConfig(ADC1,ADC_Channel_2, 2,ADC_SampleTime_28Cycles5); // 2024-Nov-10
	//ADC_RegularChannelConfig(ADC1,ADC_Channel_9, 3,ADC_SampleTime_28Cycles5); // 2024-Nov-10

	ADC_Init ( ADC1, &ADC_InitStructure);	//set config of ADC1

	//set DiscontinuousConvMode = ENABLE;  // Every Channel Need a Start Trigle
	#define ADC_CR1_DISCNUM_Pos                 (13U)                              
	#define ADC_CR1_DISCONTINUOUS_NUM(_NBR_DISCONTINUOUS_CONV_)     \
	    (((_NBR_DISCONTINUOUS_CONV_) - 1) << ADC_CR1_DISCNUM_Pos)


	//SET_BIT(ADC1->CR1, ADC_CR1_SCAN | ADC_CR1_DISCEN  | ADC_CR1_DISCNUM   |  
        //               ADC_CR1_DISCONTINUOUS_NUM(ADC_InitStructure.ADC_NbrOfChannel)  );


	// enable ADC
	ADC_Cmd (ADC1,ENABLE);	//enable ADC1

	//	ADC calibration (optional, but recommended at power on)
	ADC_ResetCalibration(ADC1);	// Reset previous calibration
	while(ADC_GetResetCalibrationStatus(ADC1));
	ADC_StartCalibration(ADC1);	// Start new calibration (ADC must be off at that time)
	while(ADC_GetCalibrationStatus(ADC1));

	// start conversion
	ADC_Cmd (ADC1,ENABLE);	//enable ADC1
	ADC_SoftwareStartConvCmd(ADC1, ENABLE);	// start conversion (will be endless as we are in continuous mode)

	EnableADC2();

#define GPIO_PIN_RESET 0
#define GPIO_PIN_SET 1
        HAL_GPIO_WritePin(GPIOC, GPIO_Pin_13, GPIO_PIN_SET); //LED off
        int count=0;
	while (1)
	{
count++;if(count%100000==2) HAL_GPIO_WritePin(GPIOC, GPIO_Pin_13, GPIO_PIN_SET); //LED on
if(count%100000==20000) HAL_GPIO_WritePin(GPIOC, GPIO_Pin_13, GPIO_PIN_RESET); //LED off

		adc_value = ADC_GetConversionValue(ADC1);
		//sprintf(buffer, "%d\r\n", adc_value);
		uint32_t data1=0;//data1=ADC_ReadValueWithStart(ADC1);
		uint32_t data2=ADC_ReadValueWithStart(ADC2);
		sprintf(buffer, "%d %d %d \r\n", adc_value,data1,data2);
		CDC_Transmit_FS(buffer,strlen(buffer),1);
		USARTSend(buffer, sizeof(buffer));
	}
}

//call from usbd_cdc_if.c
int8_t CDC_Receive_FS(uint8_t* Buf, uint32_t *Len, uint16_t index)
{
 // USBD_CDC_SetRxBuffer(&hUsbDeviceFS, &Buf[0]);
 // USBD_CDC_ReceivePacket(&hUsbDeviceFS, index);
 // HAL_UART_Transmit_DMA((index < 2) ? ctx.uart1.huart : ctx.uart2.huart, Buf, *Len);
 // return (USBD_OK);

  const char *MagicStr="IOWRITE:";
  int MagicStrLen=strlen(MagicStr);
  char buffer[500] = {'\0'};
        sprintf(buffer, "Len=%d Buf[0]=%d Buf[1]=%d \r\n", *Len, Buf[0], Buf[1]);
	//CDC_Transmit_FS(buffer,strlen(buffer),1);
	USARTSend(buffer, sizeof(buffer));

  int i;
   //for(i=0;i<*Len;i++) sprintf(&buffer[i*2], "%02X", Buf[i]);
   //CDC_Transmit_FS(buffer,(*Len)*2,1);

  if((*Len<=MagicStrLen)||(strncmp(Buf,MagicStr,MagicStrLen)!=0))
      return CDC_Receive_FS__MovedToMain(Buf,Len,index);
  //DATA for IO
  for(i=MagicStrLen;i<*Len;i+=5)
  {
    if(Buf[i]!=0) break;
    if(Buf[i+1]+Buf[i+2]!=255) break;
    if(Buf[i+3]!=0xff) break;
    
    int GPIOPORT=(Buf[i+1]>>6);
    static GPIO_TypeDef *GPIOx[]={GPIOA,GPIOB,GPIOC,GPIOD};
    uint16_t GPIOPIN=(Buf[i+1]>>2)&0x0F;
    GPIOPIN=1<<GPIOPIN;
    int GPIOONOFF=Buf[i+1]&0x1;
    if(Buf[i+1]==Buf[i+1])
    {
        HAL_GPIO_WritePin(GPIOx[GPIOPORT], GPIOPIN, GPIOONOFF); //LED on
        sprintf(buffer, "GPIOPORT=%d[%x] GPIOPIN=%d GPIOONOFF=%d \r\n", GPIOPORT,GPIOx[GPIOPORT], GPIOPIN, GPIOONOFF);
	CDC_Transmit_FS(buffer,strlen(buffer),1);
	USARTSend(buffer, sizeof(buffer));

        //HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_RESET); //LED on
        //HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_SET); //LED off
    }
  }
}

