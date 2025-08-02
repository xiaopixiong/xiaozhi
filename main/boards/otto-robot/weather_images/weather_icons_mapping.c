/*
 * 天气图标映射函数
 * 由convert_weather_icons_simple.py自动生成
 */

#include "weather_icons_generated.h"
#include <string.h>
#include <stdbool.h>  // 添加bool类型支持

const lv_img_dsc_t* GetWeatherIconImage(const char* icon_code, bool is_night) {
    if (!icon_code) return &weather_unknown;
    
    // 晴天 - 根据白天/夜晚选择不同图标
    if (strcmp(icon_code, "0") == 0 || strcmp(icon_code, "1") == 0) {
        return is_night ? &weather_clear_night : &weather_sunny;
    }
    
    // 多云
    if (strcmp(icon_code, "4") == 0 || strcmp(icon_code, "5") == 0 || 
        strcmp(icon_code, "6") == 0 || strcmp(icon_code, "7") == 0) {
        return &weather_partly_cloudy;
    }
    
    // 阴天
    if (strcmp(icon_code, "8") == 0 || strcmp(icon_code, "9") == 0) {
        return &weather_cloudy;
    }
    
    // 阵雨
    if (strcmp(icon_code, "10") == 0 || strcmp(icon_code, "11") == 0 || strcmp(icon_code, "12") == 0) {
        return &weather_shower;
    }
    
    // 雨天
    if (strcmp(icon_code, "13") == 0 || strcmp(icon_code, "14") == 0 || strcmp(icon_code, "15") == 0 || 
        strcmp(icon_code, "16") == 0 || strcmp(icon_code, "17") == 0 || strcmp(icon_code, "18") == 0) {
        return &weather_rain;
    }
    
    // 雪天
    if (strcmp(icon_code, "19") == 0 || strcmp(icon_code, "20") == 0 || strcmp(icon_code, "21") == 0 || 
        strcmp(icon_code, "22") == 0 || strcmp(icon_code, "23") == 0) {
        return &weather_snow;
    }
    
    // 雷阵雨
    if (strcmp(icon_code, "24") == 0 || strcmp(icon_code, "25") == 0) {
        return &weather_thunderstorm;
    }
    
    // 雾天
    if (strcmp(icon_code, "26") == 0 || strcmp(icon_code, "27") == 0 || strcmp(icon_code, "28") == 0) {
        return &weather_fog;
    }
    
    // 风天
    if (strcmp(icon_code, "29") == 0 || strcmp(icon_code, "30") == 0) {
        return &weather_wind;
    }
    
    // 沙尘暴
    if (strcmp(icon_code, "31") == 0 || strcmp(icon_code, "32") == 0 || strcmp(icon_code, "33") == 0 || 
        strcmp(icon_code, "34") == 0 || strcmp(icon_code, "35") == 0) {
        return &weather_dust;
    }
    
    // 雨夹雪
    if (strcmp(icon_code, "36") == 0 || strcmp(icon_code, "37") == 0 || strcmp(icon_code, "38") == 0) {
        return &weather_sleet;
    }
    
    // 默认返回未知天气图标
    return &weather_unknown;
}
