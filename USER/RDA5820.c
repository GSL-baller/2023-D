#include "stm32f10x.h"                  // Device header
#include "stm32f10x_i2c.h"   
#include "delay.h"

#define RDA5820_ADDRESS		0x22		//MPU6050的I2C从机地址

/**
  * 函    数：MPU6050等待事件
  * 参    数：同I2C_CheckEvent
  * 返 回 值：无
  */
void RDA5820_WaitEvent(I2C_TypeDef* I2Cx, uint32_t I2C_EVENT)
{
	uint32_t Timeout;
	Timeout = 10000;									//给定超时计数时间
	while (I2C_CheckEvent(I2Cx, I2C_EVENT) != SUCCESS)	//循环等待指定事件
	{
		Timeout --;										//等待时，计数值自减
		if (Timeout == 0)								//自减到0后，等待超时
		{
			/*超时的错误处理代码，可以添加到此处*/
			break;										//跳出等待，不等了
		}
	}
}

// RDA5820写寄存器

void RDA5820_WriteReg(uint8_t RegAddress, uint16_t Data)
{
    I2C_GenerateSTART(I2C2, ENABLE);
    RDA5820_WaitEvent(I2C2, I2C_EVENT_MASTER_MODE_SELECT);
    
    I2C_Send7bitAddress(I2C2, RDA5820_ADDRESS, I2C_Direction_Transmitter);
    RDA5820_WaitEvent(I2C2, I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED);
    
    I2C_SendData(I2C2, RegAddress);
    RDA5820_WaitEvent(I2C2, I2C_EVENT_MASTER_BYTE_TRANSMITTING);
    
    I2C_SendData(I2C2, (Data >> 8) & 0xFF);   // 高字节
    RDA5820_WaitEvent(I2C2, I2C_EVENT_MASTER_BYTE_TRANSMITTING);
    
    I2C_SendData(I2C2, Data & 0xFF);          // 低字节
    RDA5820_WaitEvent(I2C2, I2C_EVENT_MASTER_BYTE_TRANSMITTED);
    
    I2C_GenerateSTOP(I2C2, ENABLE);
}


// RDA5820读寄存器
uint16_t RDA5820_ReadReg(uint8_t RegAddress)
{
    uint8_t DataH, DataL;
	uint16_t data;

    // ----- 发送寄存器地址（写操作）-----
    I2C_GenerateSTART(I2C2, ENABLE);
    RDA5820_WaitEvent(I2C2, I2C_EVENT_MASTER_MODE_SELECT);

    I2C_Send7bitAddress(I2C2, RDA5820_ADDRESS, I2C_Direction_Transmitter);
    RDA5820_WaitEvent(I2C2, I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED);

    I2C_SendData(I2C2, RegAddress);
    RDA5820_WaitEvent(I2C2, I2C_EVENT_MASTER_BYTE_TRANSMITTED);

    // ----- 重新启动，转为读操作 -----
    I2C_GenerateSTART(I2C2, ENABLE);
    RDA5820_WaitEvent(I2C2, I2C_EVENT_MASTER_MODE_SELECT);

    I2C_Send7bitAddress(I2C2, RDA5820_ADDRESS, I2C_Direction_Receiver);
    RDA5820_WaitEvent(I2C2, I2C_EVENT_MASTER_RECEIVER_MODE_SELECTED);

    // ----- 读取高8位（第一个字节），此时应答仍为使能 -----
    RDA5820_WaitEvent(I2C2, I2C_EVENT_MASTER_BYTE_RECEIVED);
    DataH = I2C_ReceiveData(I2C2);

    // ----- 读取低8位（第二个字节，最后一个字节）-----
    // 提前失能应答并生成停止条件
    I2C_AcknowledgeConfig(I2C2, DISABLE);
    I2C_GenerateSTOP(I2C2, ENABLE);

    RDA5820_WaitEvent(I2C2, I2C_EVENT_MASTER_BYTE_RECEIVED);
    DataL = I2C_ReceiveData(I2C2);

    // 恢复应答使能，避免影响后续可能的读取操作
    I2C_AcknowledgeConfig(I2C2, ENABLE);
		
	data = (((uint16_t)DataH) << 8) | DataL;
    return data;
}

/**
  * 函    数：RDA5820初始化
  * 参    数：无
  * 返 回 值：无
  */
void RDA5820_Init(void)
{
	/*开启时钟*/
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_I2C2, ENABLE);		//开启I2C2的时钟
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);		//开启GPIOB的时钟
	
	/*GPIO初始化*/
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_OD;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10 | GPIO_Pin_11;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOB, &GPIO_InitStructure);					//将PB10和PB11引脚初始化为复用开漏输出
	
	/*I2C初始化*/
	I2C_InitTypeDef I2C_InitStructure;						//定义结构体变量
	I2C_InitStructure.I2C_Mode = I2C_Mode_I2C;				//模式，选择为I2C模式
	I2C_InitStructure.I2C_ClockSpeed = 50000;				//时钟速度，选择为50KHz
	I2C_InitStructure.I2C_DutyCycle = I2C_DutyCycle_2;		//时钟占空比，选择Tlow/Thigh = 2
	I2C_InitStructure.I2C_Ack = I2C_Ack_Enable;				//应答，选择使能
	I2C_InitStructure.I2C_AcknowledgedAddress = I2C_AcknowledgedAddress_7bit;	//应答地址，选择7位，从机模式下才有效
	I2C_InitStructure.I2C_OwnAddress1 = 0x00;				//自身地址，从机模式下才有效
	I2C_Init(I2C2, &I2C_InitStructure);						//将结构体变量交给I2C_Init，配置I2C2
	
	/*I2C使能*/
	I2C_Cmd(I2C2, ENABLE);									//使能I2C2，开始运行
	
	//RDA5820寄存器初始化
	RDA5820_WriteReg(0x02, 0x0002);	
	delay_ms(400);
	RDA5820_WriteReg(0x02, 0x0001);	
	delay_ms(800);
    RDA5820_WriteReg(0x02, 0xD201);					
}


//获取ID
uint16_t RDA5820_GetID(void)
{
	return RDA5820_ReadReg(0x00);		
}


//设置接收模式
void Rda5820RxMode(void)
{
    uint16_t temp=RDA5820_ReadReg(0X40); //读取0X40的内容
    temp&=0xfff0; //RX 模式   
    RDA5820_WriteReg(0X40,temp) ; //FM RX模式 
}


//设置音量
//vol:0~15;
void Rda5820VolSet(uint16_t vol)
{
    uint16_t temp;
    temp=RDA5820_ReadReg(0X05); //读取0X05的内容
    temp&=0XFFF0;
    temp|=vol&0X0F;    
    RDA5820_WriteReg(0X05,temp) ; //设置音量
}



//获取RSS(信号强度)
uint16_t RDA5820_GetRSS(void)
{
	uint16_t data= RDA5820_ReadReg(0x0B);	
	uint16_t rss = data >> 9;
	return rss;
}


//设置RDA5820的工作频段
//band:0,87~108Mhz;1,76~91Mhz;2,76~108Mhz;3
void Rda5820BandSet(uint16_t band)
{
    uint16_t temp;
    temp=RDA5820_ReadReg(0X03); //读取0X03的内容
    temp&=0XFFF3;
    temp|=band<<2;     
    RDA5820_WriteReg(0X03,temp) ; //设置BAND
}


//设置RDA5820的步进频率
//band:0,100Khz;1,200Khz;3,50Khz;3,保留
void Rda5820SpaceSet(uint16_t spc)
{
    uint16_t temp;
    temp=RDA5820_ReadReg(0X03); //读取0X03的内容
    temp&=0XFFFC;
    temp|=spc;     
    RDA5820_WriteReg(0X03,temp) ; //设置BAND
}


//设置RDA5820的频率
//freq:频率值(单位为10Khz),比如10805,表示108.05Mhz
void Rda5820FreqSet(uint16_t freq)
{
    uint16_t temp;
    uint16_t spc=0,band=0;
    uint16_t fbtm,chan;
    temp=RDA5820_ReadReg(0X03); //读取0X03的内容
    temp&=0X001F;
    band=(temp>>2)&0x03; //得到频带
    spc=temp&0x03; //得到分辨率
    if(spc==0)spc=10;
    else if(spc==1)spc=20;
    else spc=5;
    if(band==0)fbtm=8700;
    else if(band==1||band==2)fbtm=7600;
    else 
    {
        fbtm=RDA5820_ReadReg(0X53);//得到bottom频率
        fbtm*=10;
    }
    if(freq<fbtm)return;
    chan=(freq-fbtm)/spc;    //得到CHAN应该写入的值
    chan&=0X3FF; //取低10位 
    temp|=chan<<6;
    temp|=1<<4; //TONE ENABLE    
    RDA5820_WriteReg(0X03,temp) ; //设置频率
    delay_ms(20); //等待20ms
    while((RDA5820_ReadReg(0X0B)&(1<<7))==0);//等待FM_READY
}


//得到当前频率
//返回值:频率值(单位10Khz)
uint16_t Rda5820FreqGet(void)
{
    uint16_t temp;
    uint16_t spc=0,band=0;
    uint16_t fbtm,chan;
    temp=RDA5820_ReadReg(0X03); //读取0X03的内容
    chan=temp>>6;   
    band=(temp>>2)&0x03; //得到频带
    spc=temp&0x03; //得到分辨率
    if(spc==0)spc=10;
    else if(spc==1)spc=20;
    else spc=5;
    if(band==0)fbtm=8700;
    else if(band==1||band==2)fbtm=7600;
    else 
    {
        fbtm=RDA5820_ReadReg(0X53);//得到bottom频率
        fbtm*=10;
    }
    temp=fbtm+chan*spc;  
    return temp;//返回频率值
}

//mute:0,不静音;1,静音
void Rda5820MuteSet(uint16_t mute)
{
    uint16_t temp;
    temp=RDA5820_ReadReg(0X02); //读取0X02的内容
    if(mute)temp|=1<<14;
    else temp&=~(1<<14);       
    RDA5820_WriteReg(0X02,temp) ; //设置MUTE
}

//设置灵敏度  rssi:0~127
void Rda5820RssiSet(uint16_t rssi)
{
    uint16_t temp;
    temp=RDA5820_ReadReg(0X05); //读取0X05的内容
    temp&=0X80FF;
    temp|=(uint16_t)rssi<<8;    
    RDA5820_WriteReg(0X05,temp) ; //设置RSSI
}

//自动搜台
void RdaSeek(void)
{
    uint16_t temp;
    uint16_t count = 0;
    temp=RDA5820_ReadReg(0x02); //读取0X02的内容
    temp|=0X0100;     
    RDA5820_WriteReg(0x02,temp) ; //开始搜台
    do
    {
        delay_ms(20);
        temp = RDA5820_ReadReg(0x02);//读取搜台结果
        temp&= 0x0100;
        count++;
        if(count > 5000)return;
    }while(temp == 0x0100);
}

void RX_Fm()
{
   Rda5820RxMode();//接收模式
   Rda5820VolSet(15);//设置音量0-15
   Rda5820FreqSet(10000);//设置FM频率
}

