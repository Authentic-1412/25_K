#include "stm32f10x.h"                  // Device header
#include "MPU6050_Reg.h"

#define MPU6050_ADDRESS 	0xD0

void MPU6050_WaiteEvent(I2C_TypeDef* I2Cx, uint32_t I2C_EVENT)
{
	uint32_t Timeout;
	Timeout = 10000; //超时退出机制 防止程序意外卡死
	while(I2C_CheckEvent(I2Cx, I2C_EVENT) != SUCCESS) //等待EV5事件发生
	{
		Timeout --;
		if(Timeout == 0) break; //在实际项目中 若想让代码更加完善 在此处可做一些相应的错误处理操作
		//如打印错误日志 进行系统复位 或者说如果项目涉及危险的机械结构则评估是否进行紧急停机操作这样代码更加健全安全
	}
}

void MPU6050_WriteReg(uint8_t RegAddress, uint8_t Data) //指定地址写寄存器
{
	I2C_GenerateSTART(I2C2, ENABLE);
	MPU6050_WaiteEvent(I2C2, I2C_EVENT_MASTER_MODE_SELECT); //等待EV5事件发生
	
	I2C_Send7bitAddress(I2C2, MPU6050_ADDRESS, I2C_Direction_Transmitter); //发送数据自带接收应答的过程 若应答错误 硬件会通过标志位和中断提醒
	MPU6050_WaiteEvent(I2C2, I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED); //等待EV6事件发生
	
	I2C_SendData(I2C2, RegAddress);
	MPU6050_WaiteEvent(I2C2, I2C_EVENT_MASTER_BYTE_TRANSMITTING); //等待EV8事件发生 由主机发送序列图可知 此处while循环不会等很久
	
	I2C_SendData(I2C2, Data);
	MPU6050_WaiteEvent(I2C2, I2C_EVENT_MASTER_BYTE_TRANSMITTED); //等待EV8_2事件发生
	
	I2C_GenerateSTOP(I2C2, ENABLE);
}

uint8_t MPU6050_ReadReg(uint8_t RegAddress) //指定地址读寄存器
{
	uint8_t Data;

	I2C_GenerateSTART(I2C2, ENABLE);
	MPU6050_WaiteEvent(I2C2, I2C_EVENT_MASTER_MODE_SELECT); //等待EV5事件发生
	
	I2C_Send7bitAddress(I2C2, MPU6050_ADDRESS, I2C_Direction_Transmitter); //发送数据自带接收应答的过程 若应答错误 硬件会通过标志位和中断提醒
	MPU6050_WaiteEvent(I2C2, I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED); //等待EV6事件发生
	
	I2C_SendData(I2C2, RegAddress);
	//等待EV8_2事件发生 即等待数据发送完成 防止下面重复起始造成数据截断
	//实际用I2C_EVENT_MASTER_BYTE_TRANSMITTING 即等待EV8事件发生也不会发生数据截断 当重复起始时还有数据正在传输 则会等数据传输完再起始
	MPU6050_WaiteEvent(I2C2, I2C_EVENT_MASTER_BYTE_TRANSMITTED);
	
	I2C_GenerateSTART(I2C2, ENABLE);
	MPU6050_WaiteEvent(I2C2, I2C_EVENT_MASTER_MODE_SELECT); //等待EV5事件发生
	
	I2C_Send7bitAddress(I2C2, MPU6050_ADDRESS, I2C_Direction_Receiver); //改为读的模式
	MPU6050_WaiteEvent(I2C2, I2C_EVENT_MASTER_RECEIVER_MODE_SELECTED); //等待EV6事件发生 注意此处是接收EV6 和上面的不一样
	
	//意思就是说，应答位比数据位先发送过来，让你选择是否要停止，选择停止后，会发送完此应答位后面的一个数据位才会停止
	I2C_AcknowledgeConfig(I2C2, DISABLE); //设置主机给非应答
	I2C_GenerateSTOP(I2C2, ENABLE); //申请终止条件
	
	MPU6050_WaiteEvent(I2C2, I2C_EVENT_MASTER_BYTE_RECEIVED); //等待EV7事件发生 即接收寄存器非空 之后才可以读取数据
	Data = I2C_ReceiveData(I2C2); //读出指定寄存器的值
	
	I2C_AcknowledgeConfig(I2C2, ENABLE); //最后给ACK置回1 保证默认状态下ACK就是1 给从机应答
	
	return Data;
}

void MPU6050_Init(void)
{
	//硬件I2C初始化
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_I2C2, ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
	
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_OD; //配置为复用开漏输出模式 也可以输入
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10 |GPIO_Pin_11;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOB, &GPIO_InitStructure);
	
	I2C_InitTypeDef I2C_InitStructure;
	I2C_InitStructure.I2C_Ack = I2C_Ack_Enable;
	I2C_InitStructure.I2C_AcknowledgedAddress = I2C_AcknowledgedAddress_7bit; //作为从机使用 响应几位的地址
	I2C_InitStructure.I2C_ClockSpeed = 50000; //配置为50k 最大不超过400k 数值越大 通讯速度越快
	I2C_InitStructure.I2C_DutyCycle = I2C_DutyCycle_2; //时钟占空比 此参数只有在时钟频率大于100kHz 即进入到快速状态时才有用 在小于100kHz的标准速度下占空比是固定的1：1
	I2C_InitStructure.I2C_Mode = I2C_Mode_I2C;
	I2C_InitStructure.I2C_OwnAddress1 = 0x00; //作为从机使用 用于指定自身的地址 方便别的主机呼叫它 与上面的I2C_AcknowledgedAddress参数要一致
	I2C_Init(I2C2, &I2C_InitStructure);
	
	I2C_Cmd(I2C2, ENABLE); //使能I2C2
	
	//初始化MPU6050第一步 配置电源管理寄存器
	MPU6050_WriteReg(MPU6050_PWR_MGMT_1, 0x01); //解除睡眠 选择陀螺仪时钟
	MPU6050_WriteReg(MPU6050_PWR_MGMT_2, 0x00); //6个轴均不待机
	
	MPU6050_WriteReg(MPU6050_SMPLRT_DIV, 0x09); //配置采样率分频 此参数决定了数据输出的快慢 值越小越快 这里给10分频
	MPU6050_WriteReg(MPU6050_CONFIG, 0x06); //配置寄存器 外部同步不需要 数字低通滤波器给110 即最平滑的滤波
	MPU6050_WriteReg(MPU6050_GYRO_CONFIG, 0x18); //陀螺仪配置寄存器 前三位是自测使能(手册漏写了) 满量程选最大
	MPU6050_WriteReg(MPU6050_ACCEL_CONFIG, 0x18); //加速度计配置寄存器 满量程选最大 高通滤波器用不到
}

uint8_t MPU6050_GetID(void)
{
	return MPU6050_ReadReg(MPU6050_WHO_AM_I);
}

//这里用指针实现函数返回多参数值
//函数逻辑：分别读取6个轴数据寄存器的高位和低位 拼接为16位的数据 再通过指针变量返回
void MPU6050_GetData(int16_t *AccX, int16_t *AccY, int16_t *AccZ,
						int16_t *GyroX, int16_t *GyroY, int16_t *GyroZ)
{
	uint8_t DataH, DataL;
	
	DataH = MPU6050_ReadReg(MPU6050_ACCEL_XOUT_H);
	DataL = MPU6050_ReadReg(MPU6050_ACCEL_XOUT_L);
	*AccX = (DataH << 8) | DataL; //这16位是补码表示的有符号数 故直接赋给*AccX是没问题的
	
	DataH = MPU6050_ReadReg(MPU6050_ACCEL_YOUT_H);
	DataL = MPU6050_ReadReg(MPU6050_ACCEL_YOUT_L);
	*AccY = (DataH << 8) | DataL;
	
	DataH = MPU6050_ReadReg(MPU6050_ACCEL_ZOUT_H);
	DataL = MPU6050_ReadReg(MPU6050_ACCEL_ZOUT_L);
	*AccZ = (DataH << 8) | DataL;
	
	DataH = MPU6050_ReadReg(MPU6050_GYRO_XOUT_H);
	DataL = MPU6050_ReadReg(MPU6050_GYRO_XOUT_L);
	*GyroX = (DataH << 8) | DataL;
	
	DataH = MPU6050_ReadReg(MPU6050_GYRO_YOUT_H);
	DataL = MPU6050_ReadReg(MPU6050_GYRO_YOUT_L);
	*GyroY = (DataH << 8) | DataL;
	
	DataH = MPU6050_ReadReg(MPU6050_GYRO_ZOUT_H);
	DataL = MPU6050_ReadReg(MPU6050_GYRO_ZOUT_L);
	*GyroZ = (DataH << 8) | DataL;
}
