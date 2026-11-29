#include "knob_setup.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "esp_netif.h"
#include "lwip/sockets.h"

#define PREFIX "KNOB/1 "
#define REQUEST_LIMIT 4096

static bool valid_service(const knob_setup *s) {
    return s && s->product && s->product[0] && s->unit && s->unit[0] && s->setup_open && s->settings;
}

static char *dispatch(const knob_setup *s, const char *wire, bool serial) {
    cJSON *req = cJSON_ParseWithOpts(wire, NULL, true);
    if (!req) return NULL;
    cJSON *op = cJSON_GetObjectItemCaseSensitive(req, "op");
    cJSON *args = cJSON_GetObjectItemCaseSensitive(req, "args");
    cJSON *seq = cJSON_GetObjectItemCaseSensitive(req, "seq");
    cJSON *reply = cJSON_CreateObject();
    char *encoded = NULL;
    if (!reply || !cJSON_IsString(op) || !cJSON_IsObject(args)) goto done;
    if (serial) {
        if (!cJSON_IsNumber(seq) || !(seq->valuedouble >= 1 && seq->valuedouble <= UINT32_MAX) ||
            (double)(uint32_t)seq->valuedouble != seq->valuedouble ||
            !cJSON_AddNumberToObject(reply, "seq", seq->valuedouble)) goto done;
    }
    cJSON *result = cJSON_AddObjectToObject(reply, "result");
    if (!result) goto done;
    const char *name = op->valuestring, *error = NULL;
    if (!strcmp(name, "hello")) {
        if (!cJSON_AddStringToObject(result, "board", "waveshare-esp32-s3-knob-touch-lcd-1.8") ||
            !cJSON_AddStringToObject(result, "product", s->product) ||
            !cJSON_AddStringToObject(result, "device", s->unit) ||
            !cJSON_AddNumberToObject(result, "protocol", 1)) goto done;
        if (s->version && !cJSON_AddStringToObject(result, "version", s->version)) goto done;
        if (s->build && !cJSON_AddStringToObject(result, "build", s->build)) goto done;
    } else if (!strcmp(name, "locate")) {
        if (!cJSON_AddBoolToObject(result, "acknowledged", s->pulse && s->pulse())) goto done;
    } else if (!s->setup_open()) {
        error = "Open setup on the dial first.";
    } else {
        error = s->settings(name, args, result);
    }
    if (error) {
        cJSON_DeleteItemFromObjectCaseSensitive(reply, "result");
        if (!cJSON_AddStringToObject(reply, "error", error)) goto done;
    }
    if (cJSON_AddBoolToObject(reply, "ok", !error)) encoded = cJSON_PrintUnformatted(reply);
done:
    cJSON_Delete(reply);
    cJSON_Delete(req);
    return encoded;
}

char *knob_setup_usb_line(const knob_setup *s, const char *line) {
    if (!valid_service(s) || !line || strncmp(line, PREFIX, sizeof(PREFIX)-1) ||
        strnlen(line, REQUEST_LIMIT) >= REQUEST_LIMIT) return NULL;
    char *payload = dispatch(s, line + sizeof(PREFIX)-1, true);
    if (!payload) return NULL;
    size_t size = sizeof(PREFIX) + strlen(payload) + 1;
    char *out = malloc(size);
    if (out) snprintf(out, size, PREFIX "%s\n", payload);
    cJSON_free(payload);
    return out;
}

static bool on_access_point(httpd_req_t *req) {
    esp_netif_t *ap = esp_netif_get_handle_from_ifkey("WIFI_AP_DEF");
    esp_netif_ip_info_t ip;
    struct sockaddr_storage local;
    socklen_t len = sizeof(local);
    if (!ap || esp_netif_get_ip_info(ap, &ip) != ESP_OK || !ip.ip.addr ||
        getsockname(httpd_req_to_sockfd(req), (struct sockaddr *)&local, &len) != 0) return false;
    if (local.ss_family == AF_INET)
        return ((struct sockaddr_in *)&local)->sin_addr.s_addr == ip.ip.addr;
#ifdef CONFIG_LWIP_IPV6
    if (local.ss_family == AF_INET6) {
        const struct in6_addr *a = &((struct sockaddr_in6 *)&local)->sin6_addr;
        static const uint8_t v4_prefix[12] = {0,0,0,0,0,0,0,0,0,0,0xff,0xff};
        return memcmp(a->s6_addr, v4_prefix, sizeof(v4_prefix)) == 0 &&
               memcmp(a->s6_addr + 12, &ip.ip.addr, 4) == 0;
    }
#endif
    return false;
}

static esp_err_t settings_post(httpd_req_t *req) {
    const knob_setup *s = req->user_ctx;
    if (!s->setup_open() || !on_access_point(req))
        return httpd_resp_send_err(req, HTTPD_403_FORBIDDEN, "Open setup and join its Wi-Fi first.");
    char content_type[48];
    if (httpd_req_get_hdr_value_str(req, "Content-Type", content_type, sizeof(content_type)) != ESP_OK ||
        strcmp(content_type, "application/json"))
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Expected application/json.");
    if (!req->content_len || req->content_len > REQUEST_LIMIT)
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Request size is invalid.");
    char *body = malloc(req->content_len + 1);
    if (!body) return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Insufficient memory.");
    size_t used = 0;
    while (used < req->content_len) {
        int n = httpd_req_recv(req, body + used, req->content_len - used);
        if (n <= 0) {free(body); return ESP_FAIL;}
        used += n;
    }
    body[used] = 0;
    char *reply = memchr(body, 0, used) ? NULL : dispatch(s, body, false);
    free(body);
    if (!reply) return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid setup request.");
    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    esp_err_t err = httpd_resp_sendstr(req, reply);
    cJSON_free(reply);
    return err;
}

esp_err_t knob_setup_register_http(httpd_handle_t server, const knob_setup *service) {
    if (!server || !valid_service(service)) return ESP_ERR_INVALID_ARG;
    httpd_uri_t route = {.uri="/api/setup", .method=HTTP_POST, .handler=settings_post,
                         .user_ctx=(void *)service};
    return httpd_register_uri_handler(server, &route);
}
