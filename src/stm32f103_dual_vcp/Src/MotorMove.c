

extern  int GPIOCmd_wait_usleep_time;
static int usleep_time=2000, usleep_time2=2000 ;

unsigned char phaseCmd[4][4];

char SingleByteGPIOCmd(unsigned char GPIOCmd);


move_xyze_one_step(int X,int Y,int Z,int E)
{
   // X Y Z E must be one of    1 , 0 , -1

    int XYZE[4]={X,Y,Z,E};   

    static int lastPhase[]={0,0,0,0};
    int Phase[4];   
    
    int i=0;
    for(i=0;i<4;i++)
      Phase[i]=(lastPhase[i]+XYZE[i]+16)%4;  //+16 because XYZE maybe -1
    
    for(i=0;i<4;i++)
      if(XYZE[i])SingleByteGPIOCmd(phaseCmd[i][Phase[i]]);
    usleep(usleep_time2);

    for(i=0;i<4;i++)
      if(XYZE[i])SingleByteGPIOCmd(phaseCmd[i][lastPhase[i]]+1); // +1 //Set level to high
    for(i=0;i<4;i++)
      lastPhase[i]=Phase[i];

    //usleep(usleep_time);  // Sleep at while loop in out
}





Check_Destinations_Arrive(int START, int TARGET, int CURRENT)
{

  if ( (( TARGET >= START ) && ( CURRENT >= TARGET )) ||
     ( ( TARGET <= START ) && ( CURRENT <= TARGET ) ) )
     return 0 ;
  else
     return 1;
 

}

void UartSendDataOut(const unsigned char *buffer, int len, int UartIndex );

Motor_Step_Cmd( int  STEP_X, int STEP_Y, int STEP_Z, int STEP_E, int reseved )
{
   // printf("X=%d Y=%d Z=%d E=%d \n",  STEP_X, STEP_Y, STEP_Z, STEP_E );
   move_xyze_one_step( STEP_X, STEP_Y, STEP_Z, STEP_E ) ;

  return 1; //success
}

Motor_Move_To__FromShellCode(int TARGET_X,int TARGET_Y,int TARGET_Z,int TARGET_E)
{

  int X_PHASE, Y_PHASE, Z_PHASE, E_PHASE,  X, Y, Z, E,  STEP_X, STEP_Y, STEP_Z, STEP_E ;
  X_PHASE=0; Y_PHASE=0; Z_PHASE=0; E_PHASE=0; X=0; Y=0; Z=0; E=0  ;

  //read X_PHASE Y_PHASE Z_PHASE E_PHASE  X Y Z E < /tmp/motor_phase.txt

  int STRAT_X, STRAT_Y, STRAT_Z, STRAT_E ;
  STRAT_X=X; STRAT_Y=Y; STRAT_Z=Z; STRAT_E=E;
  //echo STRAT_X=$X STRAT_Y=$Y STRAT_Z=$Z STRAT_E=$E;

  int DIRECTION_X=(( TARGET_X>=X?1:-1)) ;
  int DIRECTION_Y=(( TARGET_Y>=Y?1:-1)) ;
  int DIRECTION_Z=(( TARGET_Z>Z?1:(TARGET_Z==Z?0:-1) )) ;
  int DIRECTION_E=(( TARGET_E>=E?1:-1)) ;

  int DISTANCE_X=(( TARGET_X>X?TARGET_X-X:X-TARGET_X )) ;
  int DISTANCE_Y=(( TARGET_Y>Y?TARGET_Y-Y:Y-TARGET_Y )) ;
  int DISTANCE_Z=(( TARGET_Z>Z?TARGET_Z-Z:Z-TARGET_Z )) ;
  int DISTANCE_E=(( TARGET_E>E?TARGET_E-E:E-TARGET_E )) ;
  int MAX_DISTANCE=(( DISTANCE_X>DISTANCE_Y?DISTANCE_X:DISTANCE_Y )) ;
      MAX_DISTANCE=(( MAX_DISTANCE>DISTANCE_Z?MAX_DISTANCE:DISTANCE_Z )) ;
      MAX_DISTANCE=(( MAX_DISTANCE>DISTANCE_E?MAX_DISTANCE:DISTANCE_E )) ;
  if(MAX_DISTANCE < 1 ) MAX_DISTANCE=1;

  float X_FLOAT, Y_FLOAT, Z_FLOAT, E_FLOAT;  int  NEW_X, NEW_Y, NEW_Z, NEW_E  ;
  X_FLOAT=X; Y_FLOAT=Y; Z_FLOAT=Z; E_FLOAT=E;

    X_FLOAT=(X_FLOAT + 1.0*(TARGET_X -(STRAT_X))/MAX_DISTANCE) ;
    Y_FLOAT=(Y_FLOAT + 1.0*(TARGET_Y -(STRAT_Y))/MAX_DISTANCE) ;
    Z_FLOAT=(Z_FLOAT + 1.0*(TARGET_Z -(STRAT_Z))/MAX_DISTANCE) ;
    E_FLOAT=(E_FLOAT + 1.0*(TARGET_E -(STRAT_E))/MAX_DISTANCE) ;

  int CONTINNUE_ERROR_COUNT=0 ;
  int STEP_COUNT=0 ;
  while ( CONTINNUE_ERROR_COUNT < 50 ) {
    // #if [ $TARGET_X = $X ] && [ $TARGET_Y = $Y ] && [ $TARGET_Z = $Z ] ;then break ;fi
    if  ( 0==Check_Destinations_Arrive( STRAT_X, TARGET_X, X ) && 
         0==Check_Destinations_Arrive( STRAT_Y, TARGET_Y, Y ) && 
         0==Check_Destinations_Arrive( STRAT_Z, TARGET_Z, Z ) && 
         0==Check_Destinations_Arrive( STRAT_E, TARGET_E, E ))  break; 


    STEP_COUNT++;


    NEW_X=(X_FLOAT+0.1*DIRECTION_X)/1 ;
    NEW_Y=(Y_FLOAT+0.1*DIRECTION_Y)/1 ;
    NEW_Z=(Z_FLOAT+0.1*DIRECTION_Z)/1 ;
    NEW_E=(E_FLOAT+0.1*DIRECTION_E)/1 ;

    char * StepInfo="";
    //printf(buffer,"X=%d->%d Y=%d->%d Z=%d->%d E=%d->%d %d‰ %s\n", STRAT_X,NEW_X, STRAT_Y,NEW_Y, STRAT_Z,NEW_Z, STRAT_E,NEW_E,  ((STEP_COUNT*1000/MAX_DISTANCE)) ,StepInfo);
   
    STEP_X=(( (NEW_X > X)*2 -(NEW_X != X)  )) ;
    // ## 1 when >0   0 when =0  -1 when <0 
    STEP_Y=(( (NEW_Y > Y)*2 -(NEW_Y != Y)  )) ;
    STEP_Z=(( (NEW_Z > Z)*2 -(NEW_Z != Z)  )) ;
    STEP_E=(( (NEW_E > E)*2 -(NEW_E != E)  )) ;

    if (( STEP_X == 0 ) && ( STEP_Y == 0 ) && ( STEP_Z == 0 ) && ( STEP_E == 0 )) break ;

    int PRINT_MOTOR_CMD=0;
    int Motor_Step_Fail=0;
    if (PRINT_MOTOR_CMD) ; //echo Motor_Step_Cmd $STEP_X $STEP_Y $STEP_Z $STEP_E 
    else if (! Motor_Step_Cmd( STEP_X, STEP_Y, STEP_Z, STEP_E, 0 ))
        Motor_Step_Fail=1;
    if (! Motor_Step_Fail) {
      X=((X+STEP_X));Y=((Y+STEP_Y));Z=((Z+STEP_Z));E=((E+STEP_E));

      X_FLOAT=X_FLOAT + 1.0*(TARGET_X -(STRAT_X))/MAX_DISTANCE ;
      Y_FLOAT=Y_FLOAT + 1.0*(TARGET_Y -(STRAT_Y))/MAX_DISTANCE ;
      Z_FLOAT=Z_FLOAT + 1.0*(TARGET_Z -(STRAT_Z))/MAX_DISTANCE ;
      E_FLOAT=E_FLOAT + 1.0*(TARGET_E -(STRAT_E))/MAX_DISTANCE ;
      //printf("X=%f Y=%f Z=%f E=%f \n", X_FLOAT,Y_FLOAT,Z_FLOAT,E_FLOAT);

      CONTINNUE_ERROR_COUNT=0;
    }
    else
      CONTINNUE_ERROR_COUNT++;
    
     usleep(usleep_time);

    //#One Step is 0.025mm ( is 0.01mm in Z)
  }

//#   Motor_Stop_All_Pluse_Level

   return CONTINNUE_ERROR_COUNT;

}

put_word(const char*str)
{
  while(str&&*str)fputc(*str++,(void*)0);
}

IOWRITE_Motor_Step_Cmd(unsigned char * Buf)
{
  static int X=0,Y=0,Z=0,E=0;
  if(Buf[0]!=1) return ;
  int CmdType=(Buf[1]>>4);
  int Value=((Buf[1]&0x0F)*256+Buf[2])*256+Buf[3];
  int MAXVAL=((0xFF &0x0F)*256 +0xFF )*256+0xFF    +1  ;
  if(Value>MAXVAL/2)Value-=MAXVAL;
  int SetAxisPin_CmdType_Begin=8;
  int SetAxisPin_CmdType_End=SetAxisPin_CmdType_Begin+4-1;

  if(CmdType==1)
  {  X=Value ;

     Motor_Move_To__FromShellCode(X,Y,Z,E);
     X=Y=Z=E=0 ;

     static  int LED_C13=0;   LED_C13++; LED_C13 &=1;
     SingleByteGPIOCmd( (((2<<4)+13)<<2)+LED_C13 );
  }    
  else if(CmdType==2) Y=Value ;
  else if(CmdType==3) Z=Value ;
  else if(CmdType==4) E=Value ;
  else if(CmdType==5) usleep_time=Value*10 ;
  else if(CmdType==6) usleep_time2=Value*10 ;
  else if(CmdType==7) GPIOCmd_wait_usleep_time=Value*1 ;
  
  else if((CmdType>=SetAxisPin_CmdType_Begin)&&(CmdType<=SetAxisPin_CmdType_End)){
     CmdType-=SetAxisPin_CmdType_Begin;
     int xyze=CmdType; unsigned char GPIOPort=(Buf[1]&0x03);
     phaseCmd[xyze][0]=(GPIOPort<<6)||((Buf[2]>>2)&0x3C);
     phaseCmd[xyze][1]=(GPIOPort<<6)||((Buf[2]<<2)&0x3C);
     phaseCmd[xyze][2]=(GPIOPort<<6)||((Buf[3]>>2)&0x3C);
     phaseCmd[xyze][3]=(GPIOPort<<6)||((Buf[3]<<2)&0x3C);
  }
  
}

