#include <stdio.h>
#include <stdlib.h>
#include "cmsis_os2.h"
#include "pinctrl.h"
#include "i2c.h"
#include "app_init.h"

#define C081_NFC_DEMO_TASK_STK_SIZE 4096
#define C081_NFC_DEMO_TASK_PRIORITY 25
#define HI_I2C_IDX_0 0
#define HI_I2C_IDX_BAUDRATE 400000
#define PIN_MODE_I2C 2  // 假设I2C功能对应模式2
#define PIN_PULL_UP 1   // 上拉模式

#define MAIN_IRQ 0x00
#define FIFO_IRQ 0x01
#define FIFO_FLUSH 0x02
#define FIFO_WORDCNT 0x03
#define MAIN_IRQ_FIFO (1 << 0)
#define MAIN_IRQ_AUX (1 << 1)
#define MAIN_IRQ_RX_START (1 << 2)
#define MAIN_IRQ_RX_DONE (1 << 3)
#define FIFO_IRQ_WL (1 << 0)
#define FM11_E2_BLOCK_SIZE 32
#define FM11_E2_USER_ADDR 0x000

osThreadId_t g_c081_nfc_demo_task_id;
uint8_t fm327_fifo[256];
uint8_t irq_data_in = 0;
uint8_t irq_data_wl = 0;

errcode_t fm11_write_reg(uint8_t reg, uint8_t value)
{
    uint8_t wbuf[2] = {reg, value};
    i2c_data_t data = {
        .send_buf = wbuf,
        .send_len = 2,
        .receive_buf = NULL,
        .receive_len = 0
    };
    return uapi_i2c_master_write(I2C_BUS_0, 0x50, &data);
}

uint8_t fm11_read_reg(uint8_t reg)
{
    uint8_t rbuf;
    i2c_data_t data = {
        .send_buf = &reg,
        .send_len = 1,
        .receive_buf = &rbuf,
        .receive_len = 1
    };
    if (uapi_i2c_master_writeread(I2C_BUS_0, 0x50, &data) != ERRCODE_SUCC) {
        return 0xFF;
    }
    return rbuf;
}

errcode_t fm11_read_fifo(uint8_t len, uint8_t *buf)
{
    uint8_t reg = 0x10;  // FIFO寄存器地址
    i2c_data_t data = {
        .send_buf = &reg,
        .send_len = 1,
        .receive_buf = buf,
        .receive_len = len
    };
    return uapi_i2c_master_writeread(I2C_BUS_0, 0x50, &data);
}

// EEPROM写操作
errcode_t eep_write_page(uint8_t *wbuf, uint16_t addr, uint8_t len)
{
    uint8_t header[2] = {(uint8_t)(addr >> 8), (uint8_t)(addr & 0xFF)};
    uint8_t *full_buf = malloc(len + 2);
    
    if (!full_buf) return ERRCODE_I2C_NO_VALID_DATA;
    
    full_buf[0] = header[0];
    full_buf[1] = header[1];
    memcpy(full_buf + 2, wbuf, len);
    
    i2c_data_t data = {
        .send_buf = full_buf,
        .send_len = len + 2,
        .receive_buf = NULL,
        .receive_len = 0
    };
    
    errcode_t ret = uapi_i2c_master_write(I2C_BUS_0, 0x50, &data);
    free(full_buf);
    return ret;
}

void fm11_write_eep(uint16_t addr, uint32_t len, uint8_t *wbuf)
{
    uint8_t offset;
    if (addr < FM11_E2_USER_ADDR) return;
    
    if (addr % FM11_E2_BLOCK_SIZE) {
        offset = FM11_E2_BLOCK_SIZE - (addr % FM11_E2_BLOCK_SIZE);
        if (len > offset) {
            eep_write_page(wbuf, addr, offset);
            addr += offset;
            wbuf += offset;
            len -= offset;
        } else {
            eep_write_page(wbuf, addr, len);
            len = 0;
        }
    }
    
    while (len) {
        if (len >= FM11_E2_BLOCK_SIZE) {
            eep_write_page(wbuf, addr, FM11_E2_BLOCK_SIZE);
            addr += FM11_E2_BLOCK_SIZE;
            wbuf += FM11_E2_BLOCK_SIZE;
            len -= FM11_E2_BLOCK_SIZE;
        } else {
            eep_write_page(wbuf, addr, len);
            len = 0;
        }
    }
}

void nfc_init(void)
{
    uint8_t wbuf[5] = {0x05, 0x78, 0xF7, 0x90, 0x02};
    fm11_write_eep(0x3B1, 1, &wbuf[1]);
    fm11_write_eep(0x3B5, 1, &wbuf[3]);
}

uint32_t fm11_data_recv(uint8_t *rbuf)
{
    uint32_t rlen = 0;
    uint8_t irq, temp;
    uint32_t ret;
    
    while (1) {
        irq_data_wl = 0;
        irq = fm11_read_reg(MAIN_IRQ);
        
        if (irq & MAIN_IRQ_FIFO) {
            ret = fm11_read_reg(FIFO_IRQ);
            if (ret & FIFO_IRQ_WL) {
                irq_data_wl = 1;
            }
        }
        
        if (irq & MAIN_IRQ_AUX) {
            // fm11_read_reg(AUX_IRQ);
            fm11_write_reg(FIFO_FLUSH, 0xFF);
        }
        
        if (irq & MAIN_IRQ_RX_START) {
            irq_data_in = 1;
        }
        
        if (irq_data_in && irq_data_wl) {
            irq_data_wl = 0;
            fm11_read_fifo(24, &rbuf[rlen]);
            rlen += 24;
        }
        
        if (irq & MAIN_IRQ_RX_DONE) {
            temp = fm11_read_reg(FIFO_WORDCNT) & 0x3F;
            fm11_read_fifo(temp, &rbuf[rlen]);
            rlen += temp;
            irq_data_in = 0;
            break;
        }
        
        osDelay(1);  // 1ms延时
    }
    
    return rlen;
}

void fm11_t4t(void)
{
    printf("T4T protocol processing\n");
    
    uint8_t response[] = {0x90, 0x00};  // 成功响应
    i2c_data_t data = {
        .send_buf = response,
        .send_len = sizeof(response),
        .receive_buf = NULL,
        .receive_len = 0
    };
    uapi_i2c_master_write(I2C_BUS_0, 0x50, &data);
}

void app_i2c_nfc_demo(void *argument)
{
    // 初始化I2C
    uapi_i2c_master_init(I2C_BUS_0, HI_I2C_IDX_BAUDRATE, 0);
    printf("%d", argument);

    // 可选的NFC芯片配置
    // nfc_init();
    
    uint32_t rflen;
    
    while (1) {
        rflen = fm11_data_recv(fm327_fifo);
        if (rflen > 0) {
            // 打印接收到的数据
            printf("Received NFC data (%d bytes):\n", rflen);
            for (uint32_t i = 0; i < rflen; i++) {
                printf("%02X ", fm327_fifo[i]);
                if ((i + 1) % 16 == 0) printf("\n");
            }
            printf("\n");
            
            // 处理T4T协议
            fm11_t4t();
            irq_data_in = 0;
        }
        osDelay(10);  // 10ms延时
    }
}

void nfc_task_create(void)
{
    osThreadAttr_t taskOptions = {
        .name = "nfcTask",
        .attr_bits = 0,
        .cb_mem = NULL,
        .cb_size = 0,
        .stack_mem = NULL,
        .stack_size = C081_NFC_DEMO_TASK_STK_SIZE,
        .priority = osPriorityNormal
    };
    
    g_c081_nfc_demo_task_id = osThreadNew(app_i2c_nfc_demo, NULL, &taskOptions);
}

void configure_i2c_pins(void)
{
    // 设置GPIO14为I2C_SCL功能
    uapi_pin_set_mode(GPIO_14, PIN_MODE_I2C);
    uapi_pin_set_pull(GPIO_14, PIN_PULL_UP);
    
    // 设置GPIO13为I2C_SDA功能
    uapi_pin_set_mode(GPIO_13, PIN_MODE_I2C);
    uapi_pin_set_pull(GPIO_13, PIN_PULL_UP);
}

static void template_demo(void)
{
    printf("NFC Demo Start\n");
    
    uapi_pin_init();
    
    configure_i2c_pins();
    
    nfc_task_create();
}

app_run(template_demo);
