#pragma once
// ESP32-P4 (rev v3.x) + ESP-IDF v6.1.x 启动期随机重启绕过
// 参考：espressif/esp-idf#19369 (IDFGH-18624)
//
// 现象：上电/软复位后约 1s（app_main 之前，ESPHome 日志尚未输出），CPU0 在 ROM memset
//   新任务栈（A1=0xa5a5a5a5）时发生 Store/Load access fault（常见 MEPC=0x4fc1a572），
//   随机重启 1~3 次后才成功进入系统。
// 原因：ESP-IDF 6.1 的 cache_hal_init() 在 P4 rev>=3.0 上把 L1 D-cache 的预取仲裁
//   （l1_dcache_undef_op）设为随机仲裁(2)。双核共享 L1 D-cache 时，CPU1 在启动等待
//   循环里紧密自旋读同一缓存行，会饿死 CPU0 的 cache miss，触发 DBUS timeout。
// 绕过：在全局构造函数里（CPU1 启动之前）把 L1 D-cache 仲裁改回安全值 0。
//   Espressif 已确认官方修复将合入 IDF v6.1/v6.2，届时删除本文件及 includes 引用。

#include "sdkconfig.h"

#if defined(CONFIG_IDF_TARGET_ESP32P4) && defined(CONFIG_ESP_REV_MIN_FULL) && (CONFIG_ESP_REV_MIN_FULL >= 300)
extern "C" {
#include "hal/cache_ll.h"
}

namespace {
__attribute__((constructor(101))) void ha_xs01_p4_dcache_arbiter_fix() {
  cache_ll_preload_set_strategy(1, CACHE_TYPE_DATA, CACHE_LL_ID_ALL, CACHE_LL_PRELOAD_UNTIL_FETCH_DONE);
}
}  // namespace
#endif
