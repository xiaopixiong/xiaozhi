#!/usr/bin/env python3
"""
天气图标转换脚本
将C:\project\otto\black路径下的天气图片转换为LVGL可用的C数组格式

使用方法：
1. 确保图片文件按照下面的命名规则存放在指定目录
2. 运行脚本: python convert_weather_icons.py
3. 生成的C文件放到main/boards/otto-robot/weather_images/目录下
"""

import os
import sys
import subprocess
from pathlib import Path

# 图片路径配置
SOURCE_DIR = r"C:\project\otto\black"  # 源图片目录
OUTPUT_DIR = "./weather_images"        # 输出C文件目录

# 天气图标文件映射 - 根据您的图片文件名调整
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

def check_lvgl_converter():
    """检查LVGL图片转换工具是否可用"""
    converter_path = "../../../scripts/Image_Converter/lvgl_tools_gui.py"
    if not os.path.exists(converter_path):
        print(f"❌ 找不到LVGL转换工具: {converter_path}")
        print("请确保项目中有Image_Converter工具")
        return False
    return True

def convert_image(source_path, output_path, var_name):
    """转换单个图片为C数组"""
    try:
        # 使用LVGL图片转换工具
        cmd = [
            "python", "../../../scripts/Image_Converter/lvgl_tools_gui.py",
            "--input", str(source_path),
            "--output", str(output_path),
            "--format", "RGB565",  # 适合ESP32的格式
            "--name", var_name
        ]
        
        result = subprocess.run(cmd, capture_output=True, text=True)
        if result.returncode == 0:
            print(f"✅ 转换成功: {var_name}")
            return True
        else:
            print(f"❌ 转换失败: {var_name}")
            print(f"   错误: {result.stderr}")
            return False
    except Exception as e:
        print(f"❌ 转换异常: {var_name} - {e}")
        return False

def main():
    print("🌤️  天气图标转换脚本")
    print("=" * 50)
    
    # 检查源目录
    source_dir = Path(SOURCE_DIR)
    if not source_dir.exists():
        print(f"❌ 源目录不存在: {SOURCE_DIR}")
        print("请确保图片文件存放在正确的路径")
        return
    
    # 检查转换工具
    if not check_lvgl_converter():
        return
    
    # 创建输出目录
    output_dir = Path(OUTPUT_DIR)
    output_dir.mkdir(exist_ok=True)
    
    print(f"📁 源目录: {SOURCE_DIR}")
    print(f"📁 输出目录: {OUTPUT_DIR}")
    print()
    
    # 转换每个图标
    success_count = 0
    total_count = len(WEATHER_ICONS)
    
    for filename, var_name in WEATHER_ICONS.items():
        source_path = source_dir / filename
        output_path = output_dir / f"{var_name}.c"
        
        print(f"🔄 转换: {filename} -> {var_name}")
        
        if not source_path.exists():
            print(f"⚠️  跳过: {filename} (文件不存在)")
            continue
            
        if convert_image(source_path, output_path, var_name):
            success_count += 1
    
    print()
    print("=" * 50)
    print(f"📊 转换完成: {success_count}/{total_count}")
    
    if success_count > 0:
        print()
        print("📝 下一步操作:")
        print("1. 将生成的C文件添加到CMakeLists.txt")
        print("2. 重新编译项目")
        print("3. 天气图标将自动显示")
    
    # 生成CMakeLists.txt条目提示
    print()
    print("💡 CMakeLists.txt添加示例:")
    print("# 在SOURCES列表中添加:")
    for _, var_name in WEATHER_ICONS.items():
        output_path = f"boards/otto-robot/weather_images/{var_name}.c"
        print(f"#     {output_path}")

if __name__ == "__main__":
    main() 