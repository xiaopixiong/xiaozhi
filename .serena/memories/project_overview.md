项目名称：小智Alarm（xiaozhi-alarm-main）

项目简介：
- 这是基于 ESP32 平台的智能语音闹钟项目，支持语音控制闹钟的设置。
- 主要功能包括：定时提醒、语音控制、音频播放、闹钟持久化等。
- 适配 ESP32-C3 板卡，其他板卡可自行扩展。

技术栈：
- C++（主代码）
- ESP-IDF（ESP32 官方开发框架）
- FreeRTOS（实时操作系统）
- NVS（非易失性存储，保存闹钟信息）
- Opus（音频编解码）

主要目录结构：
- main/AlarmClock/  闹钟核心逻辑
- main/application.*  应用主入口、主循环
- main/assets/  资源文件
- main/audio_codecs/  音频编解码
- main/boards/  板卡适配
- main/iot/  物联网相关
- scripts/  辅助脚本（如音频转换）

主要功能说明：
- 支持通过语音或远程指令设置闹钟。
- 闹钟到点后可播放本地音频铃声。
- 闹钟信息掉电不丢失，自动恢复。
- 支持自定义音频铃声（需转为 opus/p3 格式）。

如需开发、调试或扩展功能，请参考 README.md 及 main 目录下相关代码。