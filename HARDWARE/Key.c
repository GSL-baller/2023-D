//#include "stm32f10x.h"                  // Device header
//#include "delay.h"
//#include "global.h"
//#include "Timer.h"
//#include "usart.h"

////控制本振源：PB10，PB11
////控制是否启动自动调节：PB1






//// 长按判定时间（单位：ms）
//#define LONG_PRESS_TIME 500
//// 长按后每次增加或减少值的间隔时间（单位：ms）
//#define LONG_PRESS_INTERVAL 100


//// 定义按键 1（PB1）状态和计时变量
//static uint8_t key1_pressed = 0;  // 按键 1 是否按下标志
//static uint16_t key1_press_time = 0;  // 按键 1 按下的时间（单位：10ms）
//static uint8_t key1_long_press_mode = 0;  // 按键 1 是否进入长按模式标志
//static uint8_t key1_long_press_count = 0;  // 按键 1 长按模式下的计数，用于 20ms 计时

//// 定义按键 2（PB11）状态和计时变量
//static uint8_t key2_pressed = 0;  // 按键 2 是否按下标志
//static uint16_t key2_press_time = 0;  // 按键 2 按下的时间（单位：10ms）
//static uint8_t key2_long_press_mode = 0;  // 按键 2 是否进入长按模式标志
//static uint8_t key2_long_press_count = 0;  // 按键 2 长按模式下的计数，用于 20ms 计时
///**
//  * 函    数：按键初始化
//  * 参    数：无
//  * 返 回 值：无
//  */
////void Key_Init(void)
////{
////	/*开启时钟*/
////	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);		//开启GPIOB的时钟
////	
////	/*GPIO初始化*/
////	GPIO_InitTypeDef GPIO_InitStructure;
////	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
////	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_1 | GPIO_Pin_10 | GPIO_Pin_11;
////	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
////	GPIO_Init(GPIOB, &GPIO_InitStructure);						//将PB10和PB11引脚初始化为上拉输入
////}

//void Key_Init(void)
//{
//    GPIO_InitTypeDef GPIO_InitStructure;
//    EXTI_InitTypeDef EXTI_InitStructure;
//    NVIC_InitTypeDef NVIC_InitStructure;

//    // 开启时钟
//    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB | RCC_APB2Periph_AFIO, ENABLE);

//    // 配置按键1、2（PB10、PB11）为上拉输入
//    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10 | GPIO_Pin_11;
//    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;  // 上拉输入
//    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
//    GPIO_Init(GPIOB, &GPIO_InitStructure);

//    // 单独配置按键3（PB1）为上拉输入模式
//    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_1;
//    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;  // 改为上拉输入
//    GPIO_Init(GPIOB, &GPIO_InitStructure);



//    // 配置外部中断线（PB1对应EXTI1）
//    GPIO_EXTILineConfig(GPIO_PortSourceGPIOB, GPIO_PinSource1);
//    
//    // 配置EXTI1
//    EXTI_InitStructure.EXTI_Line = EXTI_Line1;
//    EXTI_InitStructure.EXTI_Mode = EXTI_Mode_Interrupt;
//    EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Falling; 
//    EXTI_InitStructure.EXTI_LineCmd = ENABLE;
//    EXTI_Init(&EXTI_InitStructure);

//    // 配置NVIC
//    NVIC_InitStructure.NVIC_IRQChannel = EXTI1_IRQn;
//    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;
//    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
//    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
//    NVIC_Init(&NVIC_InitStructure);
//}





///**
//  * 函    数：按键获取键码
//  * 参    数：无
//  * 返 回 值：按下按键的键码值，范围：0~2，返回0代表没有按键按下
//  * 注意事项：此函数是阻塞式操作，当按键按住不放时，函数会卡住，直到按键松手
//  */


////该函数未使用？
//void Key_GetNum(void)
//{
//	
//	if (GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_1) == 0)			//读PB1输入寄存器的状态，如果为0，则代表按键1按下
//	{
//		delay_ms(20);											//延时消抖
//		while (GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_1) == 0);	//等待按键松手
//		delay_ms(20);											//延时消抖
//		num++;												//置键码为1
//	}
//	
//	if (GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_11) == 0)			//读PB11输入寄存器的状态，如果为0，则代表按键2按下
//	{
//		delay_ms(20);											//延时消抖
//		while (GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_11) == 0);	//等待按键松手
//		delay_ms(20);											//延时消抖
//		num--;												//置键码为2
//	}
//	
//}



//////通过按键3-PB1控制开启自动调节功能标志auto_sign
////void Change_auto_sign(void)
////{
////	if (GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_1) == 0)			//读PB1输入寄存器的状态，如果为0，则代表按键1按下
////	{
////		delay_ms(20);											//延时消抖
////		while (GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_1) == 0);	//等待按键松手
////		delay_ms(20);											//延时消抖
////		auto_sign =!auto_sign;	

////	}
////    static uint32_t press_time_1 = 0;
////    static uint8_t long_press_1 = 0;

////    if (GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_1) == 0) {  // 读PB1输入寄存器的状态，如果为0，则代表按键1按下
////        // 增加消抖可靠性
////        int stable_count = 0;
////        while (GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_1) == 0 && stable_count < 3) {
////            delay_ms(20);
////            if (GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_1) == 0) {
////                stable_count++;
////            } else {
////                break;
////            }
////        }
////        if (stable_count == 3) {
////            if (!long_press_1) {
////                if (press_time_1 == 0) {
////                    press_time_1 = 20;  // 开始计时
////                } else {
////                    press_time_1 += 20;  // 累计时间
////                    if (press_time_1 >= LONG_PRESS_TIME) {
////                        long_press_1 = 1;  // 判定为长按
////                        auto_sign =!auto_sign;
////                        printf("long key3\t\n");
////                        press_time_1 = LONG_PRESS_TIME;  // 重置时间，用于后续间隔判断
////                    }
////                }
////            } else {
////                delay_ms(20);
////                if (GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_1) == 0) {
////                    press_time_1 += 20;
////                    if (press_time_1 - LONG_PRESS_TIME >= LONG_PRESS_INTERVAL) {
////                        num++;  // 按间隔时间增加值
////                        press_time_1 = LONG_PRESS_TIME;  // 重置时间
////                    }
////                } else {
////                    long_press_1 = 0;  // 按键松开，结束长按状态
////                    press_time_1 = 0;  // 重置计时
////                }
////            }
////        }
////    } else {
////        long_press_1 = 0;  // 按键未按下，结束长按状态
////        press_time_1 = 0;  // 重置计时
////    }
////}

//	
//	


//// 定时器中断服务函数
//void TIM2_IRQHandler(void)
//{
//    if (TIM_GetITStatus(TIM2, TIM_IT_Update) == SET)
//    {
//        TIM_ClearITPendingBit(TIM2, TIM_IT_Update);

//        // 检测按键 1（PB10）状态
//        if (GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_10) == 0)
//        {
//            if (!key1_pressed)
//            {
//                // 按键 1 刚刚按下
//                key1_pressed = 1;
//                key1_press_time = 0;
//                key1_long_press_mode = 0;
//                key1_long_press_count = 0;
//            }
//            else
//            {
//                // 按键 1 持续按下
//                key1_press_time++;

//                if (key1_press_time >= 50)  // 50 * 10ms = 500ms，进入长按模式
//                {
//                    key1_long_press_mode = 1;
//                    key1_long_press_count++;

//                    if (key1_long_press_count >= 2)  // 2 * 10ms = 20ms
//                    {
//                        num++;
//                        key1_long_press_count = 0;
//                    }
//                }
//            }
//        }
//        else
//        {
//            if (key1_pressed)
//            {
//                // 按键 1 松开
//                if (!key1_long_press_mode)
//                {
//                    // 按键 1 短按操作，num 加 1
//                    num++;
//                }
//                key1_pressed = 0;
//                key1_press_time = 0;
//                key1_long_press_mode = 0;
//                key1_long_press_count = 0;
//            }
//        }

//        // 检测按键 2（PB11）状态
//        if (GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_11) == 0)
//        {
//            if (!key2_pressed)
//            {
//                // 按键 2 刚刚按下
//                key2_pressed = 1;
//                key2_press_time = 0;
//                key2_long_press_mode = 0;
//                key2_long_press_count = 0;
//            }
//            else
//            {
//                // 按键 2 持续按下
//                key2_press_time++;

//                if (key2_press_time >= 50)  // 50 * 10ms = 500ms，进入长按模式
//                {
//                    key2_long_press_mode = 1;
//                    key2_long_press_count++;

//                    if (key2_long_press_count >= 2)  // 2 * 10ms = 20ms
//                    {
//                        num--;
//                        key2_long_press_count = 0;
//                    }
//                }
//            }
//        }
//        else
//        {
//            if (key2_pressed)
//            {
//                // 按键 2 松开
//                if (!key2_long_press_mode)
//                {
//                    // 按键 2 短按操作，num 减 1
//                    num--;
//                }
//                key2_pressed = 0;
//                key2_press_time = 0;
//                key2_long_press_mode = 0;
//                key2_long_press_count = 0;
//            }
//        }
//		

//	}
//}


