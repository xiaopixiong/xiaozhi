# 主要开发命令（Windows/ESP32 项目）

- 编译项目：
  idf.py build
- 烧录固件：
  idf.py -p COMx flash  # x为串口号
- 打开串口监视器：
  idf.py -p COMx monitor
- 一键编译+烧录+监视：
  idf.py -p COMx flash monitor
- 清理构建：
  idf.py fullclean

## 其他常用命令
- 查看可用串口：
  python -m serial.tools.list_ports
- 进入项目目录：
  cd c:\project\otto\xiaozhi-alarm-main
- 代码搜索：
  grep 关键字 -rn .
- 代码格式化（如有）：
  clang-format -i *.cc *.h

## 说明
- ESP-IDF 环境需提前配置好。
- 推荐使用 VS Code + Espressif 插件开发。
- 详细开发说明见 README.md。