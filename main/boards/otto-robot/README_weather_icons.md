# Otto机器人天气图标集成指南

## 概述

这个指南帮助您将 `C:\project\otto\black` 路径下的天气图片集成到Otto机器人的天气显示系统中，替换原来的ASCII字符，显示更美观的天气图标。

## 图片要求

### 支持的文件格式
- **推荐**: PNG格式（支持透明背景）
- **备选**: JPG格式
- **尺寸**: 推荐48x48像素或64x64像素
- **颜色**: RGB彩色，适合黑色背景显示

### 文件命名规则

请将您的天气图片按以下命名规则重命名：

| 天气状况 | 文件名 | 心知天气代码 |
|---------|--------|-------------|
| 晴天 | `sunny.png` | 0, 1 |
| 晴夜 | `clear_night.png` | 0, 1 (夜间) |
| 多云 | `partly_cloudy.png` | 4, 5, 6, 7 |
| 阴天 | `cloudy.png` | 8, 9 |
| 阵雨 | `shower.png` | 10, 11, 12 |
| 雨天 | `rain.png` | 13-18 |
| 雷阵雨 | `thunderstorm.png` | 24, 25 |
| 雪天 | `snow.png` | 19-23 |
| 雨夹雪 | `sleet.png` | 36-38 |
| 雾天 | `fog.png` | 26-28 |
| 风天 | `wind.png` | 29, 30 |
| 沙尘暴 | `dust.png` | 31-35 |
| 未知天气 | `unknown.png` | 默认 |

## 集成步骤

### 第一步：准备图片文件

1. 确保图片文件已存放在 `C:\project\otto\black` 目录
2. 按照上表重命名文件（区分大小写）
3. 检查图片尺寸和格式

### 第二步：运行转换脚本

```bash
cd main/boards/otto-robot
python convert_weather_icons.py
```

脚本会：
- 检查源图片目录
- 转换图片为LVGL格式的C数组
- 输出到 `weather_images/` 目录

### 第三步：添加到构建系统

在 `main/CMakeLists.txt` 的 `SOURCES` 列表中添加：

```cmake
# 天气图标资源
boards/otto-robot/weather_icons.cc
boards/otto-robot/weather_images/weather_sunny.c
boards/otto-robot/weather_images/weather_clear_night.c
boards/otto-robot/weather_images/weather_partly_cloudy.c
boards/otto-robot/weather_images/weather_cloudy.c
boards/otto-robot/weather_images/weather_shower.c
boards/otto-robot/weather_images/weather_rain.c
boards/otto-robot/weather_images/weather_thunderstorm.c
boards/otto-robot/weather_images/weather_snow.c
boards/otto-robot/weather_images/weather_sleet.c
boards/otto-robot/weather_images/weather_fog.c
boards/otto-robot/weather_images/weather_wind.c
boards/otto-robot/weather_images/weather_dust.c
boards/otto-robot/weather_images/weather_unknown.c
```

### 第四步：编译和测试

```bash
# 重新编译项目
idf.py build

# 烧录到设备
idf.py flash
```

## 功能特性

### ✅ 已实现功能

1. **智能图标选择**：根据天气代码自动选择对应图标
2. **日夜区分**：晴天状态自动区分白天/夜晚图标
3. **错误处理**：缺失图标时使用默认晴天图标
4. **性能优化**：图片资源编译时嵌入，运行时高效显示
5. **尺寸适配**：自动调整图标大小适应显示区域

### 🎨 显示效果

```
┌─────────────────┐
│      14:35      │  <- 当前时间
│   2024-01-15    │  <- 当前日期
│      [图标]      │  <- 天气图片图标（48x48）
│      22°C       │  <- 实时温度
│      晴天       │  <- 天气描述
└─────────────────┘
```

## 故障排除

### 问题1：转换脚本失败
**原因**：图片路径不正确或格式不支持
**解决**：
- 检查 `C:\project\otto\black` 目录是否存在
- 确认图片格式为PNG或JPG
- 检查文件命名是否正确

### 问题2：编译错误
**原因**：CMakeLists.txt配置不正确
**解决**：
- 确保所有C文件都添加到SOURCES列表
- 检查文件路径是否正确
- 重新运行 `idf.py clean` 后重新编译

### 问题3：图标不显示
**原因**：图片资源未正确加载
**解决**：
- 检查串口日志中的错误信息
- 确认图片大小不超过ESP32内存限制
- 尝试减小图片尺寸或使用更简单的图片

### 问题4：图标显示异常
**原因**：图片格式或颜色深度问题
**解决**：
- 使用RGB565格式
- 避免使用过于复杂的图片
- 确保背景适合黑色主题显示

## 高级配置

### 自定义图片尺寸

在 `otto_emoji_display.cc` 中修改：

```cpp
lv_obj_set_size(weather_icon_image_, 64, 64); // 修改为64x64
```

### 添加新的天气状况

1. 在 `weather_icons.h` 中添加新的声明
2. 在 `weather_icons.cc` 中添加映射逻辑
3. 添加对应的图片文件和转换

### 启用调试日志

在 `weather_icons.cc` 中将：
```cpp
ESP_LOGD(TAG, "获取天气图标: code=%s", icon_code.c_str());
```
改为：
```cpp
ESP_LOGI(TAG, "获取天气图标: code=%s", icon_code.c_str());
```

## 注意事项

1. **内存占用**：每个48x48的RGB565图片约占用4.5KB内存
2. **图片数量**：建议控制在15个以内，避免内存不足
3. **更新频率**：天气图标随天气数据更新，通常30分钟一次
4. **兼容性**：确保图片在不同光线条件下都清晰可见

## 支持

如有问题，请：
1. 查看ESP32串口日志
2. 检查文件命名和路径
3. 确认图片格式和尺寸
4. 参考项目中其他图片资源的集成方式 