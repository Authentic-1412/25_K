#include "stm32f10x.h"                  // Device header
#include "LED.h"
#include "Delay.h"
#include "Timer.h"
#include "DebugSerial.h"
#include "Motor.h"
#include "Encoder.h"
#include "MPU6050.h"
#include "Beep.h"
#include "K230.h"
#include "math.h"

#define EPSION 0.0001
volatile float EncoderCnt, EncoderLeft, EncoderRight;
volatile uint8_t StopFlag = 0;       // 停止标志

volatile float LeftTarget, LeftActual, LeftOut;			    //目标值，实际值，输出值
volatile float LeftKp = 0.9, LeftKi = 0.1, LeftKd = 0.01;	//比例项，积分项，微分项的权重
volatile float LeftError0, LeftError1, LeftErrorInt;		//本次误差，上次误差，误差积分

volatile float RightTarget, RightActual, RightOut;			//目标值，实际值，输出值
volatile float RightKp = 0.9, RightKi = 0.1, RightKd = 0.01;//比例项，积分项，微分项的权重
volatile float RightError0, RightError1, RightErrorInt;		//本次误差，上次误差，误差积分

int main(void)
{
	LED_Init();
	Serial_Init();
	Motor_Init();
	Encoder_Init();
	MPU6050_Init();
	Beep_Init();
	K230_Init();
	
	Timer_Init(); //定时器初始化，定时中断时间1/100s
	
	LeftTarget = 60;
	RightTarget = 60;
	
	while (1)
	{	
		Serial_Printf("%f,%f,%f,%f,%f,%f\r\n", LeftTarget, LeftActual, LeftOut,
									RightTarget, RightActual, RightOut);
		
//		if( EncoderCnt >= 2180 && StopFlag == 0 )
//		{
//			StopFlag = 1;
//			LeftTarget = 0;
//			RightTarget = 0;
//			LeftMotor_SetPWM(0);
//			RightMotor_SetPWM(0);
//			break;
//		}
	}
	
//	while(1);  //停止后死循环
}

void TIM1_UP_IRQHandler(void)
{
	/*定义静态变量（默认初值为0，函数退出后保留值和存储空间）*/
	static uint16_t Count;		//用于计次分频
	
	if (TIM_GetITStatus(TIM1, TIM_IT_Update) == SET)
	{
		//频率为100Hz 即每1/100s进一次中断

		/*计次分频*/
		Count ++;				//计次自增
		if (Count >= 4)		//如果计次4次，则if成立，即if每隔40ms进一次
		{
			Count = 0;			//计次清零，便于下次计次
			
			/*获取实际速度值*/
			/*此值正比于速度，所以可以表示速度，但它的单位并不是速度的标准单位*/
			/*此处每隔40ms获取一次计次值增量，电机旋转一周的计次值增量约为1040*/
			/*因此如果想转换为标准单位，比如转/秒*/
			/*则可将此句代码改成LeftActual = LeftEncoder_Get() / 1040.0 / 0.001;*/
//			EncoderLeft = LeftEncoder_Get();
//			EncoderRight = RightEncoder_Get();
			LeftActual = LeftEncoder_Get() / 4.0;   // 读取编码器值（很快）
            RightActual = RightEncoder_Get() / 4.0;
//			EncoderCnt += ( EncoderLeft + EncoderRight ) / 2.0;
			
			/*获取本次误差和上次误差*/
			LeftError1 = LeftError0;			//获取上次误差
			LeftError0 = LeftTarget - LeftActual;	//获取本次误差，目标值减实际值，即为误差值
			RightError1 = RightError0;			
			RightError0 = RightTarget - RightActual;
			
			/*误差积分（累加）*/
			/*如果Ki不为0，才进行误差积分，这样做的目的是便于调试*/
			/*因为在调试时，我们可能先把Ki设置为0，这时积分项无作用，误差消除不了，误差积分会积累到很大的值*/
			/*后续一旦LeftKi不为0，那么因为误差积分已经积累到很大的值了，这就导致积分项疯狂输出，不利于调试*/
			if (fabs(LeftKi) > EPSION)				//如果Ki不为0
			{
				LeftErrorInt += LeftError0;		//进行误差积分
			}
			else						//否则
			{
				LeftErrorInt = 0;			//误差积分直接归0
			}
			if (fabs(RightKi) > EPSION)				//如果Ki不为0
			{
				RightErrorInt += RightError0;		//进行误差积分
			}
			else						//否则
			{
				RightErrorInt = 0;			//误差积分直接归0
			}
			
			/*PID计算*/
			/*使用位置式PID公式，计算得到输出值*/
			LeftOut = LeftKp * LeftError0 + LeftKi * LeftErrorInt + LeftKd * (LeftError0 - LeftError1);
			RightOut = RightKp * RightError0 + RightKi * RightErrorInt + RightKd * (RightError0 - RightError1);
			
			/*输出限幅*/
			if (LeftOut > 100) {LeftOut = 100;}		//限制输出值最大为100
			if (LeftOut < -100) {LeftOut = -100;}	//限制输出值最小为100
			
			if (RightOut > 100) {RightOut = 100;}		//限制输出值最大为100
			if (RightOut < -100) {RightOut = -100;}	//限制输出值最小为100
			
			/*执行控制*/
			/*输出值给到电机PWM*/
			/*因为此函数的输入范围是-100Hz~100Hz，所以上面输出限幅*/
			LeftMotor_SetPWM(LeftOut);
			RightMotor_SetPWM(RightOut);
		}
		
		TIM_ClearITPendingBit(TIM1, TIM_IT_Update);
	}
}
