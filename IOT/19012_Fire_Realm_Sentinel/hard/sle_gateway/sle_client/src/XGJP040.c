
#include "pinctrl.h"
#include "adc.h"
#include "adc_porting.h"
#include "i2c.h"
#include "osal_debug.h"
#include "ssd1306_fonts.h"
#include "ssd1306.h"
#include "soc_osal.h"
#include "app_init.h"

#define CONFIG_I2C_SCL_MASTER_PIN 15
#define CONFIG_I2C_SDA_MASTER_PIN 16
#define CONFIG_I2C_MASTER_PIN_MODE 2
#define I2C_MASTER_ADDR 0x0
#define I2C_SET_BANDRATE 400000
#define I2C_TASK_STACK_SIZE 0x1000
#define I2C_TASK_PRIO 17

#define CONFIG_ADC_CHANNEL 1          // ADC通道号 水压传感器
#define ANGLE_ADC_CHANNEL_x 4           //倾斜角传感器 x
#define ANGLE_ADC_CHANNEL_y 3           //倾斜角传感器 y
#define DELAY_1000MS 1000             // 采样间隔1秒
#define SENSOR_VCC 5.0f               // 传感器供电电压(V)
#define SENSOR_RANGE_KPA 40.0f        // 传感器量程40kPa
#define SENSOR_OUTPUT_RANGE 5.0f      // 传感器满量程输出电压(V)

static char g_pressureline[32] = {0};
static char g_angleline[32] = {0};

float convert_voltage_to_pressure(uint16_t voltage_mv)
{
    float voltage_v = (float)voltage_mv / 1000.0f;
    // 计算压力值(kPa) = (输出电压/满量程输出) * 量程
    return (voltage_v / SENSOR_OUTPUT_RANGE) * SENSOR_RANGE_KPA;
}

float convert_voltage_to_angle(uint16_t voltage_mv){
    float voltage_v = (float)voltage_mv / 1000.0f;
    return (281.2 * voltage_v - 449.9);
}

void pressure_sensor_init(void)
{
    // 初始化ADC
    uapi_adc_init(ADC_CLOCK_NONE);
}

void pressure_sensor_display_task(void)
{
    uint16_t voltage_mv = 0;
    float pressure_kpa = 0.0f;
    
    
    // 读取ADC并转换为压力值
    if (adc_port_read(CONFIG_ADC_CHANNEL, &voltage_mv) == 0) {
        pressure_kpa = convert_voltage_to_pressure(voltage_mv);
        
        // 显示压力值
        ssd1306_SetCursor(32, 46);
        int ret = sprintf(g_pressureline, ": %.2f kPa", pressure_kpa);
        if (ret > 0) {
            ssd1306_DrawString(g_pressureline, Font_7x10, White);
        }
        //显示原始电压值
        ssd1306_SetCursor(32, 55);
        sprintf(g_pressureline, "Voltage: %d mV", voltage_mv);
        ssd1306_DrawString(g_pressureline, Font_7x10, White);
    } 
    else {
        ssd1306_SetCursor(10, 56);
        ssd1306_DrawString("ADC Read Error!", Font_7x10, White);
    }

}

void angle_sensor_display_task(void)
{
    uint16_t voltage_mv = 0;
    float angle = 0.0f;
    
    
    // 读取ADC并转换为压力值
    if (adc_port_read(ANGLE_ADC_CHANNEL_x, &voltage_mv) == 0) {
        angle = convert_voltage_to_angle(voltage_mv);
        
        // 显示水压值
        ssd1306_SetCursor(48, 3);
        int ret = sprintf(g_angleline, ": %.2f kPa", angle);
        if (ret > 0) {
            ssd1306_DrawString(g_angleline, Font_7x10, White);
        }
        //显示原始电压值
        ssd1306_SetCursor(48, 23);
        sprintf(g_angleline, "Voltage: %d mV", voltage_mv);
        ssd1306_DrawString(g_angleline, Font_7x10, White);
    } 
    else {
        ssd1306_SetCursor(10, 56);
        ssd1306_DrawString("ADC Read Error!", Font_7x10, White);
    }

}

static void *pressure_task(const char *arg)
{
    unused(arg);
    printf("Water Pressure Sensor Task Start\n");
    
    pressure_sensor_init();
    
    while (1) {
        pressure_sensor_display_task();
        osal_msleep(DELAY_1000MS);
    }
    
    uapi_adc_deinit();
    return NULL;
}

void pressure_entry(void)
{
    osal_task *task_handle = NULL;
    osal_kthread_lock();
    task_handle = osal_kthread_create((osal_kthread_handler)pressure_task, 
                                     0, "WaterPressureTask", 
                                     I2C_TASK_STACK_SIZE);
    if (task_handle != NULL) {
        osal_kthread_set_priority(task_handle, I2C_TASK_PRIO);
    }
    osal_kthread_unlock();
}
