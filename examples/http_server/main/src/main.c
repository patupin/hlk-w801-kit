/**
 * @file main.c
 *
 * @brief Веб-сервер на W801: страница с кнопками управления 7 светодиодами.
 *
 * Плата поднимает точку доступа Wi-Fi "W801-LED" (пароль 12345678)
 * и HTTP-сервер на порту 80. Подключитесь телефоном к этой сети
 * и откройте http://192.168.10.1/
 *
 * Светодиоды: PB5, PB25, PB26, PB18, PB17, PB16, PB11, активный низкий
 * уровень (0 = горит).
 */

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>

#include "wmsdk_config.h"
#include "wm_types.h"
#include "wm_error.h"
#include "wm_event.h"
#include "wm_wifi.h"
#include "wm_netif.h"
#include "wm_nm_api.h"
#include "wm_drv_gpio.h"

#include "lwipopts.h"
#include "lwip/ip_addr.h"
#include "lwip/sockets.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define LOG_TAG "http_server"
#include "wm_log.h"

#define AP_SSID     "W801-LED"
#define AP_PASSWORD "12345678"
#define HTTP_PORT   80

#define LED_NUM 7

/* таймаут на чтение запроса: не держим соединение, если клиент молчит */
#define RECV_TIMEOUT_S 1

static const wm_gpio_num_t led_pins[LED_NUM] = {
    WM_GPIO_NUM_21, /* PB5  */
    WM_GPIO_NUM_41, /* PB25 */
    WM_GPIO_NUM_42, /* PB26 */
    WM_GPIO_NUM_34, /* PB18 */
    WM_GPIO_NUM_33, /* PB17 */
    WM_GPIO_NUM_32, /* PB16 */
    WM_GPIO_NUM_27, /* PB11 */
};

/* активный низкий уровень */
#define LED_ON(pin)  wm_drv_gpio_data_reset(pin)
#define LED_OFF(pin) wm_drv_gpio_data_set(pin)

static uint8_t g_led_state[LED_NUM];

static const char PAGE[] =
    "<!doctype html>\n"
    "<html lang=\"ru\">\n"
    "<head>\n"
    "<meta charset=\"utf-8\">\n"
    "<meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">\n"
    "<title>W801 LED</title>\n"
    "<style>\n"
    ":root{color-scheme:dark}\n"
    "body{font-family:system-ui,-apple-system,Segoe UI,Arial,sans-serif;background:#0f1115;color:#e8e8e8;"
    "margin:0;padding:26px 16px;text-align:center}\n"
    "h1{font-size:21px;margin:0 0 6px;font-weight:600}\n"
    "p{color:#8a8f98;font-size:13px;margin:0 0 22px}\n"
    ".grid{display:grid;grid-template-columns:repeat(4,1fr);gap:10px;max-width:520px;margin:0 auto}\n"
    ".b{border:0;border-radius:14px;padding:18px 0;font-size:15px;font-weight:600;background:#23262d;"
    "color:#6f747d;transition:background .12s,color .12s;cursor:pointer;-webkit-tap-highlight-color:transparent}\n"
    ".b.on{background:#2ee66b;color:#06150b;box-shadow:0 0 16px rgba(46,230,107,.45)}\n"
    ".row{display:flex;gap:10px;max-width:520px;margin:18px auto 0}\n"
    ".row .b{flex:1;background:#2b2f37;color:#dfe3e8}\n"
    "#st{margin-top:18px;color:#5b6068;font-size:12px}\n"
    "</style>\n"
    "</head>\n"
    "<body>\n"
    "<h1>W801 &middot; светодиоды</h1>\n"
    "<p>Подключитесь к Wi-Fi <b>W801-LED</b> и нажимайте кнопки</p>\n"
    "<div class=\"grid\" id=\"g\"></div>\n"
    "<div class=\"row\">\n"
    "<button class=\"b\" id=\"bon\">Все вкл</button>\n"
    "<button class=\"b\" id=\"boff\">Все выкл</button>\n"
    "</div>\n"
    "<div id=\"st\">&mdash;</div>\n"
    "<script>\n"
    "var N=7,s=new Array(N).fill(0),pending=0;\n"
    "var g=document.getElementById('g'),st=document.getElementById('st');\n"
    "for(var i=0;i<N;i++){(function(i){var b=document.createElement('button');b.className='b';"
    "b.textContent='LED '+(i+1);b.onclick=function(){s[i]=s[i]?0:1;render();send();};g.appendChild(b);})(i);}\n"
    "function apply(t){var a=t.split('');for(var i=0;i<N;i++){s[i]=a[i]==='1'?1:0;}render();}\n"
    "function send(){pending++;fetch('/api/set?s='+s.join('')).then(function(r){return r.json();})"
    ".then(function(j){if(j&&j.s)apply(j.s);pending--;render();},function(){pending--;render();});}\n"
    "function setAll(v){for(var i=0;i<N;i++){s[i]=v;}render();send();}\n"
    "function render(){for(var i=0;i<g.children.length;i++){g.children[i].className=s[i]?'b on':'b';}"
    "st.textContent='состояние: '+s.join('');}\n"
    "setInterval(function(){if(pending>0)return;fetch('/api/state').then(function(r){return r.json();})"
    ".then(function(t){if(pending>0)return;if(t&&t.s&&t.s!==s.join('')){apply(t.s);}}).catch(function(){});},1500);\n"
    "document.getElementById('bon').onclick=function(){setAll(1);};\n"
    "document.getElementById('boff').onclick=function(){setAll(0);};\n"
    "render();\n"
    "</script>\n"
    "</body>\n"
    "</html>\n";

/* ---------------------------------------------------------------- GPIO --- */

static void leds_init(void)
{
    wm_drv_gpio_init("gpio");

    for (int i = 0; i < LED_NUM; i++) {
        wm_drv_gpio_iomux_func_sel(led_pins[i], WM_GPIO_IOMUX_FUN5);
        wm_drv_gpio_set_pullmode(led_pins[i], WM_GPIO_FLOAT);
        wm_drv_gpio_set_dir(led_pins[i], WM_GPIO_DIR_OUTPUT);
        LED_OFF(led_pins[i]);
        g_led_state[i] = 0;
    }
}

static void leds_apply(void)
{
    for (int i = 0; i < LED_NUM; i++) {
        if (g_led_state[i]) {
            LED_ON(led_pins[i]);
        } else {
            LED_OFF(led_pins[i]);
        }
    }
}

static void state_to_str(char *out)
{
    for (int i = 0; i < LED_NUM; i++) {
        out[i] = g_led_state[i] ? '1' : '0';
    }
    out[LED_NUM] = '\0';
}

/* ---------------------------------------------------------------- SoftAP - */

static volatile wm_nm_state_e s_softap_state = WM_NM_EXIT;

static void nm_event_handler(wm_event_group_t group, int event, void *data, void *priv)
{
    if (event == WM_NM_WIFI_AP_READY) {
        s_softap_state = WM_NM_WIFI_AP_READY;
        wm_log_info("SoftAP is ready");
    }
}

static void wifi_event_handler(wm_event_group_t group, int event, wm_wifi_event_data_t *data, void *priv)
{
    if (event == WM_EVENT_WIFI_AP_STACONNECTED) {
        uint8_t *mac = data->ap_staconnected_info.addr;
        wm_log_info("station %02X:%02X:%02X:%02X:%02X:%02X joined", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    } else if (event == WM_EVENT_WIFI_AP_STADISCONNECTED) {
        uint8_t *mac = data->ap_stadisconnected_info.addr;
        wm_log_info("station %02X:%02X:%02X:%02X:%02X:%02X left", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    }
}

static int softap_start(void)
{
    wm_nm_wifi_softap_cfg_t cfg = { AP_SSID, AP_PASSWORD };

    wm_event_add_callback(WM_NM_EV, WM_EVENT_ANY_TYPE, nm_event_handler, NULL);
    wm_event_add_callback(WM_WIFI_EV, WM_EVENT_ANY_TYPE, (wm_event_callback)wifi_event_handler, NULL);

    if (wm_nm_start_wifi_softap(&cfg) != WM_ERR_SUCCESS) {
        wm_log_error("wm_nm_start_wifi_softap failed");
        return WM_ERR_FAILED;
    }

    for (int i = 0; i < 60 && s_softap_state != WM_NM_WIFI_AP_READY; i++) {
        vTaskDelay(pdMS_TO_TICKS(250));
    }

    if (s_softap_state != WM_NM_WIFI_AP_READY) {
        wm_log_warn("SoftAP ready timeout, continue anyway");
    }

    return WM_ERR_SUCCESS;
}

/* ----------------------------------------------------------------- HTTP -- */

static int sock_send_all(int sock, const char *data, int len)
{
    int sent = 0;

    while (sent < len) {
        int n = send(sock, data + sent, len - sent, 0);
        if (n <= 0) {
            return -1;
        }
        sent += n;
    }

    return 0;
}

static void send_json(int sock, const char *body)
{
    char hdr[160];
    int hlen = snprintf(hdr, sizeof(hdr),
                        "HTTP/1.1 200 OK\r\n"
                        "Content-Type: application/json\r\n"
                        "Content-Length: %d\r\n"
                        "Cache-Control: no-store\r\n"
                        "Connection: close\r\n\r\n",
                        (int)strlen(body));

    sock_send_all(sock, hdr, hlen);
    sock_send_all(sock, body, (int)strlen(body));
}

static void send_page(int sock)
{
    char hdr[200];
    int body_len = (int)(sizeof(PAGE) - 1);
    int hlen     = snprintf(hdr, sizeof(hdr),
                            "HTTP/1.1 200 OK\r\n"
                            "Content-Type: text/html; charset=utf-8\r\n"
                            "Cache-Control: no-store\r\n"
                            "Content-Length: %d\r\n"
                            "Connection: close\r\n\r\n",
                            body_len);

    sock_send_all(sock, hdr, hlen);
    sock_send_all(sock, PAGE, body_len);
}

static void send_404(int sock)
{
    const char *body = "not found\n";
    char hdr[160];
    int hlen = snprintf(hdr, sizeof(hdr),
                        "HTTP/1.1 404 Not Found\r\n"
                        "Content-Type: text/plain\r\n"
                        "Content-Length: %d\r\n"
                        "Connection: close\r\n\r\n",
                        (int)strlen(body));

    sock_send_all(sock, hdr, hlen);
    sock_send_all(sock, body, (int)strlen(body));
}

static void handle_client(int sock)
{
    static char req[1024];
    char state[LED_NUM + 1];

    int n = recv(sock, req, sizeof(req) - 1, 0);
    if (n <= 0) {
        return;
    }
    req[n] = '\0';

    wm_log_info("HTTP: %.*s", (int)strcspn(req, "\r\n"), req);

    if (strncmp(req, "GET ", 4) != 0) {
        send_404(sock);
        return;
    }

    char *path = req + 4;
    char *sp   = strchr(path, ' ');
    if (sp) {
        *sp = '\0';
    }

    if (!strcmp(path, "/") || !strcmp(path, "/index.html")) {
        send_page(sock);
        return;
    }

    if (!strncmp(path, "/api/state", 10)) {
        char body[64];

        state_to_str(state);
        snprintf(body, sizeof(body), "{\"s\":\"%s\"}", state);
        send_json(sock, body);
        return;
    }

    if (!strncmp(path, "/api/set", 8)) {
        char *q = strchr(path, '?');
        char *s = q ? strstr(q, "s=") : NULL;

        if (s) {
            s += 2;
            for (int i = 0; i < LED_NUM; i++) {
                if (s[i] == '0' || s[i] == '1') {
                    g_led_state[i] = (uint8_t)(s[i] - '0');
                } else {
                    break;
                }
            }
            leds_apply();
            state_to_str(state);
            wm_log_info("LEDs -> %s", state);
        }

        char body[64];
        state_to_str(state);
        snprintf(body, sizeof(body), "{\"ok\":1,\"s\":\"%s\"}", state);
        send_json(sock, body);
        return;
    }

    send_404(sock);
}

/* одно соединение = одна короткая задача, чтобы «молчащий» клиент
 * не блокировал остальные запросы */
static void client_task(void *arg)
{
    int sock = (int)(intptr_t)arg;
    struct timeval tv = { .tv_sec = RECV_TIMEOUT_S, .tv_usec = 0 };
    int one = 1;

    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
    setsockopt(sock, IPPROTO_TCP, TCP_NODELAY, &one, sizeof(one));

    handle_client(sock);

    shutdown(sock, 0);
    close(sock);
    vTaskDelete(NULL);
}

static void http_task(void *arg)
{
    struct sockaddr_in addr;
    int opt = 1;

    memset(&addr, 0, sizeof(addr));
    addr.sin_family      = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port        = htons(HTTP_PORT);

    int listen_sock = socket(AF_INET, SOCK_STREAM, 0);
    if (listen_sock < 0) {
        wm_log_error("socket() failed, errno=%d", errno);
        vTaskDelete(NULL);
        return;
    }

    setsockopt(listen_sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    if (bind(listen_sock, (struct sockaddr *)&addr, sizeof(addr)) != 0) {
        wm_log_error("bind() failed, errno=%d", errno);
        close(listen_sock);
        vTaskDelete(NULL);
        return;
    }

    if (listen(listen_sock, 4) != 0) {
        wm_log_error("listen() failed, errno=%d", errno);
        close(listen_sock);
        vTaskDelete(NULL);
        return;
    }

    wm_log_info("HTTP server is listening on port %d", HTTP_PORT);

    while (1) {
        struct sockaddr_in client;
        socklen_t client_len = sizeof(client);

        int sock = accept(listen_sock, (struct sockaddr *)&client, &client_len);
        if (sock < 0) {
            vTaskDelay(pdMS_TO_TICKS(20));
            continue;
        }

        char ip[20] = "?";
        inet_ntoa_r(client.sin_addr, ip, sizeof(ip));
        wm_log_info("client connected: %s", ip);

        if (xTaskCreate(client_task, "httpc", 1536, (void *)(intptr_t)sock, 6, NULL) != pdPASS) {
            wm_log_error("no memory for client task");
            close(sock);
        }
    }
}

/* ----------------------------------------------------------------- main -- */

int main(void)
{
    wm_ip_addr_t ip;
    char ip_str[16] = "192.168.10.1";

    leds_init();

    wm_log_info("starting SoftAP, ssid=%s", AP_SSID);

    if (softap_start() != WM_ERR_SUCCESS) {
        wm_log_error("SoftAP start failed");
        return WM_ERR_FAILED;
    }

    wm_netif_get_ipaddr(WM_NETIF_TYPE_WIFI_AP, &ip, NULL, NULL);
    ipaddr_ntoa_r((ip_addr_t *)&ip, ip_str, sizeof(ip_str));

    wm_log_info("connect to Wi-Fi \"%s\" (pass %s) and open http://%s/", AP_SSID, AP_PASSWORD, ip_str);

    xTaskCreate(http_task, "http", 2048, NULL, 5, NULL);

    return WM_ERR_SUCCESS;
}
