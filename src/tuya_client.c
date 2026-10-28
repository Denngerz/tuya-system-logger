#include "tuya_client.h"
#include "tuyalink_core.h"
#include "tuya_error_code.h"
#include "tuya_cacert.h"
#include "lg_error.h"

#define TUYA_HOST "m1.tuyaeu.com"
#define TUYA_PORT 8883

static tuya_mqtt_context_t client;

static void on_connected(tuya_mqtt_context_t *ctx, void *user_data)
{
    syslog(LOG_INFO, "connected to Tuya cloud");
}

static void on_disconnect(tuya_mqtt_context_t *ctx, void *user_data)
{
    syslog(LOG_WARNING, "disconnected from Tuya cloud");
}

static void on_messages(tuya_mqtt_context_t *ctx, void *user_data, const tuyalink_message_t *msg)
{
    switch (msg->type) {
    case THING_TYPE_ACTION_EXECUTE:
        syslog(LOG_INFO, "action: %s", msg->data_string);
        // parse msg->data_json, append the text to /tmp/tuya_action.log
        break;
    default:
        break;
    }
}

int tuya_client_init(const char *device_id, const char *device_secret)
{
    int ret = tuya_mqtt_init(&client, &(const tuya_mqtt_config_t){
        .host = TUYA_HOST,
        .port = TUYA_PORT,
        .cacert = (const uint8_t *)tuya_cacert_pem,
        .cacert_len = sizeof(tuya_cacert_pem),
        .device_id = device_id,
        .device_secret = device_secret,
        .keepalive = 100,
        .timeout_ms = 2000,
        .on_connected = on_connected,
        .on_disconnect = on_disconnect,
        .on_messages = on_messages,
    });
    if(ret != OPRT_OK){
        syslog(LOG_ERR, "tuya_mqtt_init failed: %d", ret);
        return LG_SOCKET_ERROR_E;
    }
static tuya_mqtt_context_t client;
    ret = tuya_mqtt_connect(&client);
    if(ret != OPRT_OK){
        syslog(LOG_ERR, "tuya_mqtt_connect failed: %d", ret);
        tuya_mqtt_deinit(&client);
        return LG_SOCKET_ERROR_E;
    }

    syslog(LOG_INFO, "connecting to %s:%d", TUYA_HOST, TUYA_PORT);
    return LG_SUCCESS;
}

void tuya_client_loop(void)
{
    tuya_mqtt_loop(&client);
}

int tuya_client_report(const char *json)
{
    if(!tuya_mqtt_connected(&client)){
        return LG_NOT_READY_ERROR;
    }
    if(tuyalink_thing_property_report(&client, NULL, json) != OPRT_OK){
        syslog(LOG_ERR, "property report failed");
        return LG_SOCKET_ERROR_E;
    }
    return LG_SUCCESS;
}

void tuya_client_deinit(void){
    tuya_mqtt_discinnect(&client);
    tuya_mqtt_deinit(&client);
}