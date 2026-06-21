/*
# Copyright (C) 2024 HiHope Open Source Organization .
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#     http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.
 */
#include "securec.h"
#include "errcode.h"
#include "osal_addr.h"
#include "sle_common.h"
#include "sle_errcode.h"
#include "sle_ssap_server.h"
#include "sle_connection_manager.h"
#include "sle_device_discovery.h"
#include "../inc/SLE_Server_adv.h"
#include "../inc/SLE_Server.h"

#include "cmsis_os2.h"
#include "debug_print.h"
#include "soc_osal.h"
#include "app_init.h"
#include "common_def.h"
#include "D:\fbb_ws634\fbb_ws63\src\application\samples\wifi\ohos_connect\hilink_adapt\include\oh_sle_ssap_client.h"

#include "MQTTClient.h" 
#include "MQTTClientPersistence.h" 
#include "osal_debug.h" 
#include "los_memory.h" 
#include "los_task.h" 
#include "cJSON.h"
 
#define QOS 0 
#define TIMEOUT 10000L 
#define KEEPALIVEINTERVAL 20 
#define CLEANSESSION 1 
#define SLE_MTU_SIZE_DEFAULT 512     

#define USE_SSL 0

#define ADDRESS "tcp://YOUR_IOTDA_DEVICE_ENDPOINT"
//#define USERNAME    "YOUR_DEVICE_ID"
//#define PASSWORD    "YOUR_DEVICE_SECRET"
//#define CLIENTID    "YOUR_CLIENT_ID"

#define USERNAME1    "YOUR_DEVICE_ID_1"
#define PASSWORD1    "YOUR_DEVICE_SECRET_1"
#define CLIENTID1    "YOUR_CLIENT_ID_1"

#define USERNAME2    "YOUR_DEVICE_ID_2"
#define PASSWORD2    "YOUR_DEVICE_SECRET_2"
#define CLIENTID2    "YOUR_CLIENT_ID_2"

#define USERNAME3    "YOUR_DEVICE_ID_3"
#define PASSWORD3    "YOUR_DEVICE_SECRET_3"
#define CLIENTID3    "YOUR_CLIENT_ID_3"

static MQTTClient client1;
static MQTTClient client2;
static MQTTClient client3;
void publish(MQTTClient client, char *topic, char *payload) ;

#define SLE_CONN_STATUS_LED_INDICATOR 0
#if SLE_CONN_STATUS_LED_INDICATOR
#include "LED_Indicator.h"

#endif

#define OCTET_BIT_LEN 8
#define UUID_LEN_2 2

#define encode2byte_little(_ptr, data)                     \
    do {                                                   \
        *(uint8_t *)((_ptr) + 1) = (uint8_t)((data) >> 8); \
        *(uint8_t *)(_ptr) = (uint8_t)(data);              \
    } while (0)

/* sle server app uuid for sample */
static char g_sle_uuid_app_uuid[UUID_LEN_2] = {0x0, 0x0};
/* server property value for sample */
static char g_sle_property_value[OCTET_BIT_LEN] = {0x0, 0x0, 0x0, 0x0, 0x0, 0x0};
/* sle connect id */
//static uint16_t g_conn_id = 0;
#define MAX_CONNECTIONS 5
static uint16_t g_conn_ids[MAX_CONNECTIONS] = {0}; // 存储多个 conn_id
static uint8_t g_conn_count = 0;

/* sle server id */
static uint8_t g_server_id = 0;
/* sle service handle */
static uint16_t g_service_handle = 0;
/* sle ntf property handle */
static uint16_t g_property_handle = 0;

void publish(MQTTClient client, char *topic, char *payload) 
{
    MQTTClient_message message = MQTTClient_message_initializer;
    message.payload = payload;
    message.payloadlen = strlen(payload);
    message.qos = QOS;
    message.retained = 0;
    MQTTClient_deliveryToken token;
    MQTTClient_publishMessage5(client, topic, &message, &token);
    MQTTClient_waitForCompletion(client, token, TIMEOUT);
    printf("Send `%s` to topic `%s` \n", payload, topic);
}

// Define the on_message callback function to print the content of the messages received by the subscribed topic
static int on_message(void *context, char *topicName, int topicLen, MQTTClient_message *message) 
{
    UNUSED(context);
    UNUSED(topicLen);
    char *payload = message->payload;
    printf("Received `%s` from `%s` topic \n", payload, topicName);
    MQTTClient_freeMessage(&message);
    MQTTClient_free(topicName);
    return 1;
}

int mqtt_client_init(MQTTClient *client, const char *username, const char *password, const char *clientId) 
{
    int rc;
    MQTTResponse ret;
    MQTTClient_init_options ops;
    ops.do_openssl_init = 0;
    MQTTClient_global_init(&ops);
    printf("[DEBUG] MQTTClient_global_init done\n");

    MQTTClient_createOptions create_opts = { {'M', 'Q', 'C', 'O'}, 0, MQTTVERSION_5 };

    rc = MQTTClient_createWithOptions(client, ADDRESS, clientId, MQTTCLIENT_PERSISTENCE_DEFAULT, NULL, &create_opts);
    if (rc != MQTTCLIENT_SUCCESS) {
        printf("[ERROR]Failed to create mqtt client, return code %d\n", rc);
        return -1;
    }
    // 设置MQTT消息接受回调函数
    MQTTClient_setCallbacks(*client, NULL, NULL, on_message, NULL);
    MQTTClient_connectOptions conn_opts = MQTTClient_connectOptions_initializer5;
    conn_opts.username = username;
    conn_opts.password = password;
    MQTTProperties props = MQTTProperties_initializer;
    MQTTProperties willProps = MQTTProperties_initializer;

    
    ret = MQTTClient_connect5(*client, &conn_opts, &props, &willProps);
    if (ret.reasonCode == MQTTREASONCODE_SUCCESS) {
        printf("Connected to MQTT Broker!\n");
    } else {
        printf("failed to connect to MQTT Broker, return code %d\n", (int8_t)ret.reasonCode);
        MQTTResponse_free(ret);
        return -1;
    }
    MQTTResponse_free(ret);

    return 0;
}
/**
 * 处理从SLE收到的数据
 */
static void example_sle_sever_write_request_cbk(ssaps_req_write_cb_t *write_cb_para)
{
    unused(write_cb_para);
    /*publish(client1, 
        "$oc/devices/YOUR_DEVICE_ID_1/sys/properties/report", 
        (char*)write_cb_para->value); */   

    char *payload = (char *)write_cb_para->value;

    cJSON *root = cJSON_Parse(payload);
    if (!root) {
        printf("JSON parse error!\n");
        return;
    }
    cJSON *deviceIdItem = cJSON_GetObjectItem(root, "deviceId");
    if (!cJSON_IsString(deviceIdItem)) {
        printf("deviceId missing or invalid!\n");
        cJSON_Delete(root);
        return;
    }
    const char *deviceId = deviceIdItem->valuestring;

    if (strcmp(deviceId, "client01") == 0) {
        publish(client1, "$oc/devices/YOUR_DEVICE_ID_1/sys/properties/report", payload);
    } else if (strcmp(deviceId, "client02") == 0) {
        publish(client2, "$oc/devices/YOUR_DEVICE_ID_2/sys/properties/report", payload);
    } else if (strcmp(deviceId, "client03") == 0) {
        publish(client3, "$oc/devices/YOUR_DEVICE_ID_3/sys/properties/report", payload);
    } else {
        printf("Unknown deviceId: %s\n", deviceId);
    }
    cJSON_Delete(root);
}

int mqtt_init(void) 
{
    mqtt_client_init(&client1, USERNAME1, PASSWORD1, CLIENTID1);
    mqtt_client_init(&client2, USERNAME2, PASSWORD2, CLIENTID2);
    mqtt_client_init(&client3, USERNAME3, PASSWORD3, CLIENTID3);
    return 0;
}

static uint8_t sle_uuid_base[] = {0x37, 0xBE, 0xA8, 0x80, 0xFC, 0x70, 0x11, 0xEA,
                                  0xB7, 0x20, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

static void example_sle_uuid_set_base(sle_uuid_t *out)
{
    (void)memcpy_s(out->uuid, SLE_UUID_LEN, sle_uuid_base, SLE_UUID_LEN);
    out->len = UUID_LEN_2;
}

static void example_sle_uuid_setu2(uint16_t u2, sle_uuid_t *out)
{
    example_sle_uuid_set_base(out);
    out->len = UUID_LEN_2;
    encode2byte_little(&out->uuid[14], u2);
}

static void example_ssaps_read_request_cbk(uint8_t server_id,
                                           uint16_t conn_id,
                                           ssaps_req_read_cb_t *read_cb_para,
                                           errcode_t status)
{
    PRINT("[SLE Server] ssaps read request cbk server_id:0x%x, conn_id:0x%x, handle:0x%x, type:0x%x, status:0x%x\r\n",
          server_id, conn_id, read_cb_para->handle, read_cb_para->type, status);
}

static void example_ssaps_write_request_cbk(uint8_t server_id,
                                            uint16_t conn_id,
                                            ssaps_req_write_cb_t *write_cb_para,
                                            errcode_t status)
{
    PRINT("[SLE Server] ssaps write request cbk server_id:0x%x, conn_id:0x%x, handle:0x%x, status:0x%x\r\n", server_id,
          conn_id, write_cb_para->handle, status);

    PRINT("[SLE Server] data leng = %u\r\n", write_cb_para->length);
    PRINT("[SLE Server] data = %s\r\n", (char*)write_cb_para->value);
    // for (uint16_t idx = 0; idx < write_cb_para->length; idx++) {
    //     PRINT("[SLE Server] write request cbk[%u] 0x%02x\r\n", idx, write_cb_para->value[idx]);
    // }

    if (status == ERRCODE_SUCC) {
        example_sle_sever_write_request_cbk(write_cb_para);
    }
}

static void example_ssaps_mtu_changed_cbk(uint8_t server_id,
                                          uint16_t conn_id,
                                          ssap_exchange_info_t *mtu_size,
                                          errcode_t status)
{
    PRINT("[SLE Server] ssaps mtu changed cbk server_id:0x%x, conn_id:0x%x, mtu_size:0x%x, status:0x%x\r\n", server_id,
          conn_id, mtu_size->mtu_size, status);
}

static void example_ssaps_start_service_cbk(uint8_t server_id, uint16_t handle, errcode_t status)
{
    PRINT("[SLE Server] start service cbk server_id:0x%x, handle:0x%x, status:0x%x\r\n", server_id, handle, status);
}

static errcode_t example_sle_ssaps_register_cbks(void)
{
    ssaps_callbacks_t ssaps_cbk = {0};
    ssaps_cbk.start_service_cb = example_ssaps_start_service_cbk;
    ssaps_cbk.mtu_changed_cb = example_ssaps_mtu_changed_cbk;
    ssaps_cbk.read_request_cb = example_ssaps_read_request_cbk;
    ssaps_cbk.write_request_cb = example_ssaps_write_request_cbk;
    return ssaps_register_callbacks(&ssaps_cbk);
}

static errcode_t example_sle_server_service_add(void)
{
    errcode_t ret = ERRCODE_FAIL;
    sle_uuid_t service_uuid = {0};
    example_sle_uuid_setu2(SLE_UUID_SERVER_SERVICE, &service_uuid);
    ret = ssaps_add_service_sync(g_server_id, &service_uuid, true, &g_service_handle);
    if (ret != ERRCODE_SUCC) {
        PRINT("[SLE Server] sle uuid add service fail, ret:0x%x\r\n", ret);
        return ERRCODE_FAIL;
    }

    PRINT("[SLE Server] sle uuid add service service_handle: %u\r\n", g_service_handle);

    return ERRCODE_SUCC;
}

static errcode_t example_sle_server_property_add(void)
{
    errcode_t ret = ERRCODE_FAIL;
    ssaps_property_info_t property = {0};
    ssaps_desc_info_t descriptor = {0};
    uint8_t ntf_value[] = {0x01, 0x0};

    property.permissions = SSAP_PERMISSION_READ | SSAP_PERMISSION_WRITE;
    example_sle_uuid_setu2(SLE_UUID_SERVER_PROPERTY, &property.uuid);
    property.value = osal_vmalloc(sizeof(g_sle_property_value));
    if (property.value == NULL) {
        PRINT("[SLE Server] sle property mem fail\r\n");
        return ERRCODE_MALLOC;
    }

    if (memcpy_s(property.value, sizeof(g_sle_property_value), g_sle_property_value, sizeof(g_sle_property_value)) !=
        EOK) {
        osal_vfree(property.value);
        PRINT("[SLE Server] sle property mem cpy fail\r\n");
        return ERRCODE_MEMCPY;
    }
    ret = ssaps_add_property_sync(g_server_id, g_service_handle, &property, &g_property_handle);
    if (ret != ERRCODE_SUCC) {
        PRINT("[SLE Server] sle uuid add property fail, ret:0x%x\r\n", ret);
        osal_vfree(property.value);
        return ERRCODE_FAIL;
    }

    PRINT("[SLE Server] sle uuid add property property_handle: %u\r\n", g_property_handle);

    descriptor.permissions = SSAP_PERMISSION_READ | SSAP_PERMISSION_WRITE;
    descriptor.value = osal_vmalloc(sizeof(ntf_value));
    if (descriptor.value == NULL) {
        PRINT("[SLE Server] sle descriptor mem fail\r\n");
        osal_vfree(property.value);
        return ERRCODE_MALLOC;
    }
    if (memcpy_s(descriptor.value, sizeof(ntf_value), ntf_value, sizeof(ntf_value)) != EOK) {
        PRINT("[SLE Server] sle descriptor mem cpy fail\r\n");
        osal_vfree(property.value);
        osal_vfree(descriptor.value);
        return ERRCODE_MEMCPY;
    }
    ret = ssaps_add_descriptor_sync(g_server_id, g_service_handle, g_property_handle, &descriptor);
    if (ret != ERRCODE_SUCC) {
        PRINT("[SLE Server] sle uuid add descriptor fail, ret:0x%x\r\n", ret);
        osal_vfree(property.value);
        osal_vfree(descriptor.value);
        return ERRCODE_FAIL;
    }
    osal_vfree(property.value);
    osal_vfree(descriptor.value);
    return ERRCODE_SUCC;
}

static errcode_t example_sle_server_add(void)
{
    errcode_t ret = ERRCODE_FAIL;
    sle_uuid_t app_uuid = {0};

    PRINT("[SLE Server] sle uuid add service in\r\n");
    app_uuid.len = sizeof(g_sle_uuid_app_uuid);
    if (memcpy_s(app_uuid.uuid, app_uuid.len, g_sle_uuid_app_uuid, sizeof(g_sle_uuid_app_uuid)) != EOK) {
        return ERRCODE_MEMCPY;
    }
    ssaps_register_server(&app_uuid, &g_server_id);

    if (example_sle_server_service_add() != ERRCODE_SUCC) {
        ssaps_unregister_server(g_server_id);
        return ERRCODE_FAIL;
    }

    if (example_sle_server_property_add() != ERRCODE_SUCC) {
        ssaps_unregister_server(g_server_id);
        return ERRCODE_FAIL;
    }
    PRINT("[SLE Server] sle uuid add service, server_id:0x%x, service_handle:0x%x, property_handle:0x%x\r\n",
          g_server_id, g_service_handle, g_property_handle);
    ret = ssaps_start_service(g_server_id, g_service_handle);
    if (ret != ERRCODE_SUCC) {
        PRINT("[SLE Server] sle uuid add service fail, ret:0x%x\r\n", ret);
        return ERRCODE_FAIL;
    }
    PRINT("[SLE Server] sle uuid add service out\r\n");
    return ERRCODE_SUCC;
}

static void example_sle_connect_state_changed_cbk(uint16_t conn_id,
                                                  const sle_addr_t *addr,
                                                  sle_acb_state_t conn_state,
                                                  sle_pair_state_t pair_state,
                                                  sle_disc_reason_t disc_reason)
{
    PRINT(
        "[SLE Server] connect state changed conn_id:0x%02x, conn_state:0x%x, pair_state:0x%x, \
        disc_reason:0x%x\r\n",
        conn_id, conn_state, pair_state, disc_reason);
    PRINT("[SLE Server] connect state changed addr:%02x:**:**:**:%02x:%02x\r\n", addr->addr[0], addr->addr[4],
          addr->addr[5]);
    //g_conn_id = conn_id;

    if (conn_state == SLE_ACB_STATE_CONNECTED && g_conn_count < MAX_CONNECTIONS) {
        // 添加新连接
        bool found = false;
        for (int i = 0; i < g_conn_count; ++i) {
            if (g_conn_ids[i] == conn_id) {
                found = true;
                break;
            }
        SsapcExchangeInfo info = {0};
        info.mtuSize = SLE_MTU_SIZE_DEFAULT;
        info.version = 1;
        SsapcExchangeInfoReq(0, conn_id, &info);
        example_sle_server_adv_init(); // 广播恢复，供其他设备连接
        }
        if (!found) {
            g_conn_ids[g_conn_count++] = conn_id;
            PRINT("[SLE Server] Added conn_id: %u. Total connections: %u\n", conn_id, g_conn_count);
        }
    } else if (conn_state == SLE_ACB_STATE_DISCONNECTED) {
        // 删除断开连接
        bool removed = false;
        for (int i = 0; i < g_conn_count; ++i) {
            if (g_conn_ids[i] == conn_id) {
                for (int j = i; j < g_conn_count - 1; ++j) {
                    g_conn_ids[j] = g_conn_ids[j + 1];
                }
                g_conn_ids[g_conn_count - 1] = 0;
                g_conn_count--;
                removed = true;
                break;
            }
        }
        if (removed) {
            PRINT("[SLE Server] Removed conn_id: %u. Total connections: %u\n", conn_id, g_conn_count);
        }
    }
}

static void example_sle_pair_complete_cbk(uint16_t conn_id, const sle_addr_t *addr, errcode_t status)
{
    PRINT("[SLE Server] pair complete conn_id:0x%02x, status:0x%x\r\n", conn_id, status);
    PRINT("[SLE Server] pair complete addr:%02x:**:**:**:%02x:%02x\r\n", addr->addr[0], addr->addr[4], addr->addr[5]);
}

static errcode_t example_sle_conn_register_cbks(void)
{
    sle_connection_callbacks_t conn_cbks = {0};
    conn_cbks.connect_state_changed_cb = example_sle_connect_state_changed_cbk;
    conn_cbks.pair_complete_cb = example_sle_pair_complete_cbk;
    return sle_connection_register_callbacks(&conn_cbks);
}

static int example_sle_gateway_server_task(const char *arg)
{
#if SLE_CONN_STATUS_LED_INDICATOR
    errcode_t ret = ERRCODE_FAIL;
    uint16_t size = 0;
    uint16_t last_size = 0;
    bool first_indicate = true;
#endif

    unused(arg);

    (void)osal_msleep(5000); /* 延时5s，等待SLE初始化完毕 */

    PRINT("[SLE Server] try enable.\r\n");
    /* 使能SLE */
    if (enable_sle() != ERRCODE_SUCC) {
        PRINT("[SLE Server] sle enbale fail !\r\n");
        return -1;
    }

    /* 注册连接管理回调函数 */
    if (example_sle_conn_register_cbks() != ERRCODE_SUCC) {
        PRINT("[SLE Server] sle conn register cbks fail !\r\n");
        return -1;
    }

    /* 注册 SSAP server 回调函数 */
    if (example_sle_ssaps_register_cbks() != ERRCODE_SUCC) {
        PRINT("[SLE Server] sle ssaps register cbks fail !\r\n");
        return -1;
    }

    /* 注册Server, 添加Service和property, 启动Service */
    if (example_sle_server_add() != ERRCODE_SUCC) {
        PRINT("[SLE Server] sle server add fail !\r\n");
        return -1;
    }

    /* 设置设备公开，并公开设备 */
    if (example_sle_server_adv_init() != ERRCODE_SUCC) {
        PRINT("[SLE Server] sle server adv fail !\r\n");
        return -1;
    }

    PRINT("[SLE Server] init ok\r\n");

#if SLE_CONN_STATUS_LED_INDICATOR
    size = 0;
    last_size = 0;

    do {
        (void)osal_msleep(1000); /* 延时1s，每个1s判断一次是否有SLE设备连接 */

        ret = sle_get_paired_devices_num(&size);
        if (ret != ERRCODE_SUCC) {
            PRINT("[SLE Server] get paired devices num fail\r\n");
            continue;
        }

        PRINT("[SLE Server] paired_devices_num %u\r\n", size);

        if (size == 0 && (last_size != 0 || first_indicate)) { /* 配对的对端设备数量为0，且之前配对的对端设备数量不为0。或者，配对的对端设备数量为0，且是第一次操作指示灯
                                                                */
            example_sle_connect_indicator_exit();
            example_sle_disconnect_indicator_entry();
            first_indicate = false;
        } else if (size != 0 && (last_size == 0 || first_indicate)) {
            example_sle_disconnect_indicator_exit();
            example_sle_connect_indicator_entry();
            first_indicate = false;
        }
        last_size = size;
    } while (1);
#endif

    return 0;
}

#define WIFI_SLE_COEXIST_SER_TASK_PRIO 24
#define WIFI_SLE_COEXIST_SER_STACK_SIZE 0x2000

static void example_sle_gateway_server_entry(void)
{
    osal_task *task_handle = NULL;

    osal_kthread_lock();
    task_handle = osal_kthread_create((osal_kthread_handler)example_sle_gateway_server_task, 0,
                                      "SLEGatewayServerTask", WIFI_SLE_COEXIST_SER_STACK_SIZE);
    if (task_handle != NULL) {
        osal_kthread_set_priority(task_handle, WIFI_SLE_COEXIST_SER_TASK_PRIO);
        osal_kfree(task_handle);
    }
    osal_kthread_unlock();
}

/* Run the example_wifi_sle_coexist_client_entry. */
app_run(example_sle_gateway_server_entry);
