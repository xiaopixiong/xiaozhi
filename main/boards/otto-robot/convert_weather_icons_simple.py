#!/usr/bin/env python3
"""
简化版天气图标转换脚本
使用PIL/Pillow处理图片，不依赖pypng
将C:\\project\\otto\\black路径下的天气图片转换为LVGL可用的C数组格式

使用方法：
1. 确保图片文件按照指定命名规则存放在C:\\project\\otto\\black目录
2. 运行脚本: python convert_weather_icons_simple.py
3. 生成的C文件和头文件会保存在当前目录
"""

import os
import sys
from PIL import Image
import struct

# 图片路径配置
SOURCE_DIR = r"C:\project\otto\black"  # 源图片目录
OUTPUT_DIR = "./weather_images"        # 输出C文件目录

# 天气图标文件映射
WEATHER_ICONS = {
    # 图片文件名: C变量名
    "sunny.png": "weather_sunny",
    "clear_night.png": "weather_clear_night", 
    "partly_cloudy.png": "weather_partly_cloudy",
    "cloudy.png": "weather_cloudy",
    "shower.png": "weather_shower",
    "rain.png": "weather_rain",
    "thunderstorm.png": "weather_thunderstorm",
    "snow.png": "weather_snow",
    "sleet.png": "weather_sleet",
    "fog.png": "weather_fog",
    "wind.png": "weather_wind",
    "dust.png": "weather_dust",
    "unknown.png": "weather_unknown",
}

def convert_image_to_c_array(image_path, var_name, target_size=(48, 48)):
    """将图片转换为C数组格式"""
    try:
        # 打开图片
        with Image.open(image_path) as img:
            print(f"处理图片: {image_path}")
            print(f"原始尺寸: {img.size}, 格式: {img.format}")
            
            # 调整尺寸
            if img.size != target_size:
                img = img.resize(target_size, Image.Resampling.LANCZOS)
                print(f"调整尺寸到: {target_size}")
            
            # 转换为RGBA格式
            if img.mode != 'RGBA':
                img = img.convert('RGBA')
                print(f"转换格式: {img.mode}")
            
            # 转换为RGB565格式的数据
            rgb565_data = []
            width, height = img.size
            
            for y in range(height):
                for x in range(width):
                    r, g, b, a = img.getpixel((x, y))
                    
                    # 处理透明度：如果alpha < 128，视为透明（黑色）
                    if a < 128:
                        r, g, b = 0, 0, 0
                    
                    # 转换为RGB565
                    r565 = (r >> 3) & 0x1F
                    g565 = (g >> 2) & 0x3F  
                    b565 = (b >> 3) & 0x1F
                    
                    # 组合成16位RGB565值
                    rgb565 = (r565 << 11) | (g565 << 5) | b565
                    
                    # 转换为小端字节序
                    rgb565_data.append(rgb565 & 0xFF)         # 低字节
                    rgb565_data.append((rgb565 >> 8) & 0xFF)  # 高字节
            
            return {
                'width': width,
                'height': height,
                'data': rgb565_data,
                'var_name': var_name,
                'data_size': len(rgb565_data)
            }
            
    except Exception as e:
        print(f"❌ 处理图片失败: {image_path}")
        print(f"错误: {e}")
        return None

def generate_c_file(icon_data, output_path):
    """生成C文件"""
    try:
        with open(output_path, 'w', encoding='utf-8') as f:
            f.write(f"""/*
 * 天气图标: {icon_data['var_name']}
 * 尺寸: {icon_data['width']}x{icon_data['height']}
 * 格式: RGB565
 * 数据大小: {icon_data['data_size']} bytes
 */

#if defined(LV_LVGL_H_INCLUDE_SIMPLE)
#include "lvgl.h"
#elif defined(LV_BUILD_TEST)
#include "../lvgl.h"
#else
#include "lvgl/lvgl.h"
#endif

#ifndef LV_ATTRIBUTE_MEM_ALIGN
#define LV_ATTRIBUTE_MEM_ALIGN
#endif

#ifndef LV_ATTRIBUTE_LARGE_CONST
#define LV_ATTRIBUTE_LARGE_CONST
#endif

// 图片数据数组
static const LV_ATTRIBUTE_MEM_ALIGN LV_ATTRIBUTE_LARGE_CONST uint8_t {icon_data['var_name']}_map[] = {{
""")
            
            # 写入图片数据，每行16个字节
            data = icon_data['data']
            for i in range(0, len(data), 16):
                line_data = data[i:i+16]
                hex_values = [f"0x{b:02X}" for b in line_data]
                f.write(f"    {', '.join(hex_values)},\n")
            
            # 使用正确的LVGL图片格式
            f.write(f"""
}};

// LVGL图片描述符
const lv_img_dsc_t {icon_data['var_name']} = {{
    .header.magic = LV_IMAGE_HEADER_MAGIC,
    .header.cf = LV_COLOR_FORMAT_RGB565,
    .header.flags = 0,
    .header.w = {icon_data['width']},
    .header.h = {icon_data['height']},
    .header.stride = {icon_data['width'] * 2},
    .data_size = {icon_data['data_size']},
    .data = {icon_data['var_name']}_map,
}};
""")
        
        print(f"✅ 生成C文件: {output_path}")
        return True
        
    except Exception as e:
        print(f"❌ 生成C文件失败: {output_path}")
        print(f"错误: {e}")
        return False

def generate_header_file(var_names, output_path):
    """生成头文件"""
    try:
        with open(output_path, 'w', encoding='utf-8') as f:
            f.write("""/*
 * 天气图标声明文件
 * 由convert_weather_icons_simple.py自动生成
 */

#pragma once

#include <lvgl.h>

// 天气图标声明
""")
            
            for var_name in var_names:
                f.write(f"LV_IMAGE_DECLARE({var_name});\n")
            
            f.write(f"""
// 根据天气代码获取对应图标
const lv_img_dsc_t* GetWeatherIconImage(const char* icon_code, bool is_night = false);
""")
        
        print(f"✅ 生成头文件: {output_path}")
        return True
        
    except Exception as e:
        print(f"❌ 生成头文件失败: {output_path}")
        print(f"错误: {e}")
        return False

def main():
    """主函数"""
    print("🌤️  天气图标转换工具 (简化版)")
    print("=" * 50)
    
    # 检查源目录
    if not os.path.exists(SOURCE_DIR):
        print(f"❌ 源目录不存在: {SOURCE_DIR}")
        print("请确保图片文件存放在正确的目录中")
        return False
    
    # 创建输出目录
    if not os.path.exists(OUTPUT_DIR):
        os.makedirs(OUTPUT_DIR)
        print(f"📁 创建输出目录: {OUTPUT_DIR}")
    
    # 处理所有图片
    successful_conversions = []
    failed_conversions = []
    
    for filename, var_name in WEATHER_ICONS.items():
        source_path = os.path.join(SOURCE_DIR, filename)
        
        if not os.path.exists(source_path):
            print(f"⚠️  图片文件不存在: {filename}")
            failed_conversions.append(filename)
            continue
        
        # 转换图片
        icon_data = convert_image_to_c_array(source_path, var_name)
        
        if icon_data:
            # 生成C文件
            output_path = os.path.join(OUTPUT_DIR, f"{var_name}.c")
            if generate_c_file(icon_data, output_path):
                successful_conversions.append(var_name)
            else:
                failed_conversions.append(filename)
        else:
            failed_conversions.append(filename)
    
    # 生成头文件
    if successful_conversions:
        header_path = os.path.join(OUTPUT_DIR, "weather_icons_generated.h")
        generate_header_file(successful_conversions, header_path)
        
        # 生成映射函数的C文件
        mapping_path = os.path.join(OUTPUT_DIR, "weather_icons_mapping.c")
        generate_mapping_file(successful_conversions, mapping_path)
    
    # 打印结果
    print("\n" + "=" * 50)
    print("📊 转换结果:")
    print(f"✅ 成功转换: {len(successful_conversions)} 个图标")
    print(f"❌ 转换失败: {len(failed_conversions)} 个图标")
    
    if successful_conversions:
        print("\n✅ 成功转换的图标:")
        for var_name in successful_conversions:
            print(f"  - {var_name}")
    
    if failed_conversions:
        print("\n❌ 失败的图标:")
        for filename in failed_conversions:
            print(f"  - {filename}")
    
    if successful_conversions:
        print(f"\n📁 输出文件位置: {OUTPUT_DIR}")
        print("\n🚀 接下来的步骤:")
        print("1. 将生成的C文件添加到CMakeLists.txt中")
        print("2. 在代码中包含weather_icons_generated.h")
        print("3. 使用GetWeatherIconImage()函数获取图标")
        
        return True
    else:
        print("\n❌ 没有成功转换任何图标")
        return False

def generate_mapping_file(var_names, output_path):
    """生成图标映射函数的C文件"""
    try:
        with open(output_path, 'w', encoding='utf-8') as f:
            f.write("""/*
 * 天气图标映射函数
 * 由convert_weather_icons_simple.py自动生成
 */

#include "weather_icons_generated.h"
#include <string.h>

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
""")
        
        print(f"✅ 生成映射文件: {output_path}")
        return True
        
    except Exception as e:
        print(f"❌ 生成映射文件失败: {output_path}")
        print(f"错误: {e}")
        return False

if __name__ == "__main__":
    success = main()
    if success:
        print("\n✅ 转换完成！")
    else:
        print("\n❌ 转换失败！")
    
    input("\n按Enter键退出...") 