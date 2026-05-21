# 智慧停车后台管理系统

这是一个 C++ 控制台版停车管理系统，适合作为课程设计或 GitHub 作品集项目展示。项目在原有管理员、入场、出场、VIP 和财务流水功能基础上，补充了构建脚本、自动化测试、数据持久化和更完整的使用说明。

## 功能特性

- 管理员注册与登录
- 车辆入场登记、重复车牌拦截
- 车辆离场结算，按停车时长计费
- VIP 充值、折扣扣费和余额记录
- 车位占用、等待区排队、VIP 优先调度
- 月度订单统计和收入汇总
- VIP 与订单 CSV 数据持久化
- `assert` 自动化测试覆盖核心业务逻辑

## 项目结构

```text
.
├── include/parking.h          # 停车系统核心接口
├── src/parking.cpp            # 业务逻辑实现
├── src/main.cpp               # 控制台菜单
├── tests/test_parking.cpp     # 自动化测试
├── data/.gitkeep              # 运行时数据目录
├── CMakeLists.txt             # CMake 构建配置
└── build.ps1                  # Windows g++ 快速构建脚本
```

原始 `.cpp.txt/.h.txt` 文件保留在仓库根目录，作为早期版本参考。

## 快速开始

### Windows PowerShell

```powershell
./build.ps1
./build/parking_tests.exe
./build/parking_app.exe
```

### 手动使用 g++

```powershell
g++ -std=c++17 -I include src/parking.cpp src/main.cpp -o build/parking_app.exe
g++ -std=c++17 -I include src/parking.cpp tests/test_parking.cpp -o build/parking_tests.exe
```

### 使用 CMake

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build
```

## 计费规则

当前演示规则为每 10 秒计费一次，每次 2 元；VIP 车辆享受 5 折。这个时间粒度便于课堂演示和测试，正式场景可以在 `include/parking.h` 中调整常量。

## 数据文件

程序会在 `data/` 目录下保存运行数据：

- `data/vips.csv`: VIP 车辆和余额
- `data/records.csv`: 离场订单记录

这两个 CSV 属于本地运行数据，默认不提交到 Git。
