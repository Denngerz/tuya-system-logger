#include <syslog.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include "tuya_cacert.h"
#include "lg_error.h"
#include "tuya_client.h"
#include <libtuya-include/tuya_error_code.h>
#define TUYA_HOST "m1.tuyacn.com"
#define TUYA_PORT 8883

static tuya_mqtt_context_t client;

static void on_connected(tuya_mqtt_context_t *ctx, void *user_data)
{
    (void)ctx;
    (void)user_data;
    syslog(LOG_INFO, "connected to Tuya cloud");
}

static void on_disconnect(tuya_mqtt_context_t *ctx, void *user_data)
{
    (void)ctx;
    (void)user_data;
    syslog(LOG_WARNING, "disconnected from Tuya cloud");
}

static int check_action_type(cJSON *root, const tuyalink_message_t *msg, const char *action_name){
    cJSON *code = cJSON_GetObjectItem(root, "actionCode");
    if(!cJSON_IsString(code) || strcmp(code->valuestring, action_name) != 0){
        syslog(LOG_WARNING, "unknown action: %s", msg->data_string);
        return LG_BAD_FUNC_ARG;
    }

    return LG_SUCCESS;
}

static int handle_save_text_action(cJSON *root){
    cJSON *params = cJSON_GetObjectItem(root, "inputParams");
    cJSON *text   = cJSON_GetObjectItem(params, "text");

    if(!cJSON_IsString(text)){
        syslog(LOG_ERR, "action: missing text parameter");
        return LG_BAD_FUNC_ARG;
    }
    FILE *f = fopen("/tmp/tuya_action.log", "a");
    if(f == NULL){
        syslog(LOG_ERR, "fopen /tmp/tuya_action.log: %s", strerror(errno));
        return LG_BAD_PATH_ERROR;
    } 
    else {
        fprintf(f, "%s\n", text->valuestring);
        fclose(f);
        syslog(LOG_INFO, "action: saved \"%s\"", text->valuestring);
        return LG_SUCCESS;
    }
}

static void on_messages(tuya_mqtt_context_t *ctx, void *user_data, const tuyalink_message_t *msg)
{
    (void)ctx;
    (void)user_data;
    switch (msg->type) {
    case THING_TYPE_ACTION_EXECUTE:
        syslog(LOG_INFO, "action: %s", msg->data_string);
        if(msg->data_string == NULL){
            syslog(LOG_WARNING, "action without data");
            break;
        }

        cJSON *root = cJSON_Parse(msg->data_string);
        if(root == NULL){
            syslog(LOG_ERR, "action: invalid JSON");
            break;
        }

        if(check_action_type(root, msg, "save_text") == LG_SUCCESS){
            handle_save_text_action(root);
        }
        
        cJSON_Delete(root);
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
        .timeout_ms = 5000,
        .on_connected = on_connected,
        .on_disconnect = on_disconnect,
        .on_messages = on_messages,
    });
    if(ret != OPRT_OK){
        syslog(LOG_ERR, "tuya_mqtt_init failed: %d", ret);
        return LG_SOCKET_ERROR_E;
    }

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
    if(tuyalink_thing_property_report(&client, NULL, json) < 0){
        syslog(LOG_ERR, "property report failed");
        return LG_SOCKET_ERROR_E;
    }
    return LG_SUCCESS;
}

void tuya_client_deinit(void){
    tuya_mqtt_disconnect(&client);
    tuya_mqtt_deinit(&client);
}