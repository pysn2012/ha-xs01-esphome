#pragma once

// 留言 / 日程看板数据层：最近 5 条，存 NVS（掉电不丢）
// 供 packages/message.yaml 的 lambda 调用

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include <nvs.h>

namespace mb {

static const int MAX_MSGS = 5;

struct Msg {
  char type = 'm';  // 'm' = 留言, 's' = 日程
  std::string title;
  std::string content;
  std::string color;  // "#RRGGBB" 或空（用类型默认色）
  std::string time;   // "2026-12-24 10:30" 或空
};

struct StoredMsg {
  char type;
  char title[48];
  char content[384];
  char color[8];
  char time[20];
};

inline Msg msgs[MAX_MSGS];
inline int msg_count = 0;
inline bool loaded = false;

// 按 UTF-8 字符边界截断，避免把汉字截成半个
inline std::string truncate_utf8(const std::string &s, size_t max_bytes) {
  if (s.size() <= max_bytes) return s;
  size_t n = max_bytes;
  while (n > 0 && (static_cast<unsigned char>(s[n]) & 0xC0) == 0x80) n--;
  return s.substr(0, n);
}

inline void copy_str(char *dst, size_t cap, const std::string &src) {
  std::string t = truncate_utf8(src, cap - 1);
  strncpy(dst, t.c_str(), cap - 1);
  dst[cap - 1] = 0;
}

inline void load() {
  if (loaded) return;
  loaded = true;
  nvs_handle_t h;
  if (nvs_open("mb", NVS_READONLY, &h) != ESP_OK) return;
  uint8_t cnt = 0;
  if (nvs_get_u8(h, "count", &cnt) == ESP_OK) {
    if (cnt > MAX_MSGS) cnt = MAX_MSGS;
    for (int i = 0; i < cnt; i++) {
      char key[8];
      snprintf(key, sizeof(key), "m%d", i);
      StoredMsg sm{};
      size_t len = sizeof(sm);
      if (nvs_get_blob(h, key, &sm, &len) == ESP_OK) {
        msgs[i].type = sm.type;
        msgs[i].title = sm.title;
        msgs[i].content = sm.content;
        msgs[i].color = sm.color;
        msgs[i].time = sm.time;
      }
    }
    msg_count = cnt;
  }
  nvs_close(h);
}

inline void save() {
  nvs_handle_t h;
  if (nvs_open("mb", NVS_READWRITE, &h) != ESP_OK) return;
  for (int i = 0; i < msg_count; i++) {
    StoredMsg sm{};
    sm.type = msgs[i].type;
    copy_str(sm.title, sizeof(sm.title), msgs[i].title);
    copy_str(sm.content, sizeof(sm.content), msgs[i].content);
    copy_str(sm.color, sizeof(sm.color), msgs[i].color);
    copy_str(sm.time, sizeof(sm.time), msgs[i].time);
    char key[8];
    snprintf(key, sizeof(key), "m%d", i);
    nvs_set_blob(h, key, &sm, sizeof(sm));
  }
  nvs_set_u8(h, "count", static_cast<uint8_t>(msg_count));
  nvs_commit(h);
  nvs_close(h);
}

// 新消息插到最前，最多保留 5 条
inline void add(char type, const std::string &title, const std::string &content,
                const std::string &color, const std::string &time) {
  load();
  int n = msg_count < MAX_MSGS ? msg_count : MAX_MSGS - 1;
  for (int i = n; i > 0; i--) msgs[i] = msgs[i - 1];
  msgs[0].type = type;
  msgs[0].title = title.empty() ? std::string(type == 's' ? "日程提醒" : "家庭留言") : title;
  msgs[0].content = content;
  msgs[0].color = color;
  msgs[0].time = time;
  if (msg_count < MAX_MSGS) msg_count++;
  save();
}

// "#RRGGBB" -> 0xRRGGBB；解析失败返回 def
inline uint32_t parse_color(const std::string &s, uint32_t def) {
  if (s.size() == 7 && s[0] == '#') {
    char *end = nullptr;
    unsigned long v = strtoul(s.c_str() + 1, &end, 16);
    if (end && *end == 0) return static_cast<uint32_t>(v) & 0xFFFFFF;
  }
  return def;
}

inline uint32_t msg_color(const Msg &m) {
  return parse_color(m.color, m.type == 's' ? 0xFFB300 : 0x4FC3F7);
}

}  // namespace mb
