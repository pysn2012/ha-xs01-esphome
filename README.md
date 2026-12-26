# HA-XS01 ESPHome 固件

HA-XS01 家庭中控面板的 ESPHome 固件配置，支持 GitHub Actions 在线编译。

## 功能特性

- 📅 **日期/时间显示** - SNTP 网络对时，自动更新
- 🌤️ **天气信息** - 对接 Home Assistant `weather` 实体，显示温度、湿度、体感、风向、气压、天气图标
- 🔌 **双路开关控制** - GPIO32/46 继电器，触摸/HA 双向同步
- 🎤 **语音助手状态** - 右上角 6 状态图标 (待机/监听/思考/播报/错误/离线)
- 💬 **留言板/日程弹窗** - 手机 HA App 点击发送，屏幕秒级弹出彩色卡片

## 硬件平台

| 组件 | 型号/规格 |
|------|-----------|
| 主控 | ESP32-P4 (rev3.2, 双核 360MHz) |
| Flash | 32MB |
| PSRAM | 32MB Hex 200MHz |
| 显示屏 | FL7703-720-PANEL, 720×720, MIPI-DSI 2-lane |
| 触摸 | CHSC5448, I2C 0x2E |
| 音频 DAC | ES8311, I2C 0x18 |
| 音频 ADC | ES7210, I2C 0x40 |
| WiFi | ESP32-C6, SDIO 4-bit |
| 继电器 | GPIO32, GPIO46 |
| 背光 | GPIO26 PWM 100Hz |

## 快速开始

### 1. GitHub Actions 在线编译 (推荐)

1. Fork 本仓库
2. 在 GitHub 仓库 Settings → Secrets and variables → Actions 中添加：
   ```
   WIFI_SSID: 你的WiFi名称
   WIFI_PASSWORD: 你的WiFi密码
   FALLBACK_AP_PASSWORD: 热点备用密码(≥8位)
   API_ENCRYPTION_KEY: 32字符十六进制密钥 (openssl rand -hex 16)
   OTA_PASSWORD: OTA更新密码
   ```
3. 进入 Actions 标签页 → "Build ESPHome HA-XS01" → Run workflow
4. 编译完成后在 Artifacts 下载固件

### 2. 本地编译烧录

```bash
# 安装 ESPHome
pip install esphome

# 创建 secrets.yaml
cat > secrets.yaml <<EOF
wifi_ssid: "你的WiFi"
wifi_password: "你的密码"
fallback_ap_password: "备用密码"
api_encryption_key: "32字符密钥"
ota_password: "OTA密码"
EOF

# 修改天气实体 ID (搜索替换 weather.home)
# 你的 HA 天气实体如: weather.heweather_xxx

# USB 串口首次烧录
esphome run ha-xs01.yaml --device /dev/ttyUSB0

# 后续 OTA 更新
esphome run ha-xs01.yaml
```

## Home Assistant 集成

### 天气实体配置
确保 HA 有 `weather.xxx` 实体，修改 `packages/weather.yaml` 中的 `entity_id`。

### 留言板/日程使用
烧录后 HA 自动生成两个服务，只需要 `content`（内容）一个参数，标题与颜色由固件自动处理：
- `esphome.ha_xs01_control_panel_show_message` - 发送留言（data: `content`）
- `esphome.ha_xs01_control_panel_show_schedule` - 发送日程（data: `content`）

**手机 HA App 交互**：
1. HA 添加辅助元素 `input_text.xs01_msg_content`（中控留言内容，最大 120 字）
2. `scripts.yaml` 添加脚本（如 `xs01_publish_message`）：读取 input_text → 调用上面的服务 → 清空 input_text
3. 仪表盘放一个输入框 + 两个按钮分别执行两个脚本

设备端各保留最近 5 条记录（NVS 掉电不丢），点击主界面「消息」卡片可查看历史并按时间点开大卡片。

## 目录结构

```
.
├── ha-xs01.yaml              # 主配置入口
├── packages/                 # 模块化配置包
│   ├── fonts.yaml            # 字体 (Noto Sans SC + Material Icons)
│   ├── hardware.yaml         # 硬件驱动 (显示/触摸/WiFi/音频/继电器)
│   ├── time.yaml             # SNTP 时间同步
│   ├── weather.yaml          # HA 天气传感器
│   ├── switches.yaml         # 双开关同步
│   ├── voice.yaml            # 语音助手状态机
│   ├── lvgl.yaml             # LVGL 单页面 UI
│   └── script.yaml           # 留言/日程弹窗脚本
├── components/chsc5448/      # 触摸驱动 (外部组件)
└── fonts/                    # 本地字体文件
```

## 版本历史

- **v0.1** - 初版：完整硬件驱动、UI、天气、开关、语音图标、留言板

## 致谢

- 论坛社区提供的硬件 IO 定义和原厂配置参考
- ESPHome、LVGL、Home Assistant 团队