#pragma once

#include <lvgl.h>

// 天气图标声明 - 对应心知天气API的图标代码
// 这些图标需要使用LVGL图片转换工具生成C数组

// 晴天类图标
LV_IMAGE_DECLARE(weather_sunny);        // 晴天 (codes: 0, 1)
LV_IMAGE_DECLARE(weather_clear_night);  // 晴夜 (codes: 0, 1 夜间)

// 云类图标  
LV_IMAGE_DECLARE(weather_partly_cloudy); // 多云 (codes: 4, 5, 6, 7)
LV_IMAGE_DECLARE(weather_cloudy);        // 阴天 (codes: 8, 9)

// 雨类图标
LV_IMAGE_DECLARE(weather_shower);       // 阵雨 (codes: 10, 11, 12)
LV_IMAGE_DECLARE(weather_rain);         // 雨天 (codes: 13, 14, 15, 16, 17, 18)
LV_IMAGE_DECLARE(weather_thunderstorm); // 雷阵雨 (codes: 24, 25)

// 雪类图标
LV_IMAGE_DECLARE(weather_snow);         // 雪天 (codes: 19, 20, 21, 22, 23)
LV_IMAGE_DECLARE(weather_sleet);        // 雨夹雪 (codes: 36, 37, 38)

// 特殊天气图标
LV_IMAGE_DECLARE(weather_fog);          // 雾天 (codes: 26, 27, 28)
LV_IMAGE_DECLARE(weather_wind);         // 风天 (codes: 29, 30)
LV_IMAGE_DECLARE(weather_dust);         // 沙尘暴 (codes: 31, 32, 33, 34, 35)

// 默认图标
LV_IMAGE_DECLARE(weather_unknown);      // 未知天气

/**
 * @brief 获取天气图标资源
 * @param icon_code 心知天气图标代码
 * @param is_night 是否为夜晚（可用于区分白天/夜晚图标）
 * @return 对应的图片资源指针
 */
const lv_img_dsc_t* GetWeatherIconImage(const std::string& icon_code, bool is_night = false); 