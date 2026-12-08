#include "ui_panel.h"
#include <stdio.h>
#include <math.h>

#if defined(LV_FONT_MONTSERRAT_20) && LV_FONT_MONTSERRAT_20
  #define FONT_VALUE (&lv_font_montserrat_20)
#else
  #define FONT_VALUE LV_FONT_DEFAULT
#endif

struct PanelPalette {
  const char *btnLabel;
  uint32_t bg;
  uint32_t headerBg;
  uint32_t card;
  uint32_t border;
  uint32_t title;
  uint32_t accent;
  uint32_t ink;
  uint32_t subText;
  uint32_t muted;
  uint32_t btnBg;
  uint32_t btnText;
  uint32_t swTrack;
  uint32_t ok;
  uint32_t warn;
  uint32_t err;
  uint32_t infoLast;
  uint32_t alertBg;
  uint32_t alertBorder;
  uint32_t alertTitle;
  uint32_t alertText;
};

static const PanelPalette THEMES[THEME_COUNT] = {
  // 0: Slate Dark (mac dinh)
  {
    "THEME: DARK",
    0x0F172A, 0x1E293B, 0x1E293B, 0x334155,
    0x38BDF8, 0x38BDF8, 0xF8FAFC, 0xCBD5E1, 0x94A3B8,
    0x334155, 0xF8FAFC, 0x475569,
    0x22C55E, 0xF59E0B, 0xEF4444, 0xFACC15,
    0x1E293B, 0xEF4444, 0xF87171, 0xF8FAFC
  },
  // 1: Slate Light
  {
    "THEME: LIGHT",
    0xF1F5F9, 0xFFFFFF, 0xFFFFFF, 0xCBD5E1,
    0x0F172A, 0x2563EB, 0x0F172A, 0x334155, 0x64748B,
    0xE2E8F0, 0x0F172A, 0xCBD5E1,
    0x16A34A, 0xD97706, 0xDC2626, 0xB45309,
    0xFEF2F2, 0xDC2626, 0xB91C1C, 0x7F1D1D
  },
  // 2: Rose & Cream (Pastel)
  {
    "THEME: ROSE",
    0xECE3E3, 0xFFFFFF, 0xFFFFFF, 0xF3D0C8,
    0x6E3B49, 0x9E5468, 0x3B232A, 0x5C3A44, 0x785861,
    0xFFDDDD, 0x4A202C, 0xE5C1C6,
    0x16A34A, 0xC2410C, 0xD97388, 0x9E5468,
    0xFFCED8, 0xD97388, 0x881337, 0x4A202C
  },
  // 3: Cyan & Grape
  {
    "THEME: CYAN",
    0xDFF4FC, 0xFFFFFF, 0xFFFFFF, 0xCAD2C5,
    0x52489C, 0x52489C, 0x1E2438, 0x334155, 0x556270,
    0xCAD2C5, 0x1E2438, 0xB8C4C2,
    0x0D9488, 0xD97706, 0xDC2626, 0x52489C,
    0x52489C, 0x59C3C3, 0xA5F3FC, 0xFFFFFF
  },
  // 4: Peach & Sky
  {
    "THEME: PEACH",
    0xE4F4E2, 0xFFFFFF, 0xFFFFFF, 0xA6C8E2,
    0x163047, 0x2B6CB0, 0x163047, 0x334E68, 0x526D82,
    0xF4F0E2, 0x163047, 0xC5D5E2,
    0x16A34A, 0xC96A46, 0xDC2626, 0x2B6CB0,
    0xF4BAA3, 0xC96A46, 0x7C2D12, 0x4A2016
  }
};

static lv_obj_t *scr_main = NULL;
static lv_obj_t *header_bar = NULL;
static lv_obj_t *lbl_title = NULL;
static lv_obj_t *btn_info = NULL;
static lv_obj_t *lbl_info_btn = NULL;
static lv_obj_t *lbl_conn = NULL;

static lv_obj_t *lbl_temp = NULL;
static lv_obj_t *lbl_humi = NULL;
static lv_obj_t *lbl_light = NULL;
static lv_obj_t *card_temp = NULL;
static lv_obj_t *card_humi = NULL;
static lv_obj_t *card_light = NULL;
static lv_obj_t *lbl_temp_title = NULL;
static lv_obj_t *lbl_humi_title = NULL;
static lv_obj_t *lbl_light_title = NULL;

// 2 the trang thai pill (ESP-NOW & BLE C3)
static lv_obj_t *pill_espnow = NULL;
static lv_obj_t *lbl_espnow_name = NULL;
static lv_obj_t *dot_espnow = NULL;
static lv_obj_t *lbl_espnow_st = NULL;
static lv_obj_t *pill_ble = NULL;
static lv_obj_t *lbl_ble_name = NULL;
static lv_obj_t *dot_ble = NULL;
static lv_obj_t *lbl_ble_st = NULL;

static lv_obj_t *card_relay = NULL;
static lv_obj_t *lbl_relay_title = NULL;
static lv_obj_t *sw_relay = NULL;
static lv_obj_t *lbl_relay_state = NULL;
static lv_obj_t *card_away = NULL;
static lv_obj_t *lbl_away_title = NULL;
static lv_obj_t *sw_away = NULL;
static lv_obj_t *lbl_away_state = NULL;

// Alert pop-up
static lv_obj_t *alert_backdrop = NULL;
static lv_obj_t *alert_modal = NULL;
static lv_obj_t *lbl_alert_title = NULL;
static lv_obj_t *lbl_alert_msg = NULL;
static lv_obj_t *btn_close_alert = NULL;

// Pop-up Network & System Info
static lv_obj_t *info_backdrop = NULL;
static lv_obj_t *info_modal = NULL;
static lv_obj_t *lbl_info_title = NULL;
static lv_obj_t *lbl_info_net = NULL;
static lv_obj_t *lbl_info_wifi = NULL;
static lv_obj_t *lbl_info_mac = NULL;
static lv_obj_t *lbl_info_hub = NULL;
static lv_obj_t *lbl_info_last = NULL;
static lv_obj_t *btn_theme = NULL;
static lv_obj_t *lbl_theme_btn = NULL;
static lv_obj_t *btn_close_info = NULL;

static RelayToggleCallback g_relayCb = NULL;
static AwayModeToggleCallback g_awayCb = NULL;
static AlertCloseCallback g_alertCloseCb = NULL;
static ThemeChangedCallback g_themeCb = NULL;
static bool g_ignoreUiEvent = false;

static uint8_t g_themeId = THEME_SLATE_DARK;
static NetStatus g_netStatus = NET_OFFLINE;
static bool g_wroomOnline = false;
static bool g_bleOnline = false;
static bool g_relayState = false;
static bool g_awayMode = false;

static const PanelPalette &pal() {
  return THEMES[g_themeId < THEME_COUNT ? g_themeId : 0];
}

static void update_relay_label(bool state) {
  g_relayState = state;
  lv_label_set_text(lbl_relay_state, state ? "STATE: ON" : "STATE: OFF");
  lv_obj_set_style_text_color(lbl_relay_state,
                              lv_color_hex(state ? pal().ok : pal().muted), 0);
}

static void update_away_label(bool away) {
  g_awayMode = away;
  lv_label_set_text(lbl_away_state, away ? "MODE: AWAY" : "MODE: HOME");
  lv_obj_set_style_text_color(lbl_away_state,
                              lv_color_hex(away ? pal().warn : pal().muted), 0);
}

static void set_status_pill(lv_obj_t *dot, lv_obj_t *lbl, bool online) {
  lv_obj_set_style_bg_color(dot, lv_color_hex(online ? pal().ok : pal().err), 0);
  lv_label_set_text(lbl, online ? "Online" : "Offline");
  lv_obj_set_style_text_color(lbl, lv_color_hex(online ? pal().ink : pal().muted), 0);
}

static void apply_theme_styles() {
  if (!scr_main) return;
  const PanelPalette &p = pal();

  lv_obj_set_style_bg_color(scr_main, lv_color_hex(p.bg), 0);
  lv_obj_set_style_bg_color(header_bar, lv_color_hex(p.headerBg), 0);
  lv_obj_set_style_text_color(lbl_title, lv_color_hex(p.title), 0);

  lv_obj_set_style_bg_color(btn_info, lv_color_hex(p.btnBg), 0);
  lv_obj_set_style_text_color(lbl_info_btn, lv_color_hex(p.btnText), 0);

  // Pills
  lv_obj_t *pills[2] = { pill_espnow, pill_ble };
  lv_obj_t *pillNames[2] = { lbl_espnow_name, lbl_ble_name };
  for (int i = 0; i < 2; i++) {
    lv_obj_set_style_bg_color(pills[i], lv_color_hex(p.card), 0);
    lv_obj_set_style_border_color(pills[i], lv_color_hex(p.border), 0);
    lv_obj_set_style_text_color(pillNames[i], lv_color_hex(p.subText), 0);
  }
  set_status_pill(dot_espnow, lbl_espnow_st, g_wroomOnline);
  set_status_pill(dot_ble, lbl_ble_st, g_bleOnline);

  // Sensor cards
  lv_obj_t *sCards[3]  = { card_temp, card_humi, card_light };
  lv_obj_t *sTitles[3] = { lbl_temp_title, lbl_humi_title, lbl_light_title };
  lv_obj_t *sVals[3]   = { lbl_temp, lbl_humi, lbl_light };
  for (int i = 0; i < 3; i++) {
    lv_obj_set_style_bg_color(sCards[i], lv_color_hex(p.card), 0);
    lv_obj_set_style_text_color(sTitles[i], lv_color_hex(p.muted), 0);
    lv_obj_set_style_text_color(sVals[i], lv_color_hex(p.ink), 0);
  }

  // Switch cards
  lv_obj_t *swCards[2]  = { card_relay, card_away };
  lv_obj_t *swTitles[2] = { lbl_relay_title, lbl_away_title };
  lv_obj_t *swObjs[2]   = { sw_relay, sw_away };
  for (int i = 0; i < 2; i++) {
    lv_obj_set_style_bg_color(swCards[i], lv_color_hex(p.card), 0);
    lv_obj_set_style_border_color(swCards[i], lv_color_hex(p.border), 0);
    lv_obj_set_style_text_color(swTitles[i], lv_color_hex(p.subText), 0);
    lv_obj_set_style_bg_color(swObjs[i], lv_color_hex(p.swTrack), LV_PART_MAIN);
  }
  lv_obj_set_style_bg_color(sw_relay, lv_color_hex(p.ok), LV_PART_INDICATOR | LV_STATE_CHECKED);
  lv_obj_set_style_bg_color(sw_away, lv_color_hex(p.warn), LV_PART_INDICATOR | LV_STATE_CHECKED);
  update_relay_label(g_relayState);
  update_away_label(g_awayMode);

  // Info Modal
  lv_obj_set_style_bg_color(info_modal, lv_color_hex(p.card), 0);
  lv_obj_set_style_border_color(info_modal, lv_color_hex(p.accent), 0);
  lv_obj_set_style_text_color(lbl_info_title, lv_color_hex(p.accent), 0);
  lv_obj_set_style_text_color(lbl_info_wifi, lv_color_hex(p.subText), 0);
  lv_obj_set_style_text_color(lbl_info_mac, lv_color_hex(p.subText), 0);
  lv_obj_set_style_text_color(lbl_info_hub, lv_color_hex(p.subText), 0);
  lv_obj_set_style_text_color(lbl_info_last, lv_color_hex(p.infoLast), 0);
  lv_obj_set_style_bg_color(btn_theme, lv_color_hex(p.btnBg), 0);
  lv_obj_set_style_text_color(lbl_theme_btn, lv_color_hex(p.btnText), 0);
  lv_label_set_text(lbl_theme_btn, p.btnLabel);
  lv_obj_set_style_bg_color(btn_close_info, lv_color_hex(p.accent), 0);

  // Alert Modal
  lv_obj_set_style_bg_color(alert_modal, lv_color_hex(p.alertBg), 0);
  lv_obj_set_style_border_color(alert_modal, lv_color_hex(p.alertBorder), 0);
  lv_obj_set_style_text_color(lbl_alert_title, lv_color_hex(p.alertTitle), 0);
  lv_obj_set_style_text_color(lbl_alert_msg, lv_color_hex(p.alertText), 0);
  lv_obj_set_style_bg_color(btn_close_alert, lv_color_hex(p.alertBorder), 0);

  ui_panel_set_net_status(g_netStatus);
}

static void on_relay_changed(lv_event_t *e) {
  if (g_ignoreUiEvent) return;
  lv_obj_t *sw = lv_event_get_target(e);
  bool state = lv_obj_has_state(sw, LV_STATE_CHECKED);
  update_relay_label(state);
  if (g_relayCb) g_relayCb(state);
}

static void on_away_changed(lv_event_t *e) {
  if (g_ignoreUiEvent) return;
  lv_obj_t *sw = lv_event_get_target(e);
  bool away = lv_obj_has_state(sw, LV_STATE_CHECKED);
  update_away_label(away);
  if (g_awayCb) g_awayCb(away);
}

static void on_alert_close(lv_event_t *e) {
  LV_UNUSED(e);
  ui_panel_hide_alert();
  if (g_alertCloseCb) g_alertCloseCb();
}

static void on_info_open(lv_event_t *e) {
  LV_UNUSED(e);
  lv_obj_clear_flag(info_backdrop, LV_OBJ_FLAG_HIDDEN);
  lv_obj_move_foreground(info_backdrop);
}

static void on_info_close(lv_event_t *e) {
  LV_UNUSED(e);
  lv_obj_add_flag(info_backdrop, LV_OBJ_FLAG_HIDDEN);
}

static void on_theme_cycle(lv_event_t *e) {
  LV_UNUSED(e);
  uint8_t nextTheme = (g_themeId + 1) % THEME_COUNT;
  ui_panel_set_theme(nextTheme);
  if (g_themeCb) g_themeCb(nextTheme);
}

static void on_test_alert_btn(lv_event_t *e) {
  LV_UNUSED(e);
  ui_panel_show_alert("HIGH TEMPERATURE ALERT", "High temperature: >= 40.0 C!\nCheck bedroom immediately.");
}

static lv_obj_t *create_status_pill(lv_obj_t *parent, int x, int y, const char *name,
                                    lv_obj_t **outNameLbl, lv_obj_t **outDot, lv_obj_t **outLbl) {
  lv_obj_t *pill = lv_obj_create(parent);
  lv_obj_set_size(pill, 148, 24);
  lv_obj_set_pos(pill, x, y);
  lv_obj_clear_flag(pill, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_style_border_width(pill, 1, 0);
  lv_obj_set_style_radius(pill, 12, 0);
  lv_obj_set_style_pad_hor(pill, 8, 0);
  lv_obj_set_style_pad_ver(pill, 0, 0);

  lv_obj_t *lblName = lv_label_create(pill);
  lv_label_set_text(lblName, name);
  lv_obj_align(lblName, LV_ALIGN_LEFT_MID, 0, 0);

  lv_obj_t *lblSt = lv_label_create(pill);
  lv_label_set_text(lblSt, "Offline");
  lv_obj_align(lblSt, LV_ALIGN_RIGHT_MID, 0, 0);

  lv_obj_t *dot = lv_obj_create(pill);
  lv_obj_set_size(dot, 8, 8);
  lv_obj_clear_flag(dot, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, 0);
  lv_obj_set_style_border_width(dot, 0, 0);
  lv_obj_align_to(dot, lblSt, LV_ALIGN_OUT_LEFT_MID, -5, 0);

  *outNameLbl = lblName;
  *outDot = dot;
  *outLbl = lblSt;
  return pill;
}

static lv_obj_t *create_sensor_card(lv_obj_t *parent, int y, const char *title,
                                    uint32_t accentHex,
                                    lv_obj_t **outTitleLbl, lv_obj_t **outValueLbl) {
  lv_obj_t *card = lv_obj_create(parent);
  lv_obj_set_size(card, 162, 54);
  lv_obj_set_pos(card, 10, y);
  lv_obj_clear_flag(card, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_style_border_color(card, lv_color_hex(accentHex), 0);
  lv_obj_set_style_border_width(card, 2, 0);
  lv_obj_set_style_radius(card, 10, 0);
  lv_obj_set_style_pad_all(card, 5, 0);

  lv_obj_t *lblTitle = lv_label_create(card);
  lv_label_set_text(lblTitle, title);
  lv_obj_align(lblTitle, LV_ALIGN_TOP_LEFT, 4, 0);

  lv_obj_t *lblVal = lv_label_create(card);
  lv_label_set_text(lblVal, "--");
  lv_obj_set_style_text_font(lblVal, FONT_VALUE, 0);
  lv_obj_align(lblVal, LV_ALIGN_BOTTOM_LEFT, 4, 0);

  *outTitleLbl = lblTitle;
  *outValueLbl = lblVal;
  return card;
}

static lv_obj_t *create_switch_card(lv_obj_t *parent, int y, int h, const char *title,
                                    const char *initStateText, lv_event_cb_t cb,
                                    lv_obj_t **outTitleLbl, lv_obj_t **outSw, lv_obj_t **outStateLbl) {
  lv_obj_t *card = lv_obj_create(parent);
  lv_obj_set_size(card, 130, h);
  lv_obj_set_pos(card, 180, y);
  lv_obj_clear_flag(card, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_style_border_width(card, 2, 0);
  lv_obj_set_style_radius(card, 10, 0);
  lv_obj_set_style_pad_all(card, 4, 0);

  lv_obj_t *lblTitle = lv_label_create(card);
  lv_label_set_text(lblTitle, title);
  lv_obj_align(lblTitle, LV_ALIGN_TOP_MID, 0, 0);

  lv_obj_t *sw = lv_switch_create(card);
  lv_obj_set_size(sw, h > 70 ? 64 : 54, h > 70 ? 28 : 24);
  lv_obj_align(sw, LV_ALIGN_CENTER, 0, 1);
  lv_obj_add_event_cb(sw, cb, LV_EVENT_VALUE_CHANGED, NULL);

  lv_obj_t *lblState = lv_label_create(card);
  lv_label_set_text(lblState, initStateText);
  lv_obj_align(lblState, LV_ALIGN_BOTTOM_MID, 0, 0);

  *outTitleLbl = lblTitle;
  *outSw = sw;
  *outStateLbl = lblState;
  return card;
}

void ui_panel_init(RelayToggleCallback relayCb, AwayModeToggleCallback awayCb, bool showMockAlertBtn) {
  g_relayCb = relayCb;
  g_awayCb  = awayCb;

  scr_main = lv_scr_act();
  lv_obj_clear_flag(scr_main, LV_OBJ_FLAG_SCROLLABLE);

  // 1. Thanh tieu de (320x28) + Nut INFO
  header_bar = lv_obj_create(scr_main);
  lv_obj_set_size(header_bar, 320, 28);
  lv_obj_set_pos(header_bar, 0, 0);
  lv_obj_clear_flag(header_bar, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_style_border_width(header_bar, 0, 0);
  lv_obj_set_style_radius(header_bar, 0, 0);
  lv_obj_set_style_pad_hor(header_bar, 8, 0);

  lbl_title = lv_label_create(header_bar);
  lv_label_set_text(lbl_title, "SMARTHOME N03");
  lv_obj_align(lbl_title, LV_ALIGN_LEFT_MID, 0, 0);

  btn_info = lv_btn_create(header_bar);
  lv_obj_set_size(btn_info, 44, 22);
  lv_obj_align(btn_info, LV_ALIGN_RIGHT_MID, 0, 0);
  lv_obj_set_style_radius(btn_info, 6, 0);
  lv_obj_set_style_pad_all(btn_info, 0, 0);
  lv_obj_set_style_shadow_width(btn_info, 0, 0);
  lv_obj_add_event_cb(btn_info, on_info_open, LV_EVENT_CLICKED, NULL);

  lbl_info_btn = lv_label_create(btn_info);
  lv_label_set_text(lbl_info_btn, "INFO");
  lv_obj_center(lbl_info_btn);

  lbl_conn = lv_label_create(header_bar);
  lv_label_set_text(lbl_conn, "OFFLINE");
  lv_obj_align_to(lbl_conn, btn_info, LV_ALIGN_OUT_LEFT_MID, -6, 0);

  // 2. Hang pill trang thai YoloUNO: ESP-NOW & BLE (C3)
  pill_espnow = create_status_pill(scr_main, 10,  32, "ESP-NOW",  &lbl_espnow_name, &dot_espnow, &lbl_espnow_st);
  pill_ble    = create_status_pill(scr_main, 162, 32, "BLE (C3)", &lbl_ble_name,    &dot_ble,    &lbl_ble_st);

  // 3. Cot trai: 3 the cam bien
  card_temp  = create_sensor_card(scr_main, 60,  "TEMP",  0xF97316, &lbl_temp_title,  &lbl_temp);
  card_humi  = create_sensor_card(scr_main, 120, "HUMI",  0x06B6D4, &lbl_humi_title,  &lbl_humi);
  card_light = create_sensor_card(scr_main, 180, "LIGHT", 0xEAB308, &lbl_light_title, &lbl_light);

  // 4. Cot phai: The Relay + The Away Mode
  int cardH = showMockAlertBtn ? 64 : 84;
  int awayY = showMockAlertBtn ? 128 : 150;

  card_relay = create_switch_card(scr_main, 60, cardH, "BED LIGHT", "STATE: OFF",
                                  on_relay_changed, &lbl_relay_title, &sw_relay, &lbl_relay_state);

  card_away  = create_switch_card(scr_main, awayY, cardH, "AWAY MODE", "MODE: HOME",
                                  on_away_changed, &lbl_away_title, &sw_away, &lbl_away_state);

  if (showMockAlertBtn) {
    lv_obj_t *btnTest = lv_btn_create(scr_main);
    lv_obj_set_size(btnTest, 130, 38);
    lv_obj_set_pos(btnTest, 180, 196);
    lv_obj_set_style_bg_color(btnTest, lv_color_hex(0xDC2626), 0);
    lv_obj_set_style_radius(btnTest, 10, 0);
    lv_obj_add_event_cb(btnTest, on_test_alert_btn, LV_EVENT_CLICKED, NULL);

    lv_obj_t *lblBtn = lv_label_create(btnTest);
    lv_label_set_text(lblBtn, "TEST ALERT");
    lv_obj_center(lblBtn);
  }

  // 5. Pop-up Network & System Info + Nut doi Theme
  info_backdrop = lv_obj_create(scr_main);
  lv_obj_set_size(info_backdrop, 320, 240);
  lv_obj_set_pos(info_backdrop, 0, 0);
  lv_obj_clear_flag(info_backdrop, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_style_bg_color(info_backdrop, lv_color_hex(0x000000), 0);
  lv_obj_set_style_bg_opa(info_backdrop, LV_OPA_70, 0);
  lv_obj_set_style_border_width(info_backdrop, 0, 0);
  lv_obj_set_style_radius(info_backdrop, 0, 0);

  info_modal = lv_obj_create(info_backdrop);
  lv_obj_set_size(info_modal, 290, 200);
  lv_obj_center(info_modal);
  lv_obj_clear_flag(info_modal, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_style_border_width(info_modal, 2, 0);
  lv_obj_set_style_radius(info_modal, 12, 0);
  lv_obj_set_style_pad_all(info_modal, 10, 0);

  lbl_info_title = lv_label_create(info_modal);
  lv_label_set_text(lbl_info_title, "NETWORK & SYSTEM INFO");
  lv_obj_align(lbl_info_title, LV_ALIGN_TOP_MID, 0, 0);

  lbl_info_net = lv_label_create(info_modal);
  lv_label_set_text(lbl_info_net, "Net: Offline");
  lv_obj_set_pos(lbl_info_net, 0, 26);

  lbl_info_wifi = lv_label_create(info_modal);
  lv_label_set_text(lbl_info_wifi, "Wi-Fi: --  |  CH: --");
  lv_label_set_long_mode(lbl_info_wifi, LV_LABEL_LONG_DOT);
  lv_obj_set_width(lbl_info_wifi, 266);
  lv_obj_set_pos(lbl_info_wifi, 0, 48);

  lbl_info_mac = lv_label_create(info_modal);
  lv_label_set_text(lbl_info_mac, "Panel MAC: --");
  lv_obj_set_pos(lbl_info_mac, 0, 70);

  lbl_info_hub = lv_label_create(info_modal);
  lv_label_set_text(lbl_info_hub, "Hub MAC: --");
  lv_obj_set_pos(lbl_info_hub, 0, 92);

  lbl_info_last = lv_label_create(info_modal);
  lv_label_set_text(lbl_info_last, "Last Data: --");
  lv_obj_set_pos(lbl_info_last, 0, 114);

  btn_theme = lv_btn_create(info_modal);
  lv_obj_set_size(btn_theme, 136, 32);
  lv_obj_align(btn_theme, LV_ALIGN_BOTTOM_LEFT, 0, 0);
  lv_obj_set_style_shadow_width(btn_theme, 0, 0);
  lv_obj_add_event_cb(btn_theme, on_theme_cycle, LV_EVENT_CLICKED, NULL);

  lbl_theme_btn = lv_label_create(btn_theme);
  lv_label_set_text(lbl_theme_btn, "THEME: DARK");
  lv_obj_center(lbl_theme_btn);

  btn_close_info = lv_btn_create(info_modal);
  lv_obj_set_size(btn_close_info, 112, 32);
  lv_obj_align(btn_close_info, LV_ALIGN_BOTTOM_RIGHT, 0, 0);
  lv_obj_set_style_shadow_width(btn_close_info, 0, 0);
  lv_obj_add_event_cb(btn_close_info, on_info_close, LV_EVENT_CLICKED, NULL);

  lv_obj_t *lblCloseInfo = lv_label_create(btn_close_info);
  lv_label_set_text(lblCloseInfo, "CLOSE");
  lv_obj_set_style_text_color(lblCloseInfo, lv_color_hex(0xFFFFFF), 0);
  lv_obj_center(lblCloseInfo);

  lv_obj_add_flag(info_backdrop, LV_OBJ_FLAG_HIDDEN);

  // 6. Alert pop-up
  alert_backdrop = lv_obj_create(scr_main);
  lv_obj_set_size(alert_backdrop, 320, 240);
  lv_obj_set_pos(alert_backdrop, 0, 0);
  lv_obj_clear_flag(alert_backdrop, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_style_bg_color(alert_backdrop, lv_color_hex(0x000000), 0);
  lv_obj_set_style_bg_opa(alert_backdrop, LV_OPA_70, 0);
  lv_obj_set_style_border_width(alert_backdrop, 0, 0);
  lv_obj_set_style_radius(alert_backdrop, 0, 0);

  alert_modal = lv_obj_create(alert_backdrop);
  lv_obj_set_size(alert_modal, 270, 165);
  lv_obj_center(alert_modal);
  lv_obj_clear_flag(alert_modal, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_style_border_width(alert_modal, 3, 0);
  lv_obj_set_style_radius(alert_modal, 12, 0);

  lbl_alert_title = lv_label_create(alert_modal);
  lv_label_set_text(lbl_alert_title, "ALERT");
  lv_obj_align(lbl_alert_title, LV_ALIGN_TOP_MID, 0, 2);

  lbl_alert_msg = lv_label_create(alert_modal);
  lv_label_set_long_mode(lbl_alert_msg, LV_LABEL_LONG_WRAP);
  lv_obj_set_width(lbl_alert_msg, 236);
  lv_obj_set_style_text_align(lbl_alert_msg, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_align(lbl_alert_msg, LV_ALIGN_CENTER, 0, -4);

  btn_close_alert = lv_btn_create(alert_modal);
  lv_obj_set_size(btn_close_alert, 110, 36);
  lv_obj_align(btn_close_alert, LV_ALIGN_BOTTOM_MID, 0, 0);
  lv_obj_add_event_cb(btn_close_alert, on_alert_close, LV_EVENT_CLICKED, NULL);

  lv_obj_t *lblClose = lv_label_create(btn_close_alert);
  lv_label_set_text(lblClose, "CLOSE / OK");
  lv_obj_set_style_text_color(lblClose, lv_color_hex(0xFFFFFF), 0);
  lv_obj_center(lblClose);

  lv_obj_add_flag(alert_backdrop, LV_OBJ_FLAG_HIDDEN);

  apply_theme_styles();
}

void ui_panel_set_alert_close_cb(AlertCloseCallback cb) {
  g_alertCloseCb = cb;
}

void ui_panel_set_theme_cb(ThemeChangedCallback cb) {
  g_themeCb = cb;
}

void ui_panel_set_theme(uint8_t themeId) {
  g_themeId = (themeId < THEME_COUNT) ? themeId : THEME_SLATE_DARK;
  apply_theme_styles();
}

uint8_t ui_panel_get_theme() {
  return g_themeId;
}

void ui_panel_set_net_status(NetStatus status) {
  g_netStatus = status;
  const PanelPalette &p = pal();
  switch (status) {
    case NET_ONLINE_MQTT:
      lv_label_set_text(lbl_conn, "ONLINE+MQTT");
      lv_obj_set_style_text_color(lbl_conn, lv_color_hex(p.ok), 0);
      lv_label_set_text(lbl_info_net, "Net: Online + MQTT ON");
      lv_obj_set_style_text_color(lbl_info_net, lv_color_hex(p.ok), 0);
      break;
    case NET_ONLINE_NO_MQTT:
      lv_label_set_text(lbl_conn, "NO MQTT");
      lv_obj_set_style_text_color(lbl_conn, lv_color_hex(p.warn), 0);
      lv_label_set_text(lbl_info_net, "Net: Online (MQTT OFF)");
      lv_obj_set_style_text_color(lbl_info_net, lv_color_hex(p.warn), 0);
      break;
    case NET_MOCK:
      lv_label_set_text(lbl_conn, "MOCK MODE");
      lv_obj_set_style_text_color(lbl_conn, lv_color_hex(p.warn), 0);
      lv_label_set_text(lbl_info_net, "Net: Mock Mode");
      lv_obj_set_style_text_color(lbl_info_net, lv_color_hex(p.warn), 0);
      break;
    default:
      lv_label_set_text(lbl_conn, "OFFLINE");
      lv_obj_set_style_text_color(lbl_conn, lv_color_hex(p.err), 0);
      lv_label_set_text(lbl_info_net, "Net: Offline");
      lv_obj_set_style_text_color(lbl_info_net, lv_color_hex(p.err), 0);
      break;
  }
  if (btn_info != NULL) {
    lv_obj_align_to(lbl_conn, btn_info, LV_ALIGN_OUT_LEFT_MID, -6, 0);
  }
}

void ui_panel_set_sys_info(const char *wifiSsid, uint8_t channel,
                           const char *panelMac, const char *hubMac) {
  char buf[64];
  snprintf(buf, sizeof(buf), "Wi-Fi: %s  |  CH: %u",
           (wifiSsid && wifiSsid[0]) ? wifiSsid : "--", channel);
  lv_label_set_text(lbl_info_wifi, buf);

  snprintf(buf, sizeof(buf), "Panel: %s", panelMac ? panelMac : "--");
  lv_label_set_text(lbl_info_mac, buf);

  snprintf(buf, sizeof(buf), "Hub:   %s", hubMac ? hubMac : "--");
  lv_label_set_text(lbl_info_hub, buf);
}

void ui_panel_update_last_data(uint32_t secondsAgo, bool hasData) {
  if (!hasData) {
    lv_label_set_text(lbl_info_last, "Last Data: --");
    return;
  }
  char buf[40];
  if (secondsAgo < 60) {
    snprintf(buf, sizeof(buf), "Last Data: %lus ago", (unsigned long)secondsAgo);
  } else {
    snprintf(buf, sizeof(buf), "Last Data: %lum %lus ago",
             (unsigned long)(secondsAgo / 60), (unsigned long)(secondsAgo % 60));
  }
  lv_label_set_text(lbl_info_last, buf);
}

void ui_panel_clear_sensors() {
  g_wroomOnline = false;
  g_bleOnline = false;
  lv_label_set_text(lbl_temp, "--");
  lv_label_set_text(lbl_humi, "--");
  lv_label_set_text(lbl_light, "--");
  set_status_pill(dot_espnow, lbl_espnow_st, false);
  set_status_pill(dot_ble, lbl_ble_st, false);
}

void ui_panel_update_sensors(float temp, float humi, int lightLux,
                             bool relayState, bool awayMode,
                             bool bleOnline, bool wroomOnline) {
  char buf[32];
  g_wroomOnline = wroomOnline;
  g_bleOnline = bleOnline;

  set_status_pill(dot_espnow, lbl_espnow_st, wroomOnline);
  set_status_pill(dot_ble, lbl_ble_st, bleOnline);

  if (bleOnline && !isnan(temp)) {
    snprintf(buf, sizeof(buf), "%.1f \xC2\xB0" "C", temp);
    lv_label_set_text(lbl_temp, buf);
  } else {
    lv_label_set_text(lbl_temp, "--");
  }

  if (bleOnline && !isnan(humi)) {
    snprintf(buf, sizeof(buf), "%.1f %%", humi);
    lv_label_set_text(lbl_humi, buf);
  } else {
    lv_label_set_text(lbl_humi, "--");
  }

  if (wroomOnline && lightLux >= 0) {
    snprintf(buf, sizeof(buf), "%d lux", lightLux);
    lv_label_set_text(lbl_light, buf);
  } else {
    lv_label_set_text(lbl_light, "--");
  }

  g_ignoreUiEvent = true;

  if (relayState) lv_obj_add_state(sw_relay, LV_STATE_CHECKED);
  else            lv_obj_clear_state(sw_relay, LV_STATE_CHECKED);
  update_relay_label(relayState);

  if (awayMode)   lv_obj_add_state(sw_away, LV_STATE_CHECKED);
  else            lv_obj_clear_state(sw_away, LV_STATE_CHECKED);
  update_away_label(awayMode);

  g_ignoreUiEvent = false;
}

void ui_panel_show_alert(const char *title, const char *message) {
  lv_label_set_text(lbl_alert_title, title);
  lv_label_set_text(lbl_alert_msg, message);
  lv_obj_clear_flag(alert_backdrop, LV_OBJ_FLAG_HIDDEN);
  lv_obj_move_foreground(alert_backdrop);
}

void ui_panel_hide_alert() {
  lv_obj_add_flag(alert_backdrop, LV_OBJ_FLAG_HIDDEN);
}
