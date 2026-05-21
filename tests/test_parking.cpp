#include "parking.h"

#include <cassert>
#include <cmath>
#include <cstdio>
#include <fstream>

using parking::CarInStatus;
using parking::CarOutStatus;
using parking::ParkingSystem;
using parking::User;

static void test_manager_registration_and_login() {
    ParkingSystem ps(1, 1, 1);

    assert(ps.registerManager(1001, 123456, "admin"));
    assert(!ps.registerManager(1001, 222222, "copy"));
    assert(ps.loginManager(1001, 123456));
    assert(!ps.loginManager(1001, 111111));
}

static void test_parking_waiting_duplicate_and_dispatch() {
    ParkingSystem ps(1, 1, 1, 2);
    User user{"Alice", "id", "phone"};

    auto first = ps.carIn("A10001", user, 100);
    assert(first.status == CarInStatus::Parked);
    assert(first.seatId == "1-1-1");

    auto duplicate = ps.carIn("A10001", user, 101);
    assert(duplicate.status == CarInStatus::Duplicate);

    auto waiting = ps.carIn("B20002", user, 102);
    assert(waiting.status == CarInStatus::Waiting);
    assert(waiting.waitingPosition == 1);

    auto out = ps.carOut("A10001", 125);
    assert(out.status == CarOutStatus::Success);
    assert(out.fee == 6.0);
    assert(out.dispatchedCarId == "B20002");
    assert(ps.findCar("B20002") != nullptr);
    assert(ps.waitingCars().empty());
}

static void test_vip_discount_balance_and_summary() {
    ParkingSystem ps(1, 1, 1);
    User user{"Bob", "id", "phone"};

    assert(ps.addVipCar("VIP001", 20.0));
    auto in = ps.carIn("VIP001", user, 200);
    assert(in.status == CarInStatus::Parked);

    auto out = ps.carOut("VIP001", 229);
    assert(out.status == CarOutStatus::Success);
    assert(out.vip);
    assert(std::fabs(out.fee - 3.0) < 0.001);
    assert(std::fabs(out.vipBalance - 17.0) < 0.001);
    assert(ps.records().size() == 1);

    auto month = *std::localtime(&ps.records()[0].payTime);
    auto summary = ps.monthlySummary(month.tm_mon + 1);
    assert(summary.count == 1);
    assert(std::fabs(summary.total - 3.0) < 0.001);
}

static void test_csv_persistence() {
    const std::string vipPath = "test_vips.csv";
    const std::string recordPath = "test_records.csv";

    {
        ParkingSystem ps(1, 1, 1);
        User user{"Cindy", "id", "phone"};
        assert(ps.addVipCar("C30003", 50.0));
        assert(ps.carIn("C30003", user, 300).status == CarInStatus::Parked);
        assert(ps.carOut("C30003", 320).status == CarOutStatus::Success);
        assert(ps.saveVipCars(vipPath));
        assert(ps.saveRecords(recordPath));
    }

    ParkingSystem loaded(1, 1, 1);
    assert(loaded.loadVipCars(vipPath));
    assert(loaded.loadRecords(recordPath));
    assert(loaded.isVip("C30003"));
    assert(loaded.records().size() == 1);

    std::remove(vipPath.c_str());
    std::remove(recordPath.c_str());
}

int main() {
    test_manager_registration_and_login();
    test_parking_waiting_duplicate_and_dispatch();
    test_vip_discount_balance_and_summary();
    test_csv_persistence();
    return 0;
}
