#pragma once

#include <libs/gif/lv_gif.h>
#include <esp_timer.h>

#include "display/lcd_display.h"
#include "otto_emoji_gif.h"
#include "weather_service.h"
#include "weather_images/weather_icons_generated.h"  // 使用生成的天气图标头文件

/**
 * @brief Otto机器人GIF表情显示类
 * 继承LcdDisplay，添加GIF表情支持
 */
class OttoEmojiDisplay : public SpiLcdDisplay {
public:
    /**
     * @brief 构造函数，参数与SpiLcdDisplay相同
     */
    OttoEmojiDisplay(esp_lcd_panel_io_handle_t panel_io, esp_lcd_panel_handle_t panel, int width,
                     int height, int offset_x, int offset_y, bool mirror_x, bool mirror_y,
                     bool swap_xy, DisplayFonts fonts);

    virtual ~OttoEmojiDisplay();

    // 重写表情设置方法
    virtual void SetEmotion(const char* emotion) override;

    // 重写聊天消息设置方法
    virtual void SetChatMessage(const char* role, const char* content) override;

    // 添加SetIcon方法声明
    virtual void SetIcon(const char* icon) override;

    // 新增：显示时间和天气
    void ShowTimeWeather(bool show);
    void UpdateTimeWeatherDisplay();

    // 新增：更新天气显示
    void UpdateWeatherDisplay(const WeatherData& data);
    void DisplayDefaultWeather();

    // 重写SetMusicInfo方法
    virtual void SetMusicInfo(const char* song_name) override;

private:
    void SetupGifContainer();
    void SetupTimeWeatherContainer();
    void CreateTimeWeatherTimer();
    static void TimeWeatherTimerCallback(void* arg);

    lv_obj_t* emotion_gif_;  ///< GIF表情组件
    
    // 时间天气显示组件
    lv_obj_t* time_weather_container_;
    lv_obj_t* time_label_;
    lv_obj_t* date_label_;
    lv_obj_t* weather_icon_image_;     // 天气图标图片组件
    lv_obj_t* weather_temp_label_;
    lv_obj_t* weather_desc_label_;
    esp_timer_handle_t time_weather_timer_;
    bool time_weather_visible_;

    // 表情映射
    struct EmotionMap {
        const char* name;
        const lv_img_dsc_t* gif;
    };

    static const EmotionMap emotion_maps_[];
};