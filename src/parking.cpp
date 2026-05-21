#include "parking.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace parking {

namespace {

bool validPlate(const std::string& carId) {
    return !carId.empty() && carId.size() < 20;
}

std::vector<std::string> splitCsvLine(const std::string& line) {
    std::vector<std::string> parts;
    std::stringstream ss(line);
    std::string item;
    while (std::getline(ss, item, ',')) {
        parts.push_back(item);
    }
    return parts;
}

} // namespace

ParkingSystem::ParkingSystem(int levels, int rows, int cols, int waitLimit)
    : waitLimit_(std::max(0, waitLimit)) {
    levels = std::max(1, levels);
    rows = std::max(1, rows);
    cols = std::max(1, cols);

    seats_.resize(levels);
    for (int l = 0; l < levels; ++l) {
        seats_[l].resize(rows);
        for (int r = 0; r < rows; ++r) {
            seats_[l][r].resize(cols);
            for (int c = 0; c < cols; ++c) {
                CarSeat& seat = seats_[l][r][c];
                seat.seatId = std::to_string(l + 1) + "-" +
                              std::to_string(r + 1) + "-" +
                              std::to_string(c + 1);
            }
        }
    }
}

bool ParkingSystem::registerManager(unsigned long long id,
                                    unsigned long long password,
                                    const std::string& name) {
    if (id == 0 || password == 0 || name.empty()) {
        return false;
    }
    auto exists = std::any_of(managers_.begin(), managers_.end(), [id](const Manager& manager) {
        return manager.id == id;
    });
    if (exists) {
        return false;
    }
    managers_.push_back({id, password, name});
    return true;
}

bool ParkingSystem::loginManager(unsigned long long id, unsigned long long password) const {
    return std::any_of(managers_.begin(), managers_.end(), [id, password](const Manager& manager) {
        return manager.id == id && manager.password == password;
    });
}

CarInResult ParkingSystem::carIn(const std::string& carId, const User& user, std::time_t inTime) {
    if (!validPlate(carId)) {
        return {CarInStatus::InvalidPlate, "", 0};
    }
    if (plateExists(carId)) {
        return {CarInStatus::Duplicate, "", 0};
    }

    for (auto& level : seats_) {
        for (auto& row : level) {
            for (auto& seat : row) {
                if (!seat.used) {
                    seat.used = true;
                    seat.carId = carId;
                    seat.user = user;
                    seat.inTime = inTime;
                    return {CarInStatus::Parked, seat.seatId, 0};
                }
            }
        }
    }

    if (static_cast<int>(waitArea_.size()) >= waitLimit_) {
        return {CarInStatus::WaitAreaFull, "", 0};
    }

    CarSeat waiting;
    waiting.used = true;
    waiting.carId = carId;
    waiting.user = user;
    waiting.inTime = inTime;
    waiting.seatId = "WAIT-" + std::to_string(waitArea_.size() + 1);
    waitArea_.push_back(waiting);
    return {CarInStatus::Waiting, "", static_cast<int>(waitArea_.size())};
}

CarOutResult ParkingSystem::carOut(const std::string& carId, std::time_t outTime) {
    CarSeat* target = findCarMutable(carId);
    if (target == nullptr) {
        return {};
    }

    const bool vip = isVip(carId);
    const double fee = calculateFee(target->inTime, outTime, vip);
    double vipBalance = 0.0;
    if (VipCar* vipCar = findVipMutable(carId)) {
        vipCar->balance -= fee;
        vipBalance = vipCar->balance;
    }

    const std::string releasedSeatId = target->seatId;
    records_.push_back({nextOrderNo_++, outTime, carId, releasedSeatId, fee, vip});

    target->used = false;
    target->carId.clear();
    target->user = {};
    target->inTime = 0;

    std::string dispatchedCarId;
    dispatchWaitingCar(*target, outTime, dispatchedCarId);

    return {CarOutStatus::Success, fee, vip, vipBalance, releasedSeatId, dispatchedCarId};
}

bool ParkingSystem::addVipCar(const std::string& carId, double money) {
    if (!validPlate(carId) || money <= 0.0) {
        return false;
    }
    if (VipCar* vipCar = findVipMutable(carId)) {
        vipCar->balance += money;
        return true;
    }
    vipCars_.push_back({carId, money});
    return true;
}

bool ParkingSystem::isVip(const std::string& carId) const {
    return findVip(carId) != nullptr;
}

const VipCar* ParkingSystem::findVip(const std::string& carId) const {
    auto it = std::find_if(vipCars_.begin(), vipCars_.end(), [&carId](const VipCar& vip) {
        return vip.carId == carId;
    });
    return it == vipCars_.end() ? nullptr : &*it;
}

const CarSeat* ParkingSystem::findCar(const std::string& carId) const {
    for (const auto& level : seats_) {
        for (const auto& row : level) {
            for (const auto& seat : row) {
                if (seat.used && seat.carId == carId) {
                    return &seat;
                }
            }
        }
    }
    return nullptr;
}

std::vector<CarSeat> ParkingSystem::waitingCars() const {
    return waitArea_;
}

std::vector<CarSeat> ParkingSystem::occupiedSeats() const {
    std::vector<CarSeat> result;
    for (const auto& level : seats_) {
        for (const auto& row : level) {
            for (const auto& seat : row) {
                if (seat.used) {
                    result.push_back(seat);
                }
            }
        }
    }
    return result;
}

int ParkingSystem::totalSpaces() const {
    return levels() * rows() * cols();
}

int ParkingSystem::usedSpaces() const {
    return static_cast<int>(occupiedSeats().size());
}

int ParkingSystem::freeSpaces() const {
    return totalSpaces() - usedSpaces();
}

double ParkingSystem::calculateFee(std::time_t inTime, std::time_t outTime, bool vip) const {
    double seconds = std::max(0.0, std::difftime(outTime, inTime));
    int units = static_cast<int>(seconds / kBillingUnitSeconds) + 1;
    double total = units * kBaseFeePerUnit;
    return vip ? total * kVipDiscount : total;
}

MonthlySummary ParkingSystem::monthlySummary(int month) const {
    MonthlySummary summary;
    if (month < 1 || month > 12) {
        return summary;
    }
    for (const Record& record : records_) {
        std::tm local = *std::localtime(&record.payTime);
        if (local.tm_mon + 1 == month) {
            ++summary.count;
            summary.total += record.money;
        }
    }
    return summary;
}

const std::vector<Record>& ParkingSystem::records() const {
    return records_;
}

const std::vector<VipCar>& ParkingSystem::vipCars() const {
    return vipCars_;
}

int ParkingSystem::levels() const {
    return static_cast<int>(seats_.size());
}

int ParkingSystem::rows() const {
    return seats_.empty() ? 0 : static_cast<int>(seats_[0].size());
}

int ParkingSystem::cols() const {
    return seats_.empty() || seats_[0].empty() ? 0 : static_cast<int>(seats_[0][0].size());
}

bool ParkingSystem::saveVipCars(const std::string& path) const {
    std::ofstream out(path);
    if (!out) {
        return false;
    }
    out << "carId,balance\n";
    for (const VipCar& vip : vipCars_) {
        out << vip.carId << ',' << std::fixed << std::setprecision(2) << vip.balance << '\n';
    }
    return true;
}

bool ParkingSystem::loadVipCars(const std::string& path) {
    std::ifstream in(path);
    if (!in) {
        return true;
    }

    std::string line;
    std::getline(in, line);
    while (std::getline(in, line)) {
        auto parts = splitCsvLine(line);
        if (parts.size() >= 2) {
            try {
                double balance = std::stod(parts[1]);
                if (validPlate(parts[0])) {
                    VipCar* existing = findVipMutable(parts[0]);
                    if (existing) {
                        existing->balance = balance;
                    } else {
                        vipCars_.push_back({parts[0], balance});
                    }
                }
            } catch (...) {
                return false;
            }
        }
    }
    return true;
}

bool ParkingSystem::saveRecords(const std::string& path) const {
    std::ofstream out(path);
    if (!out) {
        return false;
    }
    out << "orderNo,payTime,carId,seatId,money,vip\n";
    for (const Record& record : records_) {
        out << record.orderNo << ','
            << record.payTime << ','
            << record.carId << ','
            << record.seatId << ','
            << std::fixed << std::setprecision(2) << record.money << ','
            << (record.vip ? 1 : 0) << '\n';
    }
    return true;
}

bool ParkingSystem::loadRecords(const std::string& path) {
    std::ifstream in(path);
    if (!in) {
        return true;
    }

    std::string line;
    std::getline(in, line);
    while (std::getline(in, line)) {
        auto parts = splitCsvLine(line);
        if (parts.size() >= 6) {
            try {
                Record record;
                record.orderNo = std::stoull(parts[0]);
                record.payTime = static_cast<std::time_t>(std::stoll(parts[1]));
                record.carId = parts[2];
                record.seatId = parts[3];
                record.money = std::stod(parts[4]);
                record.vip = parts[5] == "1";
                records_.push_back(record);
                nextOrderNo_ = std::max(nextOrderNo_, record.orderNo + 1);
            } catch (...) {
                return false;
            }
        }
    }
    return true;
}

bool ParkingSystem::plateExists(const std::string& carId) const {
    if (findCar(carId) != nullptr) {
        return true;
    }
    return std::any_of(waitArea_.begin(), waitArea_.end(), [&carId](const CarSeat& seat) {
        return seat.carId == carId;
    });
}

CarSeat* ParkingSystem::findCarMutable(const std::string& carId) {
    for (auto& level : seats_) {
        for (auto& row : level) {
            for (auto& seat : row) {
                if (seat.used && seat.carId == carId) {
                    return &seat;
                }
            }
        }
    }
    return nullptr;
}

VipCar* ParkingSystem::findVipMutable(const std::string& carId) {
    auto it = std::find_if(vipCars_.begin(), vipCars_.end(), [&carId](const VipCar& vip) {
        return vip.carId == carId;
    });
    return it == vipCars_.end() ? nullptr : &*it;
}

void ParkingSystem::dispatchWaitingCar(CarSeat& target, std::time_t inTime, std::string& dispatchedCarId) {
    if (waitArea_.empty()) {
        return;
    }

    auto selected = waitArea_.begin();
    auto vipIt = std::find_if(waitArea_.begin(), waitArea_.end(), [this](const CarSeat& seat) {
        return isVip(seat.carId);
    });
    if (vipIt != waitArea_.end()) {
        selected = vipIt;
    }

    target.used = true;
    target.carId = selected->carId;
    target.user = selected->user;
    target.inTime = inTime;
    dispatchedCarId = selected->carId;
    waitArea_.erase(selected);
}

std::string statusText(CarInStatus status) {
    switch (status) {
    case CarInStatus::Parked:
        return "入场成功";
    case CarInStatus::Waiting:
        return "车位已满，进入等待区";
    case CarInStatus::Duplicate:
        return "该车辆已在场内或等待区";
    case CarInStatus::WaitAreaFull:
        return "等待区已满";
    case CarInStatus::InvalidPlate:
        return "车牌号无效";
    }
    return "未知状态";
}

std::string statusText(CarOutStatus status) {
    return status == CarOutStatus::Success ? "出场成功" : "未找到该车辆";
}

std::string formatTime(std::time_t value) {
    std::tm local = *std::localtime(&value);
    std::ostringstream out;
    out << std::put_time(&local, "%Y-%m-%d %H:%M:%S");
    return out.str();
}

} // namespace parking
