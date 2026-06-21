/*
 * Copyright (c) 2024 HiSilicon Technologies CO., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "pinctrl.h"
#include "i2c.h"
#include "osal_debug.h"
#include "ssd1306_fonts.h"
#include "ssd1306.h"
#include "soc_osal.h"
#include "aht20.h"
#include "app_init.h"
#include "XGJP040.h"
#include "adc.h"
#include "adc_porting.h"
#include "osal_mutex.h"
#include "pwm.h"
#include "tcxo.h"
#include "math.h"

#define CONFIG_I2C_SCL_MASTER_PIN 15
#define CONFIG_I2C_SDA_MASTER_PIN 16
#define CONFIG_I2C_MASTER_PIN_MODE 2
#define I2C_MASTER_ADDR 0x0
#define I2C_SLAVE1_ADDR 0x38
#define I2C_SET_BANDRATE 400000
#define I2C_TASK_STACK_SIZE 0x1000
#define I2C_TASK_PRIO 17
#define CONFIG_PWM_PIN 9
#define CONFIG_PWM_PIN_MODE 1
#define TEMP_THRESHOLD 32.0f  // 温度阈值，可根据需要调整
#define PWM_CHANNEL 1
#define PWM_GROUP_ID 1
#define TEST_TCXO_DELAY_1000MS 2000

#define CONFIG_ADC_CHANNEL 1            //水压传感器
#define ANGLE_ADC_CHANNEL_x 3           //倾斜角传感器 x
#define ANGLE_ADC_CHANNEL_y 5           //倾斜角传感器 y


const unsigned char headSize[] = {64, 64};

float g_temp = 0.0f;
float g_humi = 0.0f;
float g_press = 0.0f;
float g_angle_x = 0.0f;
float g_angle_y = 0.0f;


void app_i2c_init_pin(void)
{
    uapi_pin_set_mode(CONFIG_I2C_SCL_MASTER_PIN, CONFIG_I2C_MASTER_PIN_MODE);
    uapi_pin_set_mode(CONFIG_I2C_SDA_MASTER_PIN, CONFIG_I2C_MASTER_PIN_MODE);
}

/**
 * 汉字字模在线： https://www.23bei.com/tool-223.html
 * 数据排列：从左到右从上到下
 * 取模方式：横向8位左高位
 * 字体总类：[HZK1616宋体]
 **/
void TempHumChinese(void)
{
    const uint32_t W = 16;
    uint8_t fonts[][32] = {
        {/* -- ID:0,字符:"温",ASCII编码:CEC2,对应字:宽x高=16x16,画布:宽W=16 高H=16,共32字节 */
         0x00, 0x08, 0x43, 0xFC, 0x32, 0x08, 0x12, 0x08, 0x83, 0xF8, 0x62, 0x08, 0x22, 0x08, 0x0B, 0xF8,
         0x10, 0x00, 0x27, 0xFC, 0xE4, 0xA4, 0x24, 0xA4, 0x24, 0xA4, 0x24, 0xA4, 0x2F, 0xFE, 0x20, 0x00},
        {/* -- ID:0,字符:"度",ASCII编码:B6C8,对应字:宽x高=16x16,画布:宽W=16 高H=16,共32字节 */
         0x01, 0x00, 0x00, 0x84, 0x3F, 0xFE, 0x22, 0x20, 0x22, 0x28, 0x3F, 0xFC, 0x22, 0x20, 0x23, 0xE0,
         0x20, 0x00, 0x2F, 0xF0, 0x22, 0x20, 0x21, 0x40, 0x20, 0x80, 0x43, 0x60, 0x8C, 0x1E, 0x30, 0x04}};
    uint8_t fonts2[][32] = {
        {/* -- ID:0,字符:"湿",ASCII编码:CEC2,对应字:宽x高=16x16,画布:宽W=16 高H=16,共32字节 */
         0x00, 0x08, 0x47, 0xFC, 0x34, 0x08, 0x14, 0x08, 0x87, 0xF8, 0x64, 0x08, 0x24, 0x08, 0x0F, 0xF8,
         0x11, 0x20, 0x21, 0x20, 0xE9, 0x24, 0x25, 0x28, 0x23, 0x30, 0x21, 0x24, 0x3F, 0xFE, 0x20, 0x00},
        {/* -- ID:0,字符:"度",ASCII编码:B6C8,对应字:宽x高=16x16,画布:宽W=16 高H=16,共32字节 */
         0x01, 0x00, 0x00, 0x84, 0x3F, 0xFE, 0x22, 0x20, 0x22, 0x28, 0x3F, 0xFC, 0x22, 0x20, 0x23, 0xE0,
         0x20, 0x00, 0x2F, 0xF0, 0x22, 0x20, 0x21, 0x40, 0x20, 0x80, 0x43, 0x60, 0x8C, 0x1E, 0x30, 0x04}};
    for (size_t i = 0; i < sizeof(fonts) / sizeof(fonts[0]); i++) {
        ssd1306_DrawRegion(i * W, 3, W, fonts[i], sizeof(fonts[0])); // x轴坐标i*w，y轴坐标3，宽度为16
    }
    for (size_t j = 0; j < sizeof(fonts2) / sizeof(fonts2[0]); j++) {
        ssd1306_DrawRegion(j * W, 35, W, fonts2[j], sizeof(fonts2[0])); // x轴坐标i*w，y轴坐标35，宽度为16
    }
}

//蜂鸣器回调
static errcode_t pwm_sample_callback(uint8_t channel)
{
    osal_printk("PWM %d, cycle done. \r\n", channel);
    return ERRCODE_SUCC;
}

void Aht20TestTask(void)
{
    uint32_t retval = 0;

    uint16_t voltage_mv = 0;
    uint16_t voltage_mv_x = 0;
    uint16_t voltage_mv_y = 0;

    static char templine[32] = {0};
    static char humiline[32] = {0};
    uint32_t baudrate = I2C_SET_BANDRATE;
    uint32_t hscode = I2C_MASTER_ADDR;
    app_i2c_init_pin();
    errcode_t ret = uapi_i2c_master_init(1, baudrate, hscode);
    if (ret != 0) {
        printf("i2c init failed, ret = %0x\r\n", ret);
    }
    ssd1306_Init();
    ssd1306_Fill(Black);
    ssd1306_SetCursor(0, 0);
    while (AHT20_Calibrate() != 0) {
        printf("AHT20 sensor init failed!\r\n");
        osal_mdelay(100); // 10ms在判断设备是否复位成功
    }
    pressure_sensor_init();

    pwm_config_t cfg_no_repeat = {20000,
                                  10000, // 高电平持续tick 时间 = tick * (1/32000000)
                                  0,     // 相位偏移位
                                  1,     // 发多少个波形
                                  true}; // 是否循环

    uapi_pin_set_mode(CONFIG_PWM_PIN, CONFIG_PWM_PIN_MODE);
    uapi_pwm_init();//蜂鸣器初始化
    while (1) {
        TempHumChinese();
        retval = AHT20_StartMeasure();
        printf("AHT20_StartMeasure: %d\r\n", retval);
        retval = AHT20_GetMeasureResult(&g_temp, &g_humi);
        if (retval != 0) {
            printf("get humidity data failed!\r\n");
        }

        if (g_temp > TEMP_THRESHOLD) {
            // 温度超过阈值，启动蜂鸣器
            uapi_pwm_open(PWM_CHANNEL, &cfg_no_repeat);
            uapi_pwm_register_interrupt(PWM_GROUP_ID, pwm_sample_callback);
            uint8_t channel_id = PWM_CHANNEL;
            uapi_pwm_set_group(PWM_GROUP_ID, &channel_id, 1);
            uapi_pwm_start(PWM_GROUP_ID);
            printf("Temperature %.1f°C exceeds threshold, buzzer ON\n", g_temp);
        } else {
            // 温度低于阈值，关闭蜂鸣器
            uapi_pwm_close(PWM_CHANNEL);
            //osal_printk("Temperature %.1f°C below threshold, buzzer OFF\n", g_temp);
        }

        ssd1306_SetCursor(32, 8); /* x坐标为32，y轴坐标为8 */
        int ret = sprintf(templine, ": %.2f", g_temp);
        if (ret < 0) {
            printf("temp failed\r\n");
        }
        ssd1306_DrawString(templine, Font_7x10, White);
        ret = sprintf(humiline, ": %.2f", g_humi);
        if (ret < 0) {
            printf("humi failed\r\n");
        }
        ssd1306_SetCursor(32, 40); /* x坐标为32，y轴坐标为40 */
        ssd1306_DrawString(humiline, Font_7x10, White);
        ssd1306_UpdateScreen();

        // 读取ADC并转换为压力值
        if (adc_port_read(CONFIG_ADC_CHANNEL, &voltage_mv) == 0) {
            g_press = convert_voltage_to_pressure(voltage_mv);
        }
        else{
            printf("[DEBUG] pressure ADC Read Error!");
        }

        // 读取ADC并转换为角度值x
        if (adc_port_read(ANGLE_ADC_CHANNEL_x, &voltage_mv_x) == 0) {
            g_angle_x = convert_voltage_to_angle(voltage_mv_x);
        } 
        else{
            printf("[DEBUG] angle_x ADC Read Error!");
        }

        // 读取ADC并转换为角度值y
        if (adc_port_read(ANGLE_ADC_CHANNEL_y, &voltage_mv_y) == 0) {
            g_angle_y = convert_voltage_to_angle(voltage_mv_y);
        }
        else{
            printf("[DEBUG] angle_y ADC Read Error!");
        }

        //printf("temperature = %s, humidity = %s, pressure = %.2f, angle_x = %.2f, angle_y = %.2f\r\n", templine, humiline, g_press, g_angle_x, g_angle_y);
        osal_mdelay(1000); // 1s监测一次
    }


    
}

void Aht20Test(void)
{
    osal_task *task_handle = NULL;
    osal_kthread_lock();
    task_handle = osal_kthread_create((osal_kthread_handler)Aht20TestTask, 0, "Aht20Task", I2C_TASK_STACK_SIZE);
    if (task_handle != NULL) {
        osal_kthread_set_priority(task_handle, I2C_TASK_PRIO);
        osal_kfree(task_handle);
    }
    osal_kthread_unlock();
}

app_run(Aht20Test);