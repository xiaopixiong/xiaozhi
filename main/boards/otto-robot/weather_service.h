#pragma once

#include <string>
#include <functional>
#include <memory>
#include <esp_timer.h>
#include <cJSON.h>

#include "board.h"
#include "http.h"

/**
 * @brief 天气数据结构体
 */
struct WeatherData {
    std::string location;           ///< 位置名称
    float temperature;              ///< 温度 (摄氏度)
    int humidity;                   ///< 湿度 (%)
    int pressure;                   ///< 气压 (hPa)
    std::string description;        ///< 天气描述
    std::string text;               ///< 天气文字描述
    std::string code;               ///< 天气代码
    std::string icon_code;          ///< 天气图标代码（兼容性）
    float wind_speed;               ///< 风速 (km/h)
    std::string wind_direction;     ///< 风向
    std::string wind_scale;         ///< 风力等级
    int visibility;                 ///< 能见度 (km)
    int cloud;                      ///< 云量 (%)
    int dew;                        ///< 露点温度 (摄氏度)
    long update_time;               ///< 更新时间戳
    bool is_valid;                  ///< 数据是否有效
    
    WeatherData() : temperature(0), humidity(0), pressure(0), 
                   wind_speed(0), visibility(0), cloud(0), dew(0),
                   update_time(0), is_valid(false) {}
};

/**
 * @brief 天气服务类，负责从心知天气API获取真实天气数据
 */
class WeatherService {
public:
    /**
     * @brief 天气数据回调函数类型
     * @param data 天气数据，如果获取失败则is_valid为false
     */
    using WeatherCallback = std::function<void(const WeatherData& data)>;

    /**
     * @brief 构造函数
     * @param api_key 心知天气API密钥
     * @param latitude 纬度
     * @param longitude 经度
     */
    WeatherService(const std::string& api_key, double latitude, double longitude);
    
    /**
     * @brief 析构函数
     */
    ~WeatherService();

    /**
     * @brief 异步获取天气数据
     * @param callback 获取完成后的回调函数
     */
    void FetchWeatherAsync(WeatherCallback callback);

    /**
     * @brief 设置位置坐标
     * @param latitude 纬度
     * @param longitude 经度
     */
    void SetLocation(double latitude, double longitude);

    /**
     * @brief 获取最后一次获取的天气数据
     * @return 最后一次的天气数据
     */
    const WeatherData& GetLastWeatherData() const { return last_weather_data_; }

    /**
     * @brief 检查数据是否需要刷新（超过30分钟）
     * @return true如果需要刷新
     */
    bool ShouldRefresh() const;

    /**
     * @brief 天气图标代码转换为Unicode图标
     * @param icon_code 心知天气图标代码
     * @return Unicode天气图标
     */
    std::string GetWeatherIcon(const std::string& icon_code);

private:
    /**
     * @brief 构建天气API URL
     * @return API请求URL
     */
    std::string BuildApiUrl() const;

    /**
     * @brief 解析JSON响应数据
     * @param json_str JSON字符串
     * @param out_data 输出的天气数据
     * @return true解析成功，false解析失败
     */
    bool ParseWeatherJson(const std::string& json_str, WeatherData& out_data);

    /**
     * @brief HTTP请求完成回调
     * @param response_code HTTP响应码
     * @param response_body 响应内容
     */
    void OnHttpResponse(int response_code, const std::string& response_body);

    /**
     * @brief 确保HTTP客户端已创建
     * @return true如果成功创建或已存在，false如果创建失败
     */
    bool EnsureHttpClient();

    std::string api_key_;               ///< API密钥
    double latitude_;                   ///< 纬度
    double longitude_;                  ///< 经度
    WeatherData last_weather_data_;     ///< 最后一次获取的天气数据
    WeatherCallback current_callback_;  ///< 当前的回调函数
    std::unique_ptr<Http> http_client_; ///< HTTP客户端

    static const std::string API_BASE_URL; ///< API基础URL
    static const int DATA_VALID_DURATION;  ///< 数据有效期（秒）
};

/**
 * @brief 天气服务单例管理器
 */
class WeatherManager {
public:
    /**
     * @brief 获取天气管理器实例
     */
    static WeatherManager& GetInstance();

    /**
     * @brief 初始化天气服务
     * @param api_key 心知天气API密钥
     * @param latitude 纬度（默认北京）
     * @param longitude 经度（默认北京）
     */
    void Initialize(const std::string& api_key, double latitude = 39.9042, double longitude = 116.4074);

    /**
     * @brief 获取天气服务实例
     * @return 天气服务指针，如果未初始化则返回nullptr
     */
    WeatherService* GetWeatherService();

    /**
     * @brief 检查是否已初始化
     */
    bool IsInitialized() const { return weather_service_ != nullptr; }

private:
    WeatherManager() = default;
    ~WeatherManager() = default;
    WeatherManager(const WeatherManager&) = delete;
    WeatherManager& operator=(const WeatherManager&) = delete;

    std::unique_ptr<WeatherService> weather_service_;
}; 