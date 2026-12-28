/**
#include "stm32f10x.h"
#include "stm32f10x_gpio.h"
#include "stm32f10x_rcc.h"
#include "stm32f10x_usart.h"
#include "stm32f10x_adc.h"
#include "stdio.h"
#include "misc.h"
***/
// Now we using HAL lib

#include "main.h"
#include "usbd_def.h"

size_t strlen(const char *s);

// #include "usbd_def.h"
//#define USBD_OK (0U)


#define TRUE  1
#define FALSE 0

extern char g_ADC_Start;


 // const char IOCMD_MagicStr[]="IOCMD:" ;
  const char IOCMD_MagicStr[]="IOWRITE:" ;
#define IOCMD_MagicStr_Len (sizeof(IOCMD_MagicStr)-1)


#define LastIOCMDBufferArray_SIZE 8
#define LastIOCMDBufferArray_MAXLEN 64

uint8_t LastIOCMDBufferArray[LastIOCMDBufferArray_SIZE][LastIOCMDBufferArray_MAXLEN];
uint8_t LastIOCMDBufferLenArray[LastIOCMDBufferArray_SIZE];
uint8_t LastIOCMDBufferArray_Index=0;


GPIO_TypeDef * GetGPIOPortPointerFromNum(int n)
{
    static GPIO_TypeDef *GPIOx[]={GPIOA,GPIOB,GPIOC,GPIOD};
    return GPIOx[n&0x03];
}

void GPIOCMD(uint8_t gpioCMD)
{
    uint16_t GPIOPIN=(gpioCMD>>2)&0x0F;
    GPIOPIN=1<<GPIOPIN;
    HAL_GPIO_WritePin(GetGPIOPortPointerFromNum(gpioCMD>>6), GPIOPIN, gpioCMD&0x1); //GPIO out
}

volatile static int delay_internal_counter=0; 
void delay(int time)
{
  int i;for(i=0;i<time;i++)delay_internal_counter++;
}
void usleep(int us)
{
  int i; for(i=0;i<us;i++)delay(100);
  // Do NOT use HAL_Delay(us); System will be blocked !!!
}





/***
TURN LED ON GPIOCMD=B4  ; TURN LED OFF  GPIOCMD=B5
echo -ne IOWRITE:\\x00\\x$GPIOCMD\\x$(printf %02X $((255-0x$GPIOCMD)))\\xff\\xAA > /dev/ttyACM1; 
***/

void SaveIntoLastIOCMDBuffer(uint8_t* Buf, uint32_t *pLen, uint16_t PointIndex)
{
   if((pLen==NULL)||(Buf==NULL)) return ;
   int len=*pLen; if(len>LastIOCMDBufferArray_MAXLEN)len=LastIOCMDBufferArray_MAXLEN;
   LastIOCMDBufferArray_Index++;
   if(LastIOCMDBufferArray_Index>=LastIOCMDBufferArray_SIZE)LastIOCMDBufferArray_Index=0;
   memcpy(LastIOCMDBufferArray[LastIOCMDBufferArray_Index], Buf, len);
   LastIOCMDBufferLenArray[LastIOCMDBufferArray_Index]=len ;
   return ;
}

uint8_t* GetLastIOCMDBuffer(int index, uint32_t * CmdMemBufLen)
{
   //index=0 mean: last Mem One ;index=1 mean: the pre of last Mem One
   if((index<0)||(index>LastIOCMDBufferArray_SIZE)) return NULL;
   index=LastIOCMDBufferArray_Index-index; //Get Real Mem position
   if(index<0)index+=LastIOCMDBufferArray_SIZE;
   if(CmdMemBufLen)*CmdMemBufLen=LastIOCMDBufferLenArray[index];
   return &LastIOCMDBufferArray[index][0];
}



int8_t IOCMDProcesser_internal(uint8_t* Buf, uint32_t *pLen, uint16_t PointIndex, int CmdMemIndex);

int ProcessDurationAsCallCmd(uint16_t OneBitDuration, int data, uint16_t PointIndex,  int CmdMemIndex)
{
    if(OneBitDuration<0xff00) return FALSE;
//    if(CmdMemIndex>=LastIOCMDBufferArray_SIZE)  return TRUE; // return true ;to avoid taken as GPIOCMD

    int index=(OneBitDuration&0xFF ) + CmdMemIndex;   // +data or &data
    if(index < LastIOCMDBufferArray_SIZE)
    { 
         uint32_t CmdMemBufLen=0;
         uint8_t* CmdMemBuf = GetLastIOCMDBuffer(index, &CmdMemBufLen);
        //index: from CmdBuffer ; +1: mean the upper one even index is 0; +CmdMemIndex: the father deepth
         if(CmdMemBuf)IOCMDProcesser_internal(CmdMemBuf, &CmdMemBufLen, PointIndex, index+1); 
    }
    return TRUE;
}


int8_t IOCMDProcesser_VariousDuration(int DurationByteLen, uint8_t* Buf, uint32_t *pLen, uint16_t PointIndex, int CmdMemIndex)
{
        uint8_t* pDataIn=Buf+IOCMD_MagicStr_Len;
        int Len=*pLen ;  // The first byte is command type
        int CircleTmes=pDataIn[1]*256+pDataIn[2];
        int SampleByteLen=1+DurationByteLen;
        pDataIn+=3;  Len-=3;
        uint8_t* pSampleData=pDataIn;
        while(CircleTmes-->0)
        {  int i;
          pDataIn=pSampleData;
          for(i=0;i<(Len-1)/SampleByteLen;i++) // The Last Byte is Error Checking byte. so  (len-1)
          {
             uint16_t  duration_hight=pDataIn[1]*256+pDataIn[2];
             if(!ProcessDurationAsCallCmd(duration_hight, pDataIn[0], PointIndex, CmdMemIndex))
             {
                GPIOCMD(pDataIn[0]);
                uint32_t delay_time=duration_hight;
                if(DurationByteLen==4)delay_time=delay_time*256*256+pDataIn[3]*256+pDataIn[4];
                delay(delay_time) ;
             }
             pDataIn+=SampleByteLen;
          }
        }

}

/*
typedef enum{HAL_OK=0x00U, HAL_ERROR=0x01U, HAL_BUSY=0x02U, HAL_TIMEOUT=0x03U}HAL_StatusTypeDef;
//typedef enum{ USBD_OK   = 0U, USBD_BUSY,  USBD_FAIL,} USBD_StatusTypeDef;
#define  USBD_OK   0
#define  USBD_BUSY 1
#define  USBD_FAIL 2

struct UART_HandleTypeDef;
extern struct  UART_HandleTypeDef huart1,huart2,huart3;
HAL_StatusTypeDef HAL_UART_Transmit(struct UART_HandleTypeDef *huart, uint8_t *pData, uint16_t Size, uint32_t Timeout);
*/

int8_t IOCMDProcesser_FixBitDuration(uint8_t* Buf, uint32_t *pLen, uint16_t PointIndex, int CmdMemIndex)
{
  int Len=*pLen;
  uint8_t* pDataIn=Buf+IOCMD_MagicStr_Len;
  Len-=IOCMD_MagicStr_Len;
  int i;

        uint8_t gpioCMD=pDataIn[1];
        int BitPerSample=(1<<(gpioCMD&0x03));
        int CircleTmes=pDataIn[2]*256+pDataIn[3];
        int DurationArrayLen=pDataIn[4];
        uint16_t *pDurationArray=(uint16_t *)((uint8_t*)pDataIn+5);
        int HeaderLen=5+DurationArrayLen *2; //OneBit 2 status 0 or 1; 1 status 2bytes
        pDataIn+=HeaderLen;  Len-=HeaderLen;
//        uint16_t OneBitDuration[2];
//          OneBitDuration[0]=pDataIn[4]*256+pDataIn[5] ;
//          OneBitDuration[1]=pDataIn[6]*256+pDataIn[7] ;
        uint16_t * OneBitDuration=pDurationArray;
        uint16_t SampleBitMask=((1<<BitPerSample) -1 );
        GPIO_TypeDef * GPIOPort=GetGPIOPortPointerFromNum(gpioCMD);
        uint16_t GPIOPIN=(gpioCMD>>2)&0x0F;
        GPIOPIN=1<<GPIOPIN;
        while(CircleTmes-->0)
        {  int i,bit;
          for(i=0;i<(Len-1);i++) // The Last Byte is Error Checking byte. so  (len-1)
          {
//char buffer[200];sprintf("i=%d Len=%d DurationArrayLen=%d SampleBitMask=%d pDataIn[i]=%d \n",i, Len, DurationArrayLen, SampleBitMask, pDataIn[i]); puts(buffer);printf(buffer);
//USARTSend(buffer,strlen(buffer));
//while(CDC_Transmit_FS(buffer,strlen(buffer),1) == USBD_BUSY);

            uint8_t Data=pDataIn[i];
            for(bit=0;bit<8;bit+=BitPerSample) 
            {  
               uint8_t high_low=Data & SampleBitMask;
               if(high_low>=DurationArrayLen) continue;
               if(!ProcessDurationAsCallCmd(OneBitDuration[high_low], high_low, PointIndex, CmdMemIndex))
               {
printf("gpioCMD=%x, GPIOPIN=%x, high_low=%x, CircleTmes=%d,i=%d,bit=%d \n",GPIOPIN, high_low, CircleTmes,i,bit);
                  HAL_GPIO_WritePin(GPIOPort, GPIOPIN, high_low); //GPIO out
                  delay(OneBitDuration[high_low]); 
               }
               Data>>=BitPerSample;  
            }
          }
        }//end while

}

int8_t IOCMDProcesser_internal(uint8_t* Buf, uint32_t *pLen, uint16_t PointIndex, int CmdMemIndex)
{
  int Len=*pLen;
  uint8_t* pDataIn=Buf+IOCMD_MagicStr_Len;
  Len-=IOCMD_MagicStr_Len;
  int i;
  switch(pDataIn[0])
  {
    case 0x32: 
      IOCMDProcesser_FixBitDuration(Buf, pLen, PointIndex, CmdMemIndex);
      break;
    case 0x33: // various Bit Duration
      IOCMDProcesser_VariousDuration(2, Buf, pLen, PointIndex, CmdMemIndex);
      break;
    case 0x34: // 32Bit Duration
      IOCMDProcesser_VariousDuration(4, Buf, pLen, PointIndex, CmdMemIndex);
      break;
    default:break;
  }
}

int8_t IOCMDProcesser(uint8_t* Buf, uint32_t *pLen, uint16_t PointIndex)
{
  int Len=*pLen;
  uint8_t* pDataIn=Buf+IOCMD_MagicStr_Len;
  Len-=IOCMD_MagicStr_Len;
  int i,sum=0;  for(i=0;i<Len;i++)sum+=pDataIn[i]; if(sum%256!=0) return; //Error Checking
  if(Len<=6)return;

  int8_t rv = IOCMDProcesser_internal(Buf, pLen, PointIndex, 0);

  SaveIntoLastIOCMDBuffer(Buf, pLen, PointIndex); //call from Data In
  return ;
}

 int GPIOCmd_wait_usleep_time=0;

int8_t SingleByteGPIOCmd(uint8_t GPIOCmd)
{
    //uint8_t GPIOCmd=Buf[i+1];
    int GPIOPORT=(GPIOCmd>>6)%4;
    static GPIO_TypeDef *GPIOx[]={GPIOA,GPIOB,GPIOC,GPIOD};
    uint16_t GPIOPIN=(GPIOCmd>>2)&0x0F;
    GPIOPIN=1<<GPIOPIN;
    int GPIOONOFF=GPIOCmd&0x1;
    HAL_GPIO_WritePin(GPIOx[GPIOPORT], GPIOPIN, GPIOONOFF); //GPIO out
    usleep(GPIOCmd_wait_usleep_time);
    return (USBD_OK);
}

uint8_t  AllData_is_IOCMD_Mode=0;


int8_t AllDataIOCMDModeProcessor(uint8_t* Buf, uint32_t *pLen, uint16_t index)
{
   int len=*pLen;  
   int i=0;for(;i<len;i++)
   {
      uint8_t cmd=Buf[i];
      if(cmd==0xFF){  AllData_is_IOCMD_Mode=0; return  (USBD_OK);} // turn AllIOCmdMode Off
      SingleByteGPIOCmd(cmd);
   }
  // turn AllData_is_IOCMD_Mode off
  //if(strncmp(Buf,"IOCMD_OFF",*pLen)==0)  AllData_is_IOCMD_Mode=0;

  return (USBD_OK);

}


char UartSendDataOut_Buf[1024];
int  UartSendDataOut_Buf_Len=0;
//static 
void UartSendDataOut(const unsigned char *buffer, int len, int UartIndex )
{
   if(len>sizeof(UartSendDataOut_Buf)-UartSendDataOut_Buf_Len)
         len=sizeof(UartSendDataOut_Buf)-UartSendDataOut_Buf_Len;
   strncpy(&UartSendDataOut_Buf[UartSendDataOut_Buf_Len],buffer,len);
   UartSendDataOut_Buf_Len+=len;
}

CharToHex(uint8_t ch, char *buffer)
{  
   uint8_t c=ch>>4;
   if(c<=9) c+='0';else c+='A'-10; buffer[0]=c;
   c=ch&0x0F;
   if(c<=9) c+='0';else c+='A'-10; buffer[1]=c;
}

StrToHex(uint8_t * str, int Len, char *buffer)
{  
   while(Len-->0){
     CharToHex(*str++, buffer);buffer+=2;
   }
}




// 1: is IOCMD, 0: NOT, 2:Should Read more data to check
int NextDataInBuffer_is_IOCMD(uint8_t* Buf, int Len, int *pParsedLen )
{
  //const char *MagicStr="IOWRITE:";
  //static int MagicStrLen=-1; if(MagicStrLen<0)MagicStrLen=strlen(MagicStr);

  int DataRemainLen=Len;

  if(Len<IOCMD_MagicStr_Len){
    if(strncmp(Buf,IOCMD_MagicStr,Len)!=0)return 0;
    if(pParsedLen)*pParsedLen=Len; 
    return 2; // need more data
  }
  else{
    if(strncmp(Buf,IOCMD_MagicStr,IOCMD_MagicStr_Len)!=0)return 0;
    DataRemainLen-=IOCMD_MagicStr_Len;
  }
  int nChIndexInBuf=Len-DataRemainLen; 

  if(pParsedLen)*pParsedLen=Len-DataRemainLen; //preset for return 2 0 ;

   if(DataRemainLen<4)return 2;

  if(Buf[nChIndexInBuf]==1) //  1:MotorCMD
  {  DataRemainLen--;
     if(DataRemainLen<3)return 2; // Need More Data
     DataRemainLen-=3;
     if(pParsedLen)*pParsedLen=Len-DataRemainLen;
     return 1;
  }

  if(Buf[nChIndexInBuf]!=0) return 0;  DataRemainLen-- ;  // Not 0:IOCMD or 1:MotorCMD
   if(DataRemainLen<3)return 2;
  if(Buf[nChIndexInBuf+1]+Buf[nChIndexInBuf+2]!=255) return 0; DataRemainLen-=2 ;
   if(DataRemainLen<1)return 2;
  if(Buf[nChIndexInBuf+3]!=0xff)return 0; DataRemainLen-- ;

  if(pParsedLen)*pParsedLen=Len-DataRemainLen;

  return 1;
}


//typedef struct USBD_HandleTypeDef{int resevered[16]; }USBD_HandleTypeDef;  //from  "usbd_def.h"
extern USBD_HandleTypeDef hUsbDeviceFS;


uint8_t  IOCMD_PrePkgBuffer_Channel2[16];
uint8_t  * IOCMD_PrePkgBuffer[3]={0,0,&IOCMD_PrePkgBuffer_Channel2[0]};
uint8_t  Size_of_IOCMD_PrePkgBuffer[3]={0,0,sizeof(IOCMD_PrePkgBuffer_Channel2)};
uint8_t  Len_in_IOCMD_PrePkgBuffer[3]={0,0,0};


//call from usbd_cdc_if.c

int8_t CDC_Receive_FS(uint8_t* Buf, uint32_t *pLen, uint16_t index)
{
   if((index<=1)||(index>2))  return CDC_Receive_FS__MovedToMain(Buf, pLen, index);
  //temply ACM0 also can be used as GPIO writing, to avoid multi-thread conflit with ACM1

  // ACM1
  USBD_CDC_SetRxBuffer(&hUsbDeviceFS, &Buf[0]);
  USBD_CDC_ReceivePacket(&hUsbDeviceFS, index);
 // HAL_UART_Transmit_DMA((index < 2) ? ctx.uart1.huart : ctx.uart2.huart, Buf, *pLen);
 // return (USBD_OK);


  if(AllData_is_IOCMD_Mode) return AllDataIOCMDModeProcessor(Buf, pLen, index);
     

  int nLenInCDCBuffer=*pLen;
  //const char *MagicStr="IOWRITE:";
  //static int MagicStrLen=-1; if(MagicStrLen<0)MagicStrLen=strlen(MagicStr);
//  char buffer[500] = {'\0'};


  // we only support channel 2 to save memory 
  IOCMD_PrePkgBuffer[2]=&IOCMD_PrePkgBuffer_Channel2[0];
  Size_of_IOCMD_PrePkgBuffer[2]=sizeof(IOCMD_PrePkgBuffer_Channel2);

  if(index>sizeof(Size_of_IOCMD_PrePkgBuffer)) return USBD_OK ;//something wrong

  uint8_t MergedBuffer[16+64];
  if(Len_in_IOCMD_PrePkgBuffer[index]>0) {
     memcpy(&MergedBuffer[0], IOCMD_PrePkgBuffer[index],Len_in_IOCMD_PrePkgBuffer[index]) ;
     memcpy(&MergedBuffer[Len_in_IOCMD_PrePkgBuffer[index]], Buf,nLenInCDCBuffer);
     Buf=&MergedBuffer[0];    nLenInCDCBuffer+=Len_in_IOCMD_PrePkgBuffer[index];
  }

/**
  if(( nLenInCDCBuffer>=IOCMD_MagicStr_Len)&&(strncmp(Buf,IOCMD_MagicStr,IOCMD_MagicStr_Len)==0))
     return IOCMDProcesser(Buf, &nLenInCDCBuffer, index );
  else if((index==0) || 
        ( nLenInCDCBuffer<=IOCMD_MagicStr_Len)||(strncmp(Buf,MagicStr,IOCMD_MagicStr_Len)!=0))
  {   //HAL_UART_Transmit_DMA((index < 2) ? ctx.uart1.huart : ctx.uart2.huart, Buf, nLenInCDCBuffer);
       return (USBD_OK);  }
***/

  int nChIndexInBuf=0;  int nRemainLenInBuf=nLenInCDCBuffer;
  while(nChIndexInBuf < nLenInCDCBuffer)
  { 
    int ParsedLen=0;
    int bCmdCheck=NextDataInBuffer_is_IOCMD(&Buf[nChIndexInBuf], nRemainLenInBuf, &ParsedLen);
    if(bCmdCheck==0){ // Usart Data
      Len_in_IOCMD_PrePkgBuffer[index]=0;
      HAL_UART_Transmit_DMA(GetUARTHandle(index), Buf, ParsedLen);
      nChIndexInBuf+=ParsedLen; nRemainLenInBuf-=ParsedLen;
    }
    else if(bCmdCheck==1)
    {
          Len_in_IOCMD_PrePkgBuffer[index]=0;  // Must Clear Last Package Tail
	  //DATA for IO   ttyACM1
	  //int i=IOCMD_MagicStr_Len;
	  int i=nChIndexInBuf+IOCMD_MagicStr_Len;
	  {
	    if(Buf[i]==1){IOWRITE_Motor_Step_Cmd(&Buf[i]); break; }

	    if(Buf[i]!=0) break;
	    if(Buf[i+1]+Buf[i+2]!=255) break;
	    if(Buf[i+3]!=0xff) break;
	    

            if(Buf[i+1]==0xFE){nRemainLenInBuf=nLenInCDCBuffer-(i+4);
                   return IOCMDProcesser(&Buf[i+4],&nRemainLenInBuf,index);}

	    if (Buf[i+1]==0xFF) g_ADC_Start=0;
	    else if (Buf[i+1]==0xAD) g_ADC_Start=1;
	    else if (Buf[i+1]==0xAA) AllData_is_IOCMD_Mode=1;

	    SingleByteGPIOCmd(Buf[i+1]);
	  }
       nChIndexInBuf+=ParsedLen; nRemainLenInBuf-=ParsedLen;
   }else if(bCmdCheck==2) { // Wait for next package
      int nCpyLen=nRemainLenInBuf;  
      int MaxCopyLen=Size_of_IOCMD_PrePkgBuffer[index]-Len_in_IOCMD_PrePkgBuffer[index];
      if(nCpyLen>MaxCopyLen){
          //printf("Buffer is not enough,lose some data!");
          nCpyLen=MaxCopyLen ;
      }
      memcpy(&IOCMD_PrePkgBuffer[index][Len_in_IOCMD_PrePkgBuffer[index]],&Buf[nChIndexInBuf],nCpyLen);
      Len_in_IOCMD_PrePkgBuffer[index]+=nCpyLen;
      break;     
   }
    nChIndexInBuf++;nRemainLenInBuf--;
  }
  return (USBD_OK);
}



