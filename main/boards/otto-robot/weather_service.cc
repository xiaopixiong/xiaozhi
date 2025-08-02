#include "weather_service.h"

#include <esp_log.h>
#include <cJSON.h>
#include <sstream>
#include <iomanip>
#include <ctime>

#define TAG "WeatherService"

// 静态成员定义
const std::string WeatherService::API_BASE_URL = "api.seniverse.com";
const int WeatherService::DATA_VALID_DURATION = 1800; // 30分钟

WeatherService::WeatherService(const std::string& api_key, double latitude, double longitude)
    : api_key_(api_key), latitude_(latitude), longitude_(longitude) {
    // 不在构造函数中创建HTTP客户端，延迟到需要时再创建
    ESP_LOGI(TAG, "WeatherService created for location: %.4f, %.4f", latitude_, longitude_);
}

WeatherService::~WeatherService() {
    ESP_LOGI(TAG, "WeatherService destroyed");
}

bool WeatherService::EnsureHttpClient() {
    if (!http_client_) {
        ESP_LOGI(TAG, "Creating HTTP client for weather service");
        http_client_ = std::unique_ptr<Http>(Board::GetInstance().CreateHttp());
        if (!http_client_) {
            ESP_LOGE(TAG, "Failed to create HTTP client");
            return false;
        }
    }
    return true;
}

void WeatherService::FetchWeatherAsync(WeatherCallback callback) {
    // 延迟创建HTTP客户端，避免在网络未准备好时阻塞
    if (!EnsureHttpClient()) {
        ESP_LOGE(TAG, "HTTP client not available");
        WeatherData invalid_data;
        invalid_data.is_valid = false;
        callback(invalid_data);
        return;
    }

    // 检查API密钥是否为示例密钥
    if (api_key_ == "PwCTSQ_eZAtHfnMld") {
        ESP_LOGW(TAG, "使用示例API密钥，返回模拟天气数据");
        WeatherData mock_data;
        mock_data.location = "北京";
        mock_data.temperature = 22.5f;
        mock_data.humidity = 65;
        mock_data.pressure = 1013;
        mock_data.description = "晴朗";
        mock_data.text = "晴朗";
        mock_data.code = "0";
        mock_data.icon_code = "0";
        mock_data.wind_speed = 3.2f;
        mock_data.wind_direction = "东南";
        mock_data.wind_scale = "1-2级";
        mock_data.visibility = 10;
        mock_data.cloud = 20;
        mock_data.dew = 15;
        mock_data.update_time = time(nullptr);
        mock_data.is_valid = true;
        
        ESP_LOGI(TAG, "返回模拟天气数据: %s, %.1f°C, %s", 
                 mock_data.location.c_str(), mock_data.temperature, mock_data.description.c_str());
        
        callback(mock_data);
        return;
    }
    
    ESP_LOGI(TAG, "使用真实API密钥，请求心知天气数据");
    ESP_LOGI(TAG, "API密钥: %s", api_key_.c_str());

    current_callback_ = callback;
    
    std::string url = BuildApiUrl();
    std::string full_url = "https://" + API_BASE_URL + url;
    ESP_LOGI(TAG, "Fetching weather from: %s", full_url.c_str());

    // 设置HTTP请求头
    http_client_->SetHeader("Host", API_BASE_URL);
    http_client_->SetHeader("User-Agent", "Otto-Robot/1.0");
    
    // 发起HTTP GET请求
    if (!http_client_->Open("GET", full_url)) {
        ESP_LOGE(TAG, "Failed to open HTTP connection");
        WeatherData invalid_data;
        invalid_data.is_valid = false;
        if (current_callback_) {
            current_callback_(invalid_data);
            current_callback_ = nullptr;
        }
        return;
    }

    int status_code = http_client_->GetStatusCode();
    if (status_code == 200) {
        std::string response_body = http_client_->ReadAll();
        OnHttpResponse(status_code, response_body);
    } else {
        ESP_LOGE(TAG, "HTTP request failed with status code: %d", status_code);
        OnHttpResponse(status_code, "");
    }

    http_client_->Close();
}

void WeatherService::SetLocation(double latitude, double longitude) {
    latitude_ = latitude;
    longitude_ = longitude;
    ESP_LOGI(TAG, "Location updated to: %.4f, %.4f", latitude_, longitude_);
}

bool WeatherService::ShouldRefresh() const {
    if (!last_weather_data_.is_valid) {
        return true;
    }
    
    time_t now = time(nullptr);
    return (now - last_weather_data_.update_time) > DATA_VALID_DURATION;
}

std::string WeatherService::BuildApiUrl() const {
    std::ostringstream oss;
    oss << "/v3/weather/now.json?"
        << "key=" << api_key_
        << "&location=beijing"  // 使用城市名称，心知天气API支持中文城市名
        << "&language=zh-Hans"  // 中文描述
        << "&unit=c";           // 摄氏度
    return oss.str();
}

bool WeatherService::ParseWeatherJson(const std::string& json_str, WeatherData& out_data) {
    ESP_LOGI(TAG, "开始解析天气JSON数据");
    ESP_LOGD(TAG, "原始JSON: %s", json_str.c_str());
    
    cJSON* root = cJSON_Parse(json_str.c_str());
    if (!root) {
        ESP_LOGE(TAG, "Failed to parse JSON response");
        return false;
    }

    bool success = false;
    do {
        // 检查响应结果数组
        cJSON* results = cJSON_GetObjectItem(root, "results");
        if (!results || !cJSON_IsArray(results) || cJSON_GetArraySize(results) == 0) {
            ESP_LOGE(TAG, "Missing or empty 'results' array in response");
            break;
        }
        ESP_LOGI(TAG, "Found results array with %d items", cJSON_GetArraySize(results));

        // 获取第一个结果
        cJSON* result = cJSON_GetArrayItem(results, 0);
        if (!result) {
            ESP_LOGE(TAG, "No result data found");
            break;
        }

        // 解析位置信息 - 根据实际JSON结构
        cJSON* location = cJSON_GetObjectItem(result, "location");
        if (location) {
            // 解析城市名称
            cJSON* name = cJSON_GetObjectItem(location, "name");
            if (name && cJSON_IsString(name)) {
                out_data.location = name->valuestring;
                ESP_LOGI(TAG, "解析到位置: %s", out_data.location.c_str());
            }
            
            // 解析国家代码
            cJSON* country = cJSON_GetObjectItem(location, "country");
            if (country && cJSON_IsString(country)) {
                ESP_LOGD(TAG, "国家代码: %s", country->valuestring);
            }
            
            // 解析时区
            cJSON* timezone = cJSON_GetObjectItem(location, "timezone");
            if (timezone && cJSON_IsString(timezone)) {
                ESP_LOGD(TAG, "时区: %s", timezone->valuestring);
            }
        } else {
            ESP_LOGW(TAG, "Location object not found");
        }

        // 解析实时天气数据
        cJSON* now = cJSON_GetObjectItem(result, "now");
        if (!now) {
            ESP_LOGE(TAG, "Missing 'now' object in response");
            break;
        }

        // 解析天气文字描述
        cJSON* text = cJSON_GetObjectItem(now, "text");
        if (text && cJSON_IsString(text)) {
            out_data.text = text->valuestring;
            out_data.description = text->valuestring; // 兼容性
            ESP_LOGI(TAG, "解析到天气描述: %s", out_data.text.c_str());
        } else {
            ESP_LOGW(TAG, "Weather text field missing");
        }

        // 解析天气代码
        cJSON* code = cJSON_GetObjectItem(now, "code");
        if (code && cJSON_IsString(code)) {
            out_data.code = code->valuestring;
            out_data.icon_code = code->valuestring; // 兼容性
            ESP_LOGI(TAG, "解析到天气代码: %s", out_data.code.c_str());
        } else {
            ESP_LOGW(TAG, "Weather code field missing");
        }

        // 解析温度（必需字段）
        cJSON* temperature = cJSON_GetObjectItem(now, "temperature");
        if (temperature && cJSON_IsString(temperature)) {
            try {
                out_data.temperature = std::stof(temperature->valuestring);
                ESP_LOGI(TAG, "解析到温度: %.1f°C", out_data.temperature);
            } catch (const std::exception& e) {
                ESP_LOGE(TAG, "Temperature parsing error: %s", e.what());
                out_data.temperature = 0.0f;
            }
        } else {
            ESP_LOGE(TAG, "Temperature field missing or invalid");
            break; // 温度是必需字段，缺失则解析失败
        }

        // 解析更新时间
        cJSON* last_update = cJSON_GetObjectItem(result, "last_update");
        if (last_update && cJSON_IsString(last_update)) {
            ESP_LOGD(TAG, "API更新时间: %s", last_update->valuestring);
        }

        // 设置默认值给不存在的字段
        out_data.humidity = 0;      // 湿度数据在当前API响应中不存在
        out_data.pressure = 0;      // 气压数据在当前API响应中不存在
        out_data.wind_speed = 0.0f; // 风速数据在当前API响应中不存在
        out_data.wind_direction = ""; // 风向数据在当前API响应中不存在
        out_data.wind_scale = "";   // 风力等级在当前API响应中不存在
        out_data.visibility = 0;    // 能见度在当前API响应中不存在
        out_data.cloud = 0;         // 云量在当前API响应中不存在
        out_data.dew = 0;           // 露点温度在当前API响应中不存在

        // 设置更新时间和有效标志
        out_data.update_time = time(nullptr);
        out_data.is_valid = true;
        success = true;

        ESP_LOGI(TAG, "天气数据解析成功: %s, %.1f°C, %s", 
                 out_data.location.c_str(), out_data.temperature, out_data.description.c_str());

    } while (false);

    cJSON_Delete(root);
    
    if (!success) {
        ESP_LOGE(TAG, "Weather JSON parsing failed");
    }
    
    return success;
}

std::string WeatherService::GetWeatherIcon(const std::string& icon_code) {
    // 心知天气图标代码映射到简单的ASCII字符，确保所有字体都能显示
    if (icon_code == "0" || icon_code == "1") return "O";       // 晴天 - 用O代表太阳
    if (icon_code == "4" || icon_code == "5" || icon_code == "6" || icon_code == "7") return "o";  // 多云 - 用小o代表部分云
    if (icon_code == "8" || icon_code == "9") return "=";       // 阴天 - 用=代表云层
    if (icon_code == "10" || icon_code == "11" || icon_code == "12") return "^";  // 阵雨 - 用^代表雨滴
    if (icon_code == "13" || icon_code == "14" || icon_code == "15" || icon_code == "16" || icon_code == "17" || icon_code == "18") return "|";  // 雨天 - 用|代表雨
    if (icon_code == "19" || icon_code == "20" || icon_code == "21" || icon_code == "22" || icon_code == "23") return "*";  // 雪天 - 用*代表雪花
    if (icon_code == "24" || icon_code == "25") return "!";     // 雷阵雨 - 用!代表闪电
    if (icon_code == "26" || icon_code == "27" || icon_code == "28") return "~";  // 雾天 - 用~代表雾
    if (icon_code == "29" || icon_code == "30") return ">";     // 风天 - 用>代表风向
    if (icon_code == "31" || icon_code == "32" || icon_code == "33" || icon_code == "34" || icon_code == "35") return "#";  // 沙尘暴 - 用#代表沙尘
    if (icon_code == "36" || icon_code == "37" || icon_code == "38") return "+";  // 雨夹雪 - 用+代表混合
    
    return "O"; // 默认图标 - 晴天
}

void WeatherService::OnHttpResponse(int response_code, const std::string& response_body) {
    ESP_LOGI(TAG, "HTTP response received: %d", response_code);
    ESP_LOGI(TAG, "Response body length: %d bytes", response_body.length());
    
    WeatherData weather_data;
    
    if (response_code == 200) {
        ESP_LOGI(TAG, "收到成功响应，开始解析天气数据");
        ESP_LOGD(TAG, "完整响应内容: %s", response_body.c_str());
        
        if (ParseWeatherJson(response_body, weather_data)) {
            last_weather_data_ = weather_data;
            ESP_LOGI(TAG, "天气数据更新成功！位置: %s, 温度: %.1f°C, 天气: %s", 
                     weather_data.location.c_str(), 
                     weather_data.temperature, 
                     weather_data.description.c_str());
        } else {
            ESP_LOGE(TAG, "Failed to parse weather data");
            ESP_LOGE(TAG, "原始响应数据: %s", response_body.c_str());
            weather_data.is_valid = false;
        }
    } else {
        ESP_LOGE(TAG, "HTTP request failed with code: %d", response_code);
        ESP_LOGE(TAG, "Response body: %s", response_body.c_str());
        
        // 特殊处理403错误
        if (response_code == 403) {
            ESP_LOGE(TAG, "HTTP 403 - API访问被拒绝，可能的原因：");
            ESP_LOGE(TAG, "1. API密钥无效或已过期");
            ESP_LOGE(TAG, "2. API访问配额已用完"); 
            ESP_LOGE(TAG, "3. 当前API密钥: %s", api_key_.c_str());
            if (api_key_ == "PwCTSQ_eZAtHfnMld") {
                ESP_LOGE(TAG, "   ↑ 这是示例密钥，请替换为真实的心知天气API密钥");
                ESP_LOGE(TAG, "   获取方法：访问 https://seniverse.com/ 注册并创建应用");
            }
        }
        
        weather_data.is_valid = false;
    }

    // 调用回调函数
    if (current_callback_) {
        current_callback_(weather_data);
        current_callback_ = nullptr;
    }
}

// WeatherManager 实现
WeatherManager& WeatherManager::GetInstance() {
    static WeatherManager instance;
    return instance;
}

void WeatherManager::Initialize(const std::string& api_key, double latitude, double longitude) {
    weather_service_ = std::make_unique<WeatherService>(api_key, latitude, longitude);
    ESP_LOGI(TAG, "WeatherManager initialized");
}

WeatherService* WeatherManager::GetWeatherService() {
    return weather_service_.get();
} 