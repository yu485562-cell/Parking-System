#pragma once

#include <ctime>
#include <string>
#include <vector>

namespace parking {

constexpr int kDefaultLevels = 2;
constexpr int kDefaultRows = 3;
constexpr int kDefaultCols = 4;
constexpr int kDefaultWaitLimit = 5;
constexpr double kBaseFeePerUnit = 2.0;
constexpr int kBillingUnitSeconds = 10;
constexpr double kVipDiscount = 0.5;

struct User {
    std::string name;
    std::string idCard;
    std::string phone;
};

struct Manager {
    unsigned long long id{};
    unsigned long long password{};
    std::string name;
};

struct CarSeat {
    std::string seatId;
    bool used{false};
    std::string carId;
    User user;
    std::time_t inTime{};
};

struct VipCar {
    std::string carId;
    double balance{};
};

struct Record {
    unsigned long long orderNo{};
    std::time_t payTime{};
    std::string carId;
    std::string seatId;
    double money{};
    bool vip{};
};

struct MonthlySummary {
    int count{};
    double total{};
};

enum class CarInStatus {
    Parked,
    Waiting,
    Duplicate,
    WaitAreaFull,
    InvalidPlate
};

enum class CarOutStatus {
    Success,
    NotFound
};

struct CarInResult {
    CarInStatus status{CarInStatus::InvalidPlate};
    std::string seatId;
    int waitingPosition{};
};

struct CarOutResult {
    CarOutStatus status{CarOutStatus::NotFound};
    double fee{};
    bool vip{};
    double vipBalance{};
    std::string releasedSeatId;
    std::string dispatchedCarId;
};

class ParkingSystem {
public:
    ParkingSystem(int levels = kDefaultLevels,
                  int rows = kDefaultRows,
                  int cols = kDefaultCols,
                  int waitLimit = kDefaultWaitLimit);

    bool registerManager(unsigned long long id, unsigned long long password, const std::string& name);
    bool loginManager(unsigned long long id, unsigned long long password) const;

    CarInResult carIn(const std::string& carId, const User& user, std::time_t inTime = std::time(nullptr));
    CarOutResult carOut(const std::string& carId, std::time_t outTime = std::time(nullptr));

    bool addVipCar(const std::string& carId, double money);
    bool isVip(const std::string& carId) const;
    const VipCar* findVip(const std::string& carId) const;

    const CarSeat* findCar(const std::string& carId) const;
    std::vector<CarSeat> waitingCars() const;
    std::vector<CarSeat> occupiedSeats() const;
    int totalSpaces() const;
    int usedSpaces() const;
    int freeSpaces() const;

    double calculateFee(std::time_t inTime, std::time_t outTime, bool vip) const;
    MonthlySummary monthlySummary(int month) const;

    const std::vector<Record>& records() const;
    const std::vector<VipCar>& vipCars() const;
    int levels() const;
    int rows() const;
    int cols() const;

    bool saveVipCars(const std::string& path) const;
    bool loadVipCars(const std::string& path);
    bool saveRecords(const std::string& path) const;
    bool loadRecords(const std::string& path);

private:
    std::vector<Manager> managers_;
    std::vector<std::vector<std::vector<CarSeat>>> seats_;
    std::vector<CarSeat> waitArea_;
    std::vector<VipCar> vipCars_;
    std::vector<Record> records_;
    int waitLimit_{};
    unsigned long long nextOrderNo_{100001};

    bool plateExists(const std::string& carId) const;
    CarSeat* findCarMutable(const std::string& carId);
    VipCar* findVipMutable(const std::string& carId);
    void dispatchWaitingCar(CarSeat& target, std::time_t inTime, std::string& dispatchedCarId);
};

std::string statusText(CarInStatus status);
std::string statusText(CarOutStatus status);
std::string formatTime(std::time_t value);

} // namespace parking
