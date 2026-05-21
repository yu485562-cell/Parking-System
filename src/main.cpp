#include "parking.h"

#include <filesystem>
#include <iomanip>
#include <iostream>
#include <limits>

using parking::CarInStatus;
using parking::CarOutStatus;
using parking::ParkingSystem;
using parking::User;

namespace {

constexpr const char* kVipPath = "data/vips.csv";
constexpr const char* kRecordPath = "data/records.csv";

void clearBadInput() {
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

int readInt(const std::string& prompt) {
    int value{};
    while (true) {
        std::cout << prompt;
        if (std::cin >> value) {
            clearBadInput();
            return value;
        }
        std::cout << "输入格式不正确，请输入数字。\n";
        clearBadInput();
    }
}

double readDouble(const std::string& prompt) {
    double value{};
    while (true) {
        std::cout << prompt;
        if (std::cin >> value) {
            clearBadInput();
            return value;
        }
        std::cout << "输入格式不正确，请输入金额数字。\n";
        clearBadInput();
    }
}

std::string readText(const std::string& prompt) {
    std::string value;
    do {
        std::cout << prompt;
        std::getline(std::cin, value);
    } while (value.empty());
    return value;
}

void pause() {
    std::cout << "\n按回车键返回菜单...";
    std::string ignored;
    std::getline(std::cin, ignored);
}

void showMenu(bool loggedIn) {
    std::cout << "\n========================================\n";
    std::cout << "      智慧停车后台管理系统 v2.0\n";
    std::cout << "========================================\n";
    std::cout << " 1. 管理员注册        2. 管理员登录\n";
    std::cout << " 3. 车辆入场登记      4. 车辆离场结算\n";
    std::cout << " 5. 车位状态总览      6. VIP 充值管理\n";
    std::cout << " 7. 月度财务报表      8. 查询车辆\n";
    std::cout << " 9. VIP 列表          0. 保存并退出\n";
    std::cout << "----------------------------------------\n";
    std::cout << "当前状态: " << (loggedIn ? "已登录" : "未登录") << "\n";
}

void showSeats(const ParkingSystem& ps) {
    std::cout << "\n=== 停车场状态 ===\n";
    std::cout << "总车位: " << ps.totalSpaces()
              << " | 已占用: " << ps.usedSpaces()
              << " | 空闲: " << ps.freeSpaces() << "\n";

    const auto occupied = ps.occupiedSeats();
    if (occupied.empty()) {
        std::cout << "当前没有车辆停放。\n";
    } else {
        for (const auto& seat : occupied) {
            std::cout << "车位 " << seat.seatId
                      << " | 车牌 " << seat.carId
                      << " | 车主 " << seat.user.name
                      << " | 入场 " << parking::formatTime(seat.inTime) << "\n";
        }
    }

    const auto waiting = ps.waitingCars();
    std::cout << "\n等待区车辆: " << waiting.size() << "\n";
    for (std::size_t i = 0; i < waiting.size(); ++i) {
        std::cout << i + 1 << ". " << waiting[i].carId
                  << " | 车主 " << waiting[i].user.name << "\n";
    }
}

void saveData(const ParkingSystem& ps) {
    std::filesystem::create_directories("data");
    ps.saveVipCars(kVipPath);
    ps.saveRecords(kRecordPath);
}

} // namespace

int main() {
    ParkingSystem ps;
    std::filesystem::create_directories("data");
    ps.loadVipCars(kVipPath);
    ps.loadRecords(kRecordPath);

    bool loggedIn = false;
    while (true) {
        showMenu(loggedIn);
        int choice = readInt("请选择操作: ");

        switch (choice) {
        case 1: {
            auto id = static_cast<unsigned long long>(readInt("输入管理员 ID: "));
            auto password = static_cast<unsigned long long>(readInt("输入密码: "));
            std::string name = readText("输入姓名: ");
            std::cout << (ps.registerManager(id, password, name)
                              ? "注册成功。\n"
                              : "注册失败：ID 重复或信息不完整。\n");
            pause();
            break;
        }
        case 2: {
            auto id = static_cast<unsigned long long>(readInt("管理员 ID: "));
            auto password = static_cast<unsigned long long>(readInt("密码: "));
            loggedIn = ps.loginManager(id, password);
            std::cout << (loggedIn ? "登录成功。\n" : "账号或密码错误。\n");
            pause();
            break;
        }
        case 3: {
            std::string carId = readText("车牌号: ");
            User user;
            user.name = readText("车主姓名: ");
            user.phone = readText("手机号: ");
            user.idCard = readText("身份证号: ");
            auto result = ps.carIn(carId, user);
            std::cout << parking::statusText(result.status);
            if (result.status == CarInStatus::Parked) {
                std::cout << "，车位: " << result.seatId;
            } else if (result.status == CarInStatus::Waiting) {
                std::cout << "，等待序号: " << result.waitingPosition;
            }
            std::cout << "\n";
            pause();
            break;
        }
        case 4: {
            if (!loggedIn) {
                std::cout << "权限不足，请先登录管理员账号。\n";
                pause();
                break;
            }
            std::string carId = readText("离场车牌号: ");
            auto result = ps.carOut(carId);
            if (result.status == CarOutStatus::NotFound) {
                std::cout << "未找到该车辆。\n";
            } else {
                std::cout << std::fixed << std::setprecision(2);
                std::cout << "离场成功，释放车位 " << result.releasedSeatId
                          << "，应收 " << result.fee << " 元。\n";
                if (result.vip) {
                    std::cout << "VIP 已自动扣费，当前余额 "
                              << result.vipBalance << " 元。\n";
                }
                if (!result.dispatchedCarId.empty()) {
                    std::cout << "等待区车辆 " << result.dispatchedCarId
                              << " 已自动入场。\n";
                }
            }
            saveData(ps);
            pause();
            break;
        }
        case 5:
            showSeats(ps);
            pause();
            break;
        case 6: {
            std::string carId = readText("VIP 车牌号: ");
            double money = readDouble("充值金额: ");
            std::cout << (ps.addVipCar(carId, money) ? "VIP 信息已更新。\n" : "充值失败。\n");
            saveData(ps);
            pause();
            break;
        }
        case 7: {
            if (!loggedIn) {
                std::cout << "权限不足，请先登录管理员账号。\n";
                pause();
                break;
            }
            int month = readInt("查询月份(1-12): ");
            auto summary = ps.monthlySummary(month);
            std::cout << month << " 月订单数: " << summary.count
                      << "，收入合计: " << std::fixed << std::setprecision(2)
                      << summary.total << " 元。\n";
            for (const auto& record : ps.records()) {
                std::tm local = *std::localtime(&record.payTime);
                if (local.tm_mon + 1 == month) {
                    std::cout << "订单 " << record.orderNo
                              << " | " << record.carId
                              << " | 车位 " << record.seatId
                              << " | " << record.money << " 元"
                              << " | " << parking::formatTime(record.payTime) << "\n";
                }
            }
            pause();
            break;
        }
        case 8: {
            std::string carId = readText("查询车牌号: ");
            if (const auto* seat = ps.findCar(carId)) {
                std::cout << "车辆在场，车位 " << seat->seatId
                          << "，车主 " << seat->user.name
                          << "，入场 " << parking::formatTime(seat->inTime) << "\n";
            } else {
                std::cout << "场内未找到该车辆。\n";
            }
            pause();
            break;
        }
        case 9:
            std::cout << "\n=== VIP 列表 ===\n";
            for (const auto& vip : ps.vipCars()) {
                std::cout << vip.carId << " | 余额 "
                          << std::fixed << std::setprecision(2)
                          << vip.balance << " 元\n";
            }
            pause();
            break;
        case 0:
            saveData(ps);
            std::cout << "数据已保存，欢迎下次使用。\n";
            return 0;
        default:
            std::cout << "无效选项，请重新选择。\n";
            pause();
            break;
        }
    }
}
