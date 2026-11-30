#include "stm32_config.h"
#include "stm32f10x_tim.h"
#include "stdio.h"
#include "adc.h"
#include "usart.h"
#include "stm32_dsp.h"
#include "sys.h"
#include "timer.h"
#include "stdbool.h"
#include "OLED.h"
#include "global.h"
#include "Key.h"
#include "Timer.h"
#include "AD985x.h"
#include "adf4002.h"
#include "math.h"
#include "stdlib.h"
#include "RDA5820.h"

//ADC----PB0，输入捕获-----PB6

volatile uint8_t key3_pressed = 0; //按键
volatile uint8_t timer_trigger = 0;   // 定时器触发标志

typedef enum {
    FFT_CHANNEL_1,
    // 其他通道
} EN_FFT_CHANNEL;

int division_coefficient = 10000; //分频系数

#define VREF 3.3  // 假设ADC参考电压为3.3V，根据实际情况修改
#define SAMPLS_NUM        	1024
#define timer_fre           10240
#define FFT_CHANNEL_1 0  // 或者其他适当的值
#define AVERAGE_COUNT 4   // 多次采样平均次数

uint16_t capture1 = 0; // 全局变量，用于存储两次捕获的值
uint16_t capture2 = 0;

uint8_t capture_flag = 0; // 捕获标志，0表示未捕获到第一个上升沿，1表示已捕获到第一个上升沿

uint32_t overflow_count = 0; // 定时器溢出次数
float pulse_freq = 0;

struct GlobalStruct {
    bool adc_finish_fg;
    // 其他成员
};

struct GlobalStruct global;  // 全局变量

unsigned short maxMagIndex = 0;

//ADC_SourceData 数组用于存储 ADC 采集到的数据。
//FFT_SourceData 数组用于存储 FFT 的输入数据。
//FFT_OutData 数组用于存储 FFT 的输出结果。
//FFT_Mag 数组用于存储 FFT 的幅频特性。
u16 ADC_SourceData[SAMPLS_NUM];  // 一维数组，存储实部或虚部
u32 FFT_SourceData[SAMPLS_NUM];  // 修改数据类型为
u32 FFT_OutData[SAMPLS_NUM/2];		//fft输出序列
u32 FFT_Mag[SAMPLS_NUM/2] ;		//幅频特性序列（序号代表频率分量，值代表幅值大小。由于FFT的频谱结果是关于奈奎斯特频率对称的，所以只计算一半的点即可）

void EXTI1_IRQHandler(void)
{
    if (EXTI_GetITStatus(EXTI_Line1) != RESET) 
    {
        // 仅设置标志，不进行耗时操作
        key3_pressed = 1;
        EXTI_ClearITPendingBit(EXTI_Line1);
    }
}

void TIM2_Init_3s(void)
{
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    // 使能 TIM2 时钟
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);

    // 定时器配置：72MHz / 7200 = 10kHz 计数频率
    TIM_TimeBaseStructure.TIM_Period = 30000 - 1;     // 30000个计数 = 3秒 (10kHz * 3 = 30000)
    TIM_TimeBaseStructure.TIM_Prescaler = 7200 - 1;   // 预分频 7200
    TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseInit(TIM2, &TIM_TimeBaseStructure);

    // 使能更新中断
    TIM_ITConfig(TIM2, TIM_IT_Update, ENABLE);
    TIM_Cmd(TIM2, ENABLE);

    // 设置中断优先级
    NVIC_InitStructure.NVIC_IRQChannel = TIM2_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
}

void TIM2_IRQHandler(void)
{
    if (TIM_GetITStatus(TIM2, TIM_IT_Update) != RESET)
    {
        TIM_ClearITPendingBit(TIM2, TIM_IT_Update);
        timer_trigger = 1;   // 设置触发标志
    }
}

void PA10_Output_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    
    // 使能 GPIOA 时钟
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
    
    // 配置 PA10 为推挽输出，默认低电平
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;   // 推挽输出
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);
    
    // 初始设为低电平
    GPIO_ResetBits(GPIOA, GPIO_Pin_10);
}

void PA10_SetLevel(uint8_t level)   // level: 0=低, 1=高
{
    if (level)
        GPIO_SetBits(GPIOA, GPIO_Pin_10);
    else
        GPIO_ResetBits(GPIOA, GPIO_Pin_10);
}

void ADC_GPIO_Configuration(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;

	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);				//使能GPIOA时钟

	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0;		//管脚
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN;						//模拟输入模式
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOB, &GPIO_InitStructure);								//GPIO组
}


void ADC_TIM3_Configuration(void)
{
    TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStructure; 

    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3, ENABLE);
	
	// 配置为 10.24 kHz 采样频率
    TIM_TimeBaseInitStructure.TIM_Period = 109;      // 110 - 1 = 109
    TIM_TimeBaseInitStructure.TIM_Prescaler = 63;    // 64 - 1 = 63
    TIM_TimeBaseInitStructure.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseInitStructure.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseInit(TIM3, &TIM_TimeBaseInitStructure);
    
    TIM_SelectOutputTrigger(TIM3, TIM_TRGOSource_Update);
    TIM_Cmd(TIM3, ENABLE);
	

}

void ADC_DMA_NVIC_Configuration(void)
{
	NVIC_InitTypeDef NVIC_InitStructure;

	NVIC_InitStructure.NVIC_IRQChannel					 = DMA1_Channel1_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2;//原来是2
	NVIC_InitStructure.NVIC_IRQChannelSubPriority		 = 1;
	NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
	NVIC_Init(&NVIC_InitStructure);

	DMA_ClearITPendingBit(DMA1_IT_TC1);

	DMA_ITConfig(DMA1_Channel1,DMA1_IT_TC1,ENABLE);
}

void ADC_DMA_Configuration(void)
{
	DMA_InitTypeDef  DMA_InitStructure;

	RCC_AHBPeriphClockCmd(RCC_AHBPeriph_DMA1,ENABLE);

	DMA_DeInit(DMA1_Channel1);
	DMA_InitStructure.DMA_PeripheralBaseAddr = (u32)&ADC1->DR;
	DMA_InitStructure.DMA_MemoryBaseAddr     = (u32)ADC_SourceData;
	DMA_InitStructure.DMA_DIR                = DMA_DIR_PeripheralSRC;
	DMA_InitStructure.DMA_BufferSize         = SAMPLS_NUM;
	DMA_InitStructure.DMA_PeripheralInc      = DMA_PeripheralInc_Disable;
	DMA_InitStructure.DMA_MemoryInc          = DMA_MemoryInc_Enable;
	DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_HalfWord;
	DMA_InitStructure.DMA_MemoryDataSize     = DMA_MemoryDataSize_HalfWord;
	DMA_InitStructure.DMA_Mode               = DMA_Mode_Circular;
	DMA_InitStructure.DMA_Priority           = DMA_Priority_High;
	DMA_InitStructure.DMA_M2M                = DMA_M2M_Disable;
	DMA_Init(DMA1_Channel1, &DMA_InitStructure);

	DMA_Cmd(DMA1_Channel1, ENABLE);//使能DMA	

	ADC_DMA_NVIC_Configuration();
}

void ADC_Init_Configuration(void)//ADC配置函数
{
	ADC_InitTypeDef  ADC_InitStructure;

	RCC_APB2PeriphClockCmd(RCC_APB2Periph_ADC1, ENABLE);
	
	RCC_ADCCLKConfig(RCC_PCLK2_Div4);

	ADC_DeInit(ADC1);
	ADC_InitStructure.ADC_Mode               = ADC_Mode_Independent;
	ADC_InitStructure.ADC_ScanConvMode       = DISABLE;			
	ADC_InitStructure.ADC_ContinuousConvMode = DISABLE;
	ADC_InitStructure.ADC_ExternalTrigConv   = ADC_ExternalTrigConv_T3_TRGO;
	ADC_InitStructure.ADC_DataAlign          = ADC_DataAlign_Right;
	ADC_InitStructure.ADC_NbrOfChannel       = 1;
	ADC_Init(ADC1, &ADC_InitStructure);

	ADC_RegularChannelConfig(ADC1, ADC_Channel_8,  1, ADC_SampleTime_7Cycles5);	//AI_VS_A1
	ADC_DMACmd(ADC1, ENABLE);
	
	ADC_Cmd(ADC1, ENABLE);
	
	ADC_ResetCalibration(ADC1);
	while(ADC_GetResetCalibrationStatus(ADC1));
	ADC_StartCalibration(ADC1);
	while(ADC_GetCalibrationStatus(ADC1));

	ADC_ExternalTrigConvCmd(ADC1, ENABLE);
	//ADC_SoftwareStartConvCmd(ADC1, ENABLE);
}


void Adc_Init(void)	
{
	ADC_GPIO_Configuration();
	

	ADC_TIM3_Configuration();

	ADC_DMA_Configuration();

	ADC_Init_Configuration();
}

//ADC_DMA中断服务程序
void DMA1_Channel1_IRQHandler(void)
{
	if(DMA_GetITStatus(DMA1_IT_TC1) != RESET)
	{
		global.adc_finish_fg = true;
		DMA_ClearITPendingBit(DMA1_IT_TC1);
	}
}

// GPIO配置函数，将PB6配置为上拉输入模式
void TIM4_GPIO_Configuration(void) {
    GPIO_InitTypeDef GPIO_InitStructure;
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);

    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(GPIOB, &GPIO_InitStructure);
}

// Timer4输入捕获初始化函数
void TIM4_IC_Init(void) {
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
    TIM_ICInitTypeDef TIM_ICInitStructure;

    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM4, ENABLE);
	
    // 定时器基本配置
    TIM_TimeBaseStructure.TIM_Period = 0xFFFF;
    TIM_TimeBaseStructure.TIM_Prescaler = 17;
    TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseInit(TIM4, &TIM_TimeBaseStructure);

    // 输入捕获配置
    TIM_ICInitStructure.TIM_Channel = TIM_Channel_1;
    TIM_ICInitStructure.TIM_ICPolarity = TIM_ICPolarity_Rising;
    TIM_ICInitStructure.TIM_ICSelection = TIM_ICSelection_DirectTI;
    TIM_ICInitStructure.TIM_ICPrescaler = TIM_ICPSC_DIV1;
    TIM_ICInitStructure.TIM_ICFilter = 0x0;
    TIM_ICInit(TIM4, &TIM_ICInitStructure);

    // 使能定时器溢出中断和捕获中断
    TIM_ITConfig(TIM4, TIM_IT_Update | TIM_IT_CC1, ENABLE);
    TIM_Cmd(TIM4, ENABLE);
}

// NVIC中断配置函数
void TIM4_NVIC_Configuration(void) {
    NVIC_InitTypeDef NVIC_InitStructure;
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);

    NVIC_InitStructure.NVIC_IRQChannel = TIM4_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 3;//原来是1
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
}

// 定时器4中断处理函数
void TIM4_IRQHandler(void) {
    if (TIM_GetITStatus(TIM4, TIM_IT_Update) != RESET) {
        TIM_ClearITPendingBit(TIM4, TIM_IT_Update);
        overflow_count++;
    }
    if (TIM_GetITStatus(TIM4, TIM_IT_CC1) != RESET) {
        TIM_ClearITPendingBit(TIM4, TIM_IT_CC1);

        if (capture_flag == 0) {
            capture1 = TIM_GetCapture1(TIM4);
            overflow_count = 0;
            capture_flag = 1;
        } else {
            capture2 = TIM_GetCapture1(TIM4);
            capture_flag = 0;
            // 计算完整周期（包含溢出次数）
            uint32_t period = (overflow_count * 0xFFFF) + (capture2 - capture1);
            if (period != 0) {
                pulse_freq = 4000000.0f / period; // 4MHz计数频率，直接计算完整周期

            }
            overflow_count = 0; // 重置溢出计数，为下一次捕获做准备
        }
    }
}

// 添加以下全局变量
float VPP = 0;      // 峰峰值电压
float VDC = 0;      // 直流偏置电压
float V_max = 0;  // 包络最大值 (V)
float V_min = 0;  // 包络最小值 (V)
float Depth = 0;

void CalculateTimeDomainParams(void)
{
    u32 sum = 0;
    u16 maxVal = 0;
    u16 minVal = 0xFFFF;
	float vpp_sum = 0;
	float v_max_sum = 0;
	float v_min_sum = 0;
	float depth_sum = 0;
	int avg;

    // 多次采样平均
    for (avg = 0; avg < AVERAGE_COUNT; avg++) {
        // 等待一次采样完成
        while (!global.adc_finish_fg);
        global.adc_finish_fg = false;

        maxVal = 0;
        minVal = 0xFFFF;
        sum = 0;

        // 计算时域参数
        for(int i = 0; i < SAMPLS_NUM; i++) 
        {
            sum += ADC_SourceData[i];
            if(ADC_SourceData[i] > maxVal) maxVal = ADC_SourceData[i];
            if(ADC_SourceData[i] < minVal) minVal = ADC_SourceData[i];
        }
		
		float current_max_v = maxVal * VREF / 4095.0f;
        float current_min_v = minVal * VREF / 4095.0f;

        // 转换为电压值（假设12位ADC）
        vpp_sum += (maxVal - minVal) * VREF / 4095.0f;
		v_max_sum += current_max_v;
        v_min_sum += current_min_v;
		depth_sum += (current_max_v - current_min_v) / (current_max_v + current_min_v);
    }

    // 计算平均峰峰值
    VPP = vpp_sum / AVERAGE_COUNT;
	V_max = v_max_sum / AVERAGE_COUNT;
    V_min = v_min_sum / AVERAGE_COUNT;
    VDC = (sum / (float)SAMPLS_NUM) * VREF / 4095.0f;
	Depth = depth_sum / AVERAGE_COUNT;
}

void DisplayResults(void)
{ 
    // 显示峰峰值
    OLED_ShowString(4, 1, "Vpp:");
    OLED_ShowNum(4, 6, (int)(VPP*1000), 4);
    OLED_ShowString(4, 10, "mV");
}

void GetPowerMag(void)
{
    signed short lX, lY;
    float X, Y, Mag;
    unsigned short i;
    unsigned long maxMag = 0;
    unsigned long secondMaxMag = 0;
    unsigned short maxIndex = 0;
    unsigned short secondMaxIndex = 0;
	unsigned short fre = 0;
	

    for(i = 0; i < SAMPLS_NUM / 2; i++)
    {
        lX = (FFT_OutData[i] << 16) >> 16;
        lY = (FFT_OutData[i] >> 16);

        X = SAMPLS_NUM * ((float)lX) / 32768;
        Y = SAMPLS_NUM * ((float)lY) / 32768;

        Mag = sqrt(X * X + Y * Y) / SAMPLS_NUM;

		if(i == 0)
			FFT_Mag[i] = (unsigned long)(Mag * 32768);
		else
			FFT_Mag[i] = (unsigned long)(Mag * 65536);


        if (FFT_Mag[i] > maxMag) {
            secondMaxMag = maxMag;
            secondMaxIndex = maxIndex;
            maxMag = FFT_Mag[i];
            maxIndex = i;
        } else if (FFT_Mag[i] > secondMaxMag) {
            secondMaxMag = FFT_Mag[i];
            secondMaxIndex = i;
        }
    }

	fre = ((secondMaxIndex*timer_fre/SAMPLS_NUM));
//    printf("Maximum FFT_Mag value: %lu at index %u\n", maxMag, maxIndex);
	OLED_ShowString(3,1,"Mod Fre:");
	OLED_ShowNum(3,10,fre,4);
	OLED_ShowString(3,14,"Hz");
}

void Get_FFT_Source_Data(EN_FFT_CHANNEL channel_idx)
{
	u16 i;

	for(i=0; i<SAMPLS_NUM; i++)
	{
		FFT_SourceData[i] = ((signed short)ADC_SourceData[i]) << 16;
	}
}

void FFT_test(void)
{
    Get_FFT_Source_Data(FFT_CHANNEL_1);
    cr4_fft_1024_stm32(FFT_OutData, FFT_SourceData, SAMPLS_NUM);
	//输入采样值256为数组（复数），输出FFT后的包含了频域信号的幅度和相位信息（128位）
    GetPowerMag();
}

//判断是 AM 还是 ASK
uint8_t Detect_AM_ASK(uint16_t* data, uint32_t len) {
    uint32_t i;
    uint32_t sum = 0;
    uint64_t sum_sq = 0;
    uint16_t max_val = 0, min_val = 0xFFFF;
    
    // 统计最大值、最小值、总和、平方和
    for(i = 0; i < len; i++) {
        sum += data[i];
        sum_sq += (uint64_t)data[i] * data[i];
        if(data[i] > max_val) max_val = data[i];
        if(data[i] < min_val) min_val = data[i];
    }
    
    if(max_val == min_val) return MODE_AM;  // 无变化判为 AM
    
    // 归一化到 [0,1]
    float range = (float)(max_val - min_val);
    float mean = (float)sum / len;
    float var = ((float)sum_sq / len) - mean * mean;
    float norm_var = var / (range * range);   // 归一化方差
    
    // 计算归一化平均差分（对跳变敏感）
    float diff_sum = 0.0f;
    float prev = (data[0] - min_val) / range;
    for(i = 1; i < len; i++) {
        float curr = (data[i] - min_val) / range;
        diff_sum += fabs(curr - prev);
        prev = curr;
    }
    float avg_diff = diff_sum / (len - 1);
    
    // 综合判断（阈值需根据实际信号微调）
    // 典型经验值：ASK 的 norm_var > 0.02 且 avg_diff > 0.10
    if(norm_var > 0.124 )//|| avg_diff > 0.2)
        return MODE_ASK;
    else
        return MODE_AM;
}

//计算调幅度
float CalculateModulationDepth(float v_max, float v_min) {
    float depth;
    
    // 防止除零
    if((v_max + v_min) < 0.001) {
        return 0;
    }
   
    // 标准调幅度公式
    depth = (v_max - v_min) / (v_max + v_min);
    
    // 限幅到 [0, 1]
    if(depth > 1.0) depth = 1.0;
    if(depth < 0) depth = 0;
    
    return depth;
}

uint16_t Fre;
uint16_t maxi=0;
uint16_t chan=0;
int befre=0;

int main(void)
{
	
	
	USARTx_Init(9600);
	OLED_Init();
	Timer_Init();
	TIM2_Init_3s();   // 启动3秒定时器
	PA10_Output_Init();
    Adc_Init();
	TIM4_GPIO_Configuration();
    TIM4_IC_Init();
    TIM4_NVIC_Configuration();
	
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);				//配置NVIC为分组2

	delay_init(72);	//初始化延时函数
	delay_ms(1000);//延时一会儿，等待上电稳定,确保AD985x比控制板先上电。

    RDA5820_Init();	//RDA5820初始化
	Rda5820BandSet(0);
	Rda5820SpaceSet(0);
	Rda5820MuteSet(1);
	RX_Fm();	

	AD985x_Init(AD9851,SERIAL);		//初始化控制AD9851需要用到的IO口,设置为串行通讯	
	InitADF4002();
	OLED_ShowString(1,1,"ALL READY");
    
	
    while(1)
    {
        // 定时器处理
        if(timer_trigger)
        {
            timer_trigger = 0;
			
		    //分频器使用函数
			RDivideTest(10000);
			printf("fre:%f\t\n",pulse_freq);
			
			if((int)pulse_freq*division_coefficient < 3000000)
			{
				PA10_SetLevel(0);
				OLED_ShowString(1,1,"No Input        ");
				OLED_ShowString(2,1,"                ");
			    OLED_ShowString(3,1,"                ");
				OLED_ShowString(4,1,"                ");
			}
			
			else if((int)pulse_freq*division_coefficient < 26500000)
			{
				num = (((int)pulse_freq*division_coefficient)+10700000+50000)/100000;
				PA10_SetLevel(0);
				AD985x_SetFre_Phase(num*100000,0);

                uint8_t mod_type;
                float modulation_depth;

                if(global.adc_finish_fg) 
		        {
                     global.adc_finish_fg = false;
    
                     CalculateTimeDomainParams();// 1. 计算时域参数
					
					 FFT_test();// 2. FFT 分析
    
                     mod_type = Detect_AM_ASK(ADC_SourceData, SAMPLS_NUM);// 3. 识别调制方式
    
                     if(mod_type == MODE_AM)  // 4. 计算调幅度（仅当是 AM 时）
		             {
                          modulation_depth = CalculateModulationDepth(V_max, V_min);
                     }
					 
		             OLED_ShowString(2,1,"Carrier:");
					 OLED_ShowNum(2,9,(num-107)/10,3);
			         OLED_ShowString(2,12,".");
			         OLED_ShowNum(2,13,(num-107)%10,1);
					 OLED_ShowString(2,14,"Mhz");
    
                     // 5. 显示结果
                     if(mod_type == MODE_AM) 
	                 {
                          OLED_ShowString(1, 1, "     "); 
                          OLED_ShowString(1, 1, "AM");
                          OLED_ShowString(1, 6, "Depth:");
                          OLED_ShowNum(1, 13, (int)(modulation_depth * 100), 2);
                          OLED_ShowString(1, 15, "%");
                     } 
                     else if(mod_type == MODE_ASK) 
		             {
			              OLED_ShowString(1, 1, "     "); 
                          OLED_ShowString(1, 1, "ASK");
		                  OLED_ShowString(1, 6, "           "); 
                     }
    
                     DisplayResults();
                 }
		   
	         }
			
			 else
			 {	 
				 num = (100000000-((int)pulse_freq*division_coefficient)+50000)/100000;
				 PA10_SetLevel(1);
				 AD985x_SetFre_Phase(num*100000,0);
		         
//		         for(Fre=8800;Fre<=10800;Fre+=100)
//		         {
//			         Rda5820FreqSet(Fre);
//			         uint16_t rss = RDA5820_GetRSS();
//			         if(rss>=maxi) 
//			         {
//			    	    maxi=rss;
//				        chan=Fre;
//			         }
//		          }
				  
			      //chan=10000;  //这个频道好听，噪音少
				  
			      OLED_ShowString(1,1,"FM             ");
				  OLED_ShowString(2,1,"Carrier:");
			      OLED_ShowNum(2,9,(1000-num)/10,3);
			      OLED_ShowString(2,12,".");
			      OLED_ShowNum(2,13,(1000-num)%10,1);
			      OLED_ShowString(2,14,"Mhz");
		          //Rda5820FreqSet(chan);
				  delay_ms(1000);
				  if(global.adc_finish_fg) 
		          {
                      global.adc_finish_fg = false;
					  
					  CalculateTimeDomainParams();// 1. 计算时域参数
					
					  FFT_test();// 2. FFT 分析
					  
					  DisplayResults();
			      }
			  }
		 }
	 }
}

