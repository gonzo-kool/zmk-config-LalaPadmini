/*
 * DYA Studio の詳細設定に「タップクリックのオン・オフ」を表示する。
 * 値は左右それぞれが保存し、自分のトラックパッドに反映する。
 */
#include <string.h>
#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/logging/log.h>

#include <cormoran/zmk/custom_settings.h>
#include <zmk/event_manager.h>

#include "../drivers/input/lalapad_pinnacle.h"

LOG_MODULE_REGISTER(lalapad_trackpad_settings, CONFIG_ZMK_LOG_LEVEL);

#define SUBSYSTEM_ID "lalapad__trackpad"
#define KEY_TAP_CLICK "tap_click"

ZMK_CUSTOM_SETTING_DEFINE(lalapad_tap_click, SUBSYSTEM_ID, KEY_TAP_CLICK,
                          ZMK_CUSTOM_SETTING_VALUE_TYPE_BOOL, ZMK_CUSTOM_SETTING_VALUE_BOOL(true),
                          ZMK_CUSTOM_SETTING_CONFIDENTIALITY_RPC_PUBLIC,
                          ZMK_CUSTOM_SETTING_PERMISSION_UNSECURE,
                          ZMK_CUSTOM_SETTING_PERMISSION_SECURE, ZMK_CUSTOM_SETTING_NO_CONSTRAINT);

#if IS_ENABLED(CONFIG_ZMK_CUSTOM_SETTINGS_STUDIO_RPC)
// DYA Studio が設定グループを見つけられるように登録する (独自の通信はしない)
#include <zmk/studio/custom.h>

static struct zmk_rpc_custom_subsystem_meta lalapad_trackpad_meta = {
    .security = ZMK_STUDIO_RPC_HANDLER_UNSECURED,
};

ZMK_RPC_CUSTOM_SUBSYSTEM(lalapad__trackpad, &lalapad_trackpad_meta, lalapad_trackpad_rpc);

static bool lalapad_trackpad_rpc(const zmk_custom_CallRequest *req, pb_callback_t *res) {
    return false;
}
#endif

static const struct device *const trackpad =
    DEVICE_DT_GET(DT_COMPAT_GET_ANY_STATUS_OKAY(lalapad_pinnacle));

// パッドとのSPI通信はドライバーと同じシステムワークキューで行い、競合を避ける
static void apply_work_handler(struct k_work *work) {
    struct zmk_custom_setting_value value;
    int ret = zmk_custom_setting_read_by_key(SUBSYSTEM_ID, KEY_TAP_CLICK, &value);
    if (ret < 0 || !device_is_ready(trackpad)) {
        LOG_WRN("tap_click not applied (%d)", ret);
        return;
    }
    ret = pinnacle_set_tap(trackpad, value.bool_value);
    if (ret < 0) {
        LOG_ERR("failed to set tap: %d", ret);
    }
}

static K_WORK_DEFINE(apply_work, apply_work_handler);

static int lalapad_trackpad_settings_listener(const zmk_event_t *eh) {
    const struct zmk_custom_setting_changed *changed = as_zmk_custom_setting_changed(eh);
    if (changed && strcmp(changed->setting->custom_subsystem_id, SUBSYSTEM_ID) != 0) {
        return ZMK_EV_EVENT_BUBBLE;
    }
    // 設定が変わったとき、または起動時に保存値の読み込みが終わったとき
    k_work_submit(&apply_work);
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(lalapad_trackpad_settings, lalapad_trackpad_settings_listener);
ZMK_SUBSCRIPTION(lalapad_trackpad_settings, zmk_custom_setting_changed);
ZMK_SUBSCRIPTION(lalapad_trackpad_settings, zmk_custom_settings_initialized);
