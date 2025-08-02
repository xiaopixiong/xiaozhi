/*
 * 天气图标声明文件
 * 由convert_weather_icons_simple.py自动生成
 */

#pragma once

#include <lvgl.h>
#include <stdbool.h>  // 添加bool类型支持

#ifdef __cplusplus
extern "C" {
#endif

// 天气图标声明
LV_IMAGE_DECLARE(weather_sunny);
LV_IMAGE_DECLARE(weather_clear_night);
LV_IMAGE_DECLARE(weather_partly_cloudy);
LV_IMAGE_DECLARE(weather_cloudy);
LV_IMAGE_DECLARE(weather_shower);
LV_IMAGE_DECLARE(weather_rain);
LV_IMAGE_DECLARE(weather_thunderstorm);
LV_IMAGE_DECLARE(weather_snow);
LV_IMAGE_DECLARE(weather_sleet);
LV_IMAGE_DECLARE(weather_fog);
LV_IMAGE_DECLARE(weather_wind);
LV_IMAGE_DECLARE(weather_dust);
LV_IMAGE_DECLARE(weather_unknown);

// 根据天气代码获取对应图标
const lv_img_dsc_t* GetWeatherIconImage(const char* icon_code, bool is_night);

#ifdef __cplusplus
}
#endif
