#pragma once
#include <lvgl.h>
#include <stdint.h>
#include <stdbool.h>

typedef void (*RelayToggleCallback)(bool newState);
typedef void (*AwayModeToggleCallback)(bool awayMode);
typedef void (*AlertCloseCallback)(void);
typedef void (*ThemeChangedCallback)(uint8_t themeId);

enum NetStatus : uint8_t {
  NET_OFFLINE = 0,
  NET_ONLINE_NO_MQTT = 1,
  NET_ONLINE_MQTT = 2,
  NET_MOCK = 3
};

enum PanelTheme : uint8_t {
  THEME_SLATE_DARK  = 0,
  THEME_SLATE_LIGHT = 1,
  THEME_PASTEL_ROSE = 2,
  THEME_CYAN_GRAPE  = 3,
  THEME_PEACH_SKY   = 4,
  THEME_COUNT       = 5
};

void ui_panel_init(RelayToggleCallback relayCb, AwayModeToggleCallback awayCb, bool showMockAlertBtn);
void ui_panel_set_alert_close_cb(AlertCloseCallback cb);
void ui_panel_set_theme_cb(ThemeChangedCallback cb);
void ui_panel_set_theme(uint8_t themeId);
uint8_t ui_panel_get_theme();
void ui_panel_set_net_status(NetStatus status);
void ui_panel_set_sys_info(const char *wifiSsid, uint8_t channel,
                           const char *panelMac, const char *hubMac);
void ui_panel_update_last_data(uint32_t secondsAgo, bool hasData);
void ui_panel_update_sensors(float temp, float humi, int lightLux,
                             bool relayState, bool awayMode,
                             bool bleOnline = true, bool wroomOnline = true);
void ui_panel_clear_sensors();
void ui_panel_show_alert(const char *title, const char *message);
void ui_panel_hide_alert();
