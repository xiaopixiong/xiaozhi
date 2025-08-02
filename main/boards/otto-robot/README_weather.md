# Otto机器人真实天气数据功能

## 概述

Otto机器人现在支持显示真实的天气数据！当机器人处于idle状态时，会自动显示当前时间、日期和实时天气信息，包括温度、天气状况和图标。

## 功能特性

### ✅ 已实现功能

1. **真实天气数据获取**：使用心知天气API获取实时天气
2. **自动状态切换**：idle状态自动显示时间天气，其他状态显示表情
3. **智能缓存**：天气数据缓存30分钟，减少API调用次数
4. **错误处理**：网络失败时显示默认信息，不影响系统运行
5. **中文支持**：天气描述原生中文显示，更友好的用户体验
6. **丰富信息**：显示温度、天气状况、风向风速、湿度等详细信息

### 🎨 界面布局

```
┌─────────────────┐
│      14:35      │  <- 当前时间（大字体）
│   2024-01-15    │  <- 当前日期（中字体）
│       ☀        │  <- 天气图标（大字体，彩色）
│      22°C       │  <- 实时温度（中字体）
│      晴天       │  <- 天气描述（小字体）
└─────────────────┘
```

## 设置步骤

### 1. 获取心知天气API密钥

1. 访问 [心知天气官网](https://seniverse.com/)
2. 点击 "控制台" 注册免费账号
3. 验证邮箱地址
4. 登录控制台，创建应用
5. 复制API密钥

**免费版本限制：**
- 每日1000次API调用
- 支持国内370个主要城市
- 实时天气和3天预报
- 中文天气描述

### 2. 创建配置文件

1. 复制 `weather_config_example.h` 为 `weather_config.h`
2. 编辑 `weather_config.h` 文件：

```cpp
#pragma once

// 将YOUR_API_KEY_HERE替换为真实的API密钥
#define WEATHER_API_KEY "your_real_api_key_here"

// 设置您的城市坐标
#define DEFAULT_LATITUDE  39.9042   // 纬度
#define DEFAULT_LONGITUDE 116.4074  // 经度
```

### 3. 查找城市坐标

可以在以下网站查找您所在城市的坐标：
- [LatLong.net](https://www.latlong.net/)
- [GPS Coordinates](https://gps-coordinates.org/)

### 4. 编译和运行

配置完成后，重新编译和烧录固件即可享受真实天气数据功能。

## 常用城市坐标

| 城市 | 纬度 | 经度 |
|------|------|------|
| 北京 | 39.9042 | 116.4074 |
| 上海 | 31.2304 | 121.4737 |
| 广州 | 23.1291 | 113.2644 |
| 深圳 | 22.5431 | 114.0579 |
| 杭州 | 30.2741 | 120.1551 |
| 南京 | 32.0603 | 118.7969 |
| 成都 | 30.6598 | 104.0633 |
| 西安 | 34.3416 | 108.9398 |

## 技术实现

### 核心组件

1. **WeatherService**: 负责HTTP请求和数据解析
2. **WeatherManager**: 单例管理器，负责服务生命周期
3. **OttoEmojiDisplay**: 显示层，集成时间天气显示
4. **HTTP Client**: 网络请求组件

### 数据流程

```
1. Otto进入idle状态
2. 检查天气数据是否需要刷新
3. 发起HTTP请求到心知天气API
4. 解析JSON响应数据
5. 更新UI显示实时天气信息
6. 缓存数据30分钟
```

### API请求示例

```
GET /v3/weather/now.json?key=YOUR_API_KEY&location=39.9042:116.4074&language=zh-Hans&unit=c
Host: api.seniverse.com
```

### 响应数据格式

```json
{
  "results": [
    {
      "location": {
        "name": "北京"
      },
      "now": {
        "text": "晴",
        "code": "1",
        "temperature": "22",
        "humidity": "65",
        "pressure": "1013",
        "wind_direction": "东北",
        "wind_speed": "10",
        "wind_scale": "2"
      }
    }
  ]
}
```

## 错误处理

### 常见问题及解决方案

1. **显示"获取中..."**
   - 检查网络连接
   - 验证API密钥是否正确
   - 确认坐标格式正确

2. **API调用失败**
   - 检查API密钥是否有效
   - 确认每月调用次数未超限（免费版100万次/月）
   - 检查网络DNS设置

3. **天气数据不更新**
   - 数据自动缓存30分钟
   - 重启设备强制刷新
   - 检查系统时间是否正确

### 日志信息

在串口监视器中可以看到以下日志：

```
I (12345) WeatherService: WeatherService created for location: 39.9042, 116.4074
I (12350) WeatherService: Fetching weather from: /data/2.5/weather?lat=39.9042&lon=116.4074...
I (12400) WeatherService: Weather parsed: Beijing, 22.0°C, 晴天
I (12405) OttoEmojiDisplay: 真实天气数据已更新: ☀, 22°C, 晴天
```

## 心知天气API限制

### 免费版限制
- **调用次数**: 1000次/日
- **数据更新**: 实时更新
- **支持城市**: 国内370个主要城市
- **预报天数**: 3天

### 付费版功能
- 更高的调用频率
- 全球城市支持
- 15天天气预报
- 历史天气数据
- 更详细的气象数据

## 扩展功能建议

1. **位置服务**: 集成GPS自动获取位置
2. **天气预报**: 显示未来几天天气
3. **天气警报**: 恶劣天气提醒
4. **多城市**: 支持切换不同城市
5. **个性化**: 温度单位切换（°C/°F）

## 文件结构

```
main/boards/otto-robot/
├── weather_service.h          # 天气服务头文件
├── weather_service.cc         # 天气服务实现
├── weather_config_example.h   # 配置文件示例
├── weather_config.h           # 实际配置文件（需自建）
├── otto_emoji_display.h       # 显示组件头文件（已更新）
├── otto_emoji_display.cc      # 显示组件实现（已更新）
├── otto_robot.cc             # 主板实现（已更新）
└── README_weather.md         # 本说明文档
```

## 版权声明

天气数据由 [心知天气](https://seniverse.com/) 提供。
请遵守心知天气的使用条款和API限制。

---

🤖 享受您的Otto机器人智能天气助手功能！ 🌤️ 