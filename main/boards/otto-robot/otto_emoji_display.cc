#include "otto_emoji_display.h"

#include <esp_log.h>

#include <algorithm>
#include <cstring>
#include <string>
#include <ctime>

#include "display/lcd_display.h"
#include "font_awesome_symbols.h"
#include "application.h"

#define TAG "OttoEmojiDisplay"

// 表情映射表 - 将原版21种表情映射到现有6个GIF
const OttoEmojiDisplay::EmotionMap OttoEmojiDisplay::emotion_maps_[] = {
    // 中性/平静类表情 -> staticstate
    {"neutral", &staticstate},
    {"relaxed", &staticstate},
    {"sleepy", &staticstate},

    // 积极/开心类表情 -> happy
    {"happy", &happy},
    {"laughing", &happy},
    {"funny", &happy},
    {"loving", &happy},
    {"confident", &happy},
    {"winking", &happy},
    {"cool", &happy},
    {"delicious", &happy},
    {"kissy", &happy},
    {"silly", &happy},

    // 悲伤类表情 -> sad
    {"sad", &sad},
    {"crying", &sad},

    // 愤怒类表情 -> anger
    {"angry", &anger},

    // 惊讶类表情 -> scare
    {"surprised", &scare},
    {"shocked", &scare},

    // 思考/困惑类表情 -> buxue
    {"thinking", &buxue},
    {"confused", &buxue},
    {"embarrassed", &buxue},

    {nullptr, nullptr}  // 结束标记
};

OttoEmojiDisplay::OttoEmojiDisplay(esp_lcd_panel_io_handle_t panel_io, esp_lcd_panel_handle_t panel,
                                   int width, int height, int offset_x, int offset_y, bool mirror_x,
                                   bool mirror_y, bool swap_xy, DisplayFonts fonts)
    : SpiLcdDisplay(panel_io, panel, width, height, offset_x, offset_y, mirror_x, mirror_y, swap_xy,
                    fonts),
      emotion_gif_(nullptr),
      time_weather_container_(nullptr),
      time_label_(nullptr),
      date_label_(nullptr),
      weather_icon_image_(nullptr),  // 修改：图标改为图片组件
      weather_temp_label_(nullptr),
      weather_desc_label_(nullptr),
      time_weather_timer_(nullptr),
      time_weather_visible_(false) {
    SetupGifContainer();
    SetupTimeWeatherContainer();
    // CreateTimeWeatherTimer();
};

OttoEmojiDisplay::~OttoEmojiDisplay() {
    if (time_weather_timer_) {
        esp_timer_stop(time_weather_timer_);
        esp_timer_delete(time_weather_timer_);
    }
}

void OttoEmojiDisplay::SetupGifContainer() {
    DisplayLockGuard lock(this);

    if (emotion_label_) {
        lv_obj_del(emotion_label_);
    }

    if (chat_message_label_) {
        lv_obj_del(chat_message_label_);
    }
    if (content_) {
        lv_obj_del(content_);
    }

    content_ = lv_obj_create(container_);
    lv_obj_set_scrollbar_mode(content_, LV_SCROLLBAR_MODE_OFF);
    lv_obj_set_size(content_, LV_HOR_RES, LV_HOR_RES);
    lv_obj_set_style_bg_opa(content_, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(content_, 0, 0);
    lv_obj_set_flex_grow(content_, 1);
    lv_obj_center(content_);

    emotion_label_ = lv_label_create(content_);
    lv_label_set_text(emotion_label_, "");
    lv_obj_set_width(emotion_label_, 0);
    lv_obj_set_style_border_width(emotion_label_, 0, 0);
    lv_obj_add_flag(emotion_label_, LV_OBJ_FLAG_HIDDEN);

    emotion_gif_ = lv_gif_create(content_);
    int gif_size = LV_HOR_RES;
    lv_obj_set_size(emotion_gif_, gif_size, gif_size);
    lv_obj_set_style_border_width(emotion_gif_, 0, 0);
    lv_obj_set_style_bg_opa(emotion_gif_, LV_OPA_TRANSP, 0);
    lv_obj_center(emotion_gif_);
    lv_gif_set_src(emotion_gif_, &staticstate);

    chat_message_label_ = lv_label_create(content_);
    lv_label_set_text(chat_message_label_, "");
    lv_obj_set_width(chat_message_label_, LV_HOR_RES * 0.9);
    lv_label_set_long_mode(chat_message_label_, LV_LABEL_LONG_SCROLL);
    lv_obj_set_style_text_align(chat_message_label_, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_color(chat_message_label_, lv_color_white(), 0);
    lv_obj_set_style_border_width(chat_message_label_, 0, 0);

    lv_obj_set_style_bg_opa(chat_message_label_, LV_OPA_70, 0);
    lv_obj_set_style_bg_color(chat_message_label_, lv_color_black(), 0);
    lv_obj_set_style_pad_ver(chat_message_label_, 5, 0);

    lv_obj_align(chat_message_label_, LV_ALIGN_BOTTOM_MID, 0, 0);

    LcdDisplay::SetTheme("dark");
}

void OttoEmojiDisplay::SetupTimeWeatherContainer() {
    DisplayLockGuard lock(this);

    // 创建时间天气容器
    time_weather_container_ = lv_obj_create(content_);
    lv_obj_set_size(time_weather_container_, LV_HOR_RES, LV_VER_RES);
    lv_obj_set_style_bg_opa(time_weather_container_, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(time_weather_container_, 0, 0);
    lv_obj_set_style_pad_all(time_weather_container_, 10, 0);
    lv_obj_center(time_weather_container_);
    lv_obj_add_flag(time_weather_container_, LV_OBJ_FLAG_HIDDEN);

    // 创建时间标签 (大字体)
    time_label_ = lv_label_create(time_weather_container_);
    lv_label_set_text(time_label_, "00:00");
    lv_obj_set_style_text_color(time_label_, lv_color_white(), 0);
    lv_obj_set_style_text_align(time_label_, LV_TEXT_ALIGN_CENTER, 0);
    if (fonts_.text_font) {
        lv_obj_set_style_text_font(time_label_, fonts_.text_font, 0);
    }
    lv_obj_align(time_label_, LV_ALIGN_TOP_MID, 0, 20);

    // 创建日期标签 (中等字体)
    date_label_ = lv_label_create(time_weather_container_);
    lv_label_set_text(date_label_, "2024-01-01");
    lv_obj_set_style_text_color(date_label_, lv_color_white(), 0);
    lv_obj_set_style_text_align(date_label_, LV_TEXT_ALIGN_CENTER, 0);
    if (fonts_.text_font) {
        lv_obj_set_style_text_font(date_label_, fonts_.text_font, 0);
    }
    lv_obj_align_to(date_label_, time_label_, LV_ALIGN_OUT_BOTTOM_MID, 0, 10);

    // 创建天气图标图片组件（替换原来的标签）
    weather_icon_image_ = lv_img_create(time_weather_container_);
    lv_img_set_src(weather_icon_image_, &weather_sunny); // 默认使用晴天图标
    lv_obj_set_size(weather_icon_image_, 48, 48); // 设置图标大小
    lv_obj_align_to(weather_icon_image_, date_label_, LV_ALIGN_OUT_BOTTOM_MID, 0, 20);

    // 创建温度标签
    weather_temp_label_ = lv_label_create(time_weather_container_);
    lv_label_set_text(weather_temp_label_, "22°C");
    lv_obj_set_style_text_color(weather_temp_label_, lv_color_white(), 0);
    lv_obj_set_style_text_align(weather_temp_label_, LV_TEXT_ALIGN_CENTER, 0);
    if (fonts_.text_font) {
        lv_obj_set_style_text_font(weather_temp_label_, fonts_.text_font, 0);
    }
    lv_obj_align_to(weather_temp_label_, weather_icon_image_, LV_ALIGN_OUT_BOTTOM_MID, 0, 10);

    // 创建天气描述标签
    weather_desc_label_ = lv_label_create(time_weather_container_);
    lv_label_set_text(weather_desc_label_, "晴天");
    lv_obj_set_style_text_color(weather_desc_label_, lv_color_make(200, 200, 200), 0);  // 浅灰色
    lv_obj_set_style_text_align(weather_desc_label_, LV_TEXT_ALIGN_CENTER, 0);
    if (fonts_.text_font) {
        lv_obj_set_style_text_font(weather_desc_label_, fonts_.text_font, 0);
    }
    lv_obj_align_to(weather_desc_label_, weather_temp_label_, LV_ALIGN_OUT_BOTTOM_MID, 0, 5);
}

void OttoEmojiDisplay::CreateTimeWeatherTimer() {
    esp_timer_create_args_t timer_args = {
        .callback = TimeWeatherTimerCallback,
        .arg = this,
        .dispatch_method = ESP_TIMER_TASK,
        .name = "time_weather_timer",
        .skip_unhandled_events = true,
    };
    ESP_ERROR_CHECK(esp_timer_create(&timer_args, &time_weather_timer_));
}

void OttoEmojiDisplay::TimeWeatherTimerCallback(void* arg) {
    OttoEmojiDisplay* display = static_cast<OttoEmojiDisplay*>(arg);
    display->UpdateTimeWeatherDisplay();
}

void OttoEmojiDisplay::ShowTimeWeather(bool show) {
    DisplayLockGuard lock(this);
    
    time_weather_visible_ = show;
    
    if (show) {
        // 隐藏表情和聊天消息
        if (emotion_gif_) {
            lv_obj_add_flag(emotion_gif_, LV_OBJ_FLAG_HIDDEN);
        }
        if (chat_message_label_) {
            lv_obj_add_flag(chat_message_label_, LV_OBJ_FLAG_HIDDEN);
        }
        
        // 显示时间天气容器
        if (time_weather_container_) {
            lv_obj_clear_flag(time_weather_container_, LV_OBJ_FLAG_HIDDEN);
        }
        
        // 更新显示内容
        UpdateTimeWeatherDisplay();
        
        // 启动定时器，每分钟更新一次
        // esp_timer_start_periodic(time_weather_timer_, 60 * 1000 * 1000);  // 60秒
        
        ESP_LOGI(TAG, "时间天气显示已启用");
    } else {
        // 隐藏时间天气容器
        if (time_weather_container_) {
            lv_obj_add_flag(time_weather_container_, LV_OBJ_FLAG_HIDDEN);
        }
        
        // 显示表情
        if (emotion_gif_) {
            lv_obj_clear_flag(emotion_gif_, LV_OBJ_FLAG_HIDDEN);
        }
        
        // 停止定时器
        esp_timer_stop(time_weather_timer_);
        
        ESP_LOGI(TAG, "时间天气显示已禁用");
    }
}

void OttoEmojiDisplay::UpdateTimeWeatherDisplay() {
    if (!time_weather_visible_ || !time_label_ || !date_label_) {
        return;
    }
    
    DisplayLockGuard lock(this);
    
    // 获取当前时间
    time_t now = time(NULL);
    struct tm* timeinfo = localtime(&now);
    
    // 格式化时间 (HH:MM)
    char time_str[32];
    strftime(time_str, sizeof(time_str), "%H:%M", timeinfo);
    lv_label_set_text(time_label_, time_str);
    
    // 格式化日期 (YYYY-MM-DD)
    char date_str[32];
    strftime(date_str, sizeof(date_str), "%Y-%m-%d", timeinfo);
    lv_label_set_text(date_label_, date_str);
    
    // 获取真实天气数据
    auto* weather_manager = &WeatherManager::GetInstance();
    if (weather_manager->IsInitialized()) {
        auto* weather_service = weather_manager->GetWeatherService();
        if (weather_service && weather_service->ShouldRefresh()) {
            // 异步获取最新天气数据
            weather_service->FetchWeatherAsync([this](const WeatherData& data) {
                Application::GetInstance().Schedule([this, data]() {
                    UpdateWeatherDisplay(data);
                });
            });
        } else if (weather_service) {
            // 使用缓存的天气数据
            const WeatherData& cached_data = weather_service->GetLastWeatherData();
            UpdateWeatherDisplay(cached_data);
        } else {
            // 使用默认天气数据
            DisplayDefaultWeather();
        }
    } else {
        // 天气服务未初始化，显示默认数据
        DisplayDefaultWeather();
    }
    
    ESP_LOGI(TAG, "时间天气显示已更新: %s %s", time_str, date_str);
}

void OttoEmojiDisplay::UpdateWeatherDisplay(const WeatherData& data) {
    DisplayLockGuard lock(this);
    
    if (!time_weather_visible_) {
        return;
    }
    
    if (data.is_valid) {
        // 使用真实天气数据
        char temp_str[32];
        snprintf(temp_str, sizeof(temp_str), "%.0f°C", data.temperature);
        
        // 使用天气图片映射函数获取图标
        // 简单的夜晚判断：根据小时数判断，6-18为白天，其他为夜晚
        time_t now = time(nullptr);
        struct tm* timeinfo = localtime(&now);
        bool is_night = (timeinfo->tm_hour < 6 || timeinfo->tm_hour >= 18);
        
        // 修改：使用新的图片图标获取函数，参数为const char*
        const lv_img_dsc_t* weather_icon = GetWeatherIconImage(data.icon_code.c_str(), is_night);
        
        if (weather_icon_image_) {
            lv_img_set_src(weather_icon_image_, weather_icon);
        }
        if (weather_temp_label_) {
            lv_label_set_text(weather_temp_label_, temp_str);
        }
        if (weather_desc_label_) {
            lv_label_set_text(weather_desc_label_, data.description.c_str());
        }
        
        ESP_LOGI(TAG, "天气显示更新: %s, %.0f°C, %s", 
                 data.description.c_str(), data.temperature, data.icon_code.c_str());
    } else {
        DisplayDefaultWeather();
    }
}

void OttoEmojiDisplay::DisplayDefaultWeather() {
    DisplayLockGuard lock(this);
    
    if (!time_weather_visible_) {
        return;
    }
    
    // 显示默认天气信息
    if (weather_icon_image_) {
        // 使用新的图片图标获取函数显示默认的晴天图标
        const lv_img_dsc_t* default_icon = GetWeatherIconImage("1", false);  // 晴天图标
        lv_img_set_src(weather_icon_image_, default_icon);
    }
    if (weather_temp_label_) {
        lv_label_set_text(weather_temp_label_, "--°C");
    }
    if (weather_desc_label_) {
        lv_label_set_text(weather_desc_label_, "获取中...");
    }
    
    ESP_LOGW(TAG, "显示默认天气数据");
}

void OttoEmojiDisplay::SetEmotion(const char* emotion) {
    if (!emotion || !emotion_gif_) {
        return;
    }

    DisplayLockGuard lock(this);

    for (const auto& map : emotion_maps_) {
        if (map.name && strcmp(map.name, emotion) == 0) {
            lv_gif_set_src(emotion_gif_, map.gif);
            ESP_LOGI(TAG, "设置表情: %s", emotion);
            return;
        }
    }

    lv_gif_set_src(emotion_gif_, &staticstate);
    ESP_LOGI(TAG, "未知表情'%s'，使用默认", emotion);
}

void OttoEmojiDisplay::SetChatMessage(const char* role, const char* content) {
    ESP_LOGI(TAG, "SetChatMessage 被调用: role=[%s], content=[%s]", role ? role : "null", content ? content : "null");
    
    DisplayLockGuard lock(this);
    if (chat_message_label_ == nullptr) {
        ESP_LOGE(TAG, "chat_message_label_ 为空!");
        return;
    }

    if (content == nullptr || strlen(content) == 0) {
        ESP_LOGI(TAG, "内容为空，隐藏标签");
        lv_obj_add_flag(chat_message_label_, LV_OBJ_FLAG_HIDDEN);
        return;
    }

    lv_label_set_text(chat_message_label_, content);
    lv_obj_clear_flag(chat_message_label_, LV_OBJ_FLAG_HIDDEN);

    ESP_LOGI(TAG, "设置聊天消息 [%s]: %s", role, content);
}

void OttoEmojiDisplay::SetIcon(const char* icon) {
    if (!icon) {
        return;
    }

    DisplayLockGuard lock(this);

    if (chat_message_label_ != nullptr) {
        std::string icon_message = std::string(icon) + " ";

        if (strcmp(icon, FONT_AWESOME_DOWNLOAD) == 0) {
            icon_message += "正在升级...";
        } else {
            icon_message += "系统状态";
        }

        lv_label_set_text(chat_message_label_, icon_message.c_str());
        lv_obj_clear_flag(chat_message_label_, LV_OBJ_FLAG_HIDDEN);

        ESP_LOGI(TAG, "设置图标: %s", icon);
    }
}


void OttoEmojiDisplay::SetMusicInfo(const char* song_name) {
    if (!song_name) {
        return;
    }

    DisplayLockGuard lock(this);

    if (chat_message_label_ == nullptr) {
        return;
    }

    if (strlen(song_name) > 0) {
        std::string music_text = song_name;
        lv_label_set_text(chat_message_label_, music_text.c_str());
        lv_obj_clear_flag(chat_message_label_, LV_OBJ_FLAG_HIDDEN);
        
        ESP_LOGI(TAG, "设置音乐信息: %s", song_name);
    } else {
        // 清空音乐信息显示
        lv_label_set_text(chat_message_label_, "");
        lv_obj_add_flag(chat_message_label_, LV_OBJ_FLAG_HIDDEN);
    }
}