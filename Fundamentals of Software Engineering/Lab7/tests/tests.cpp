#include <cassert>
#include <cmath>
#include <iostream>
#include "model.hpp"
#include "policies.hpp"
#include "commands.hpp"
#include "events.hpp"
#include "factory.hpp"
#include "adapters.hpp"

int main()
{
    setlocale(LC_ALL, "ru.UTF-8");
    {
        auto city {makeMode("CITY")};
        assert(std::abs(city->apply(10.0) - 12.0) < 1e-9);
        auto hw {makeMode("HIGHWAY")};
        assert(std::abs(hw->apply(10.0) - 9.0) < 1e-9);
        auto mixed {makeMode("MIXED")};
        assert(std::abs(mixed->apply(10.0) - 10.0) < 1e-9);
    }
    {
        auto d1 {wrapDecorator(wrapDecorator(makeMode("CITY"), "TRAILER"), "WINTER")};
        assert(std::abs(d1->apply(10.0) - 10.0 * 1.2 * 1.3 * 1.15) < 1e-9);
        auto d2 {wrapDecorator(wrapDecorator(makeMode("CITY"), "WINTER"), "TRAILER")};
        assert(std::abs(d2->apply(10.0) - 10.0 * 1.2 * 1.15 * 1.3) < 1e-9);
    }
    {
        PassengerCar car("A001AA", "Lada", 50, 25, 1000, 0, 5);
        double before {car.fuel()};
        TripCommand trip(car, 100, 3);
        trip.execute();
        assert(car.fuel() < before);
        trip.undo();
        assert(std::abs(car.fuel() - before) < 1e-9);
    }
    {
        Truck truck("T001TT", "Volvo", 200, 100, 5000, 0, 10);
        Van van("V001VV", "Ford", 80, 20, 2000, 0, 5);
        double f0 {truck.fuel()}, t0 {van.fuel()};
        TransferCommand tr(truck, van, 50);
        tr.execute();
        assert(std::abs(truck.fuel() - (f0 - 50)) < 1e-9);
        assert(std::abs(van.fuel() - (t0 + 50)) < 1e-9);
        tr.undo();
        assert(std::abs(truck.fuel() - f0) < 1e-9);
        assert(std::abs(van.fuel() - t0) < 1e-9);
    }
    {
        Bus bus("B001BB", "ПАЗ", 120, 100, 10000, 0, 25);
        std::vector<std::unique_ptr<Command>> parts;
        parts.push_back(std::make_unique<RefuelCommand>(bus, 5));
        parts.push_back(std::make_unique<RefuelCommand>(bus, 5));
        MacroCommand macro("MACRO", std::move(parts));
        double before {bus.fuel()};
        macro.execute();
        assert(std::abs(bus.fuel() - (before + 10)) < 1e-9);
        macro.undo();
        assert(std::abs(bus.fuel() - before) < 1e-9);
    }
    {
        Truck t1("T002TT", "MAN", 200, 0, 0, 0, 10);
        Van v1("V002VV", "Fiat", 80, 10, 0, 0, 5);
        TransferCommand tr(t1, v1, 50);
        assert(!tr.canExecute());
    }
    {
        TypeFactory f;
        registerDefaultTypes(f);
        std::vector<std::string> fields = {"CAR", "A123AA", "Test", "50", "20", "1000", "5"};
        auto v {f.create("CAR", fields)};
        assert(v->kind() == "CAR");
    }
    {
        TypeFactory f;
        registerDefaultTypes(f);
        bool thrown {false};
        try { f.create("HOVERCRAFT", {}); }
        catch (const std::exception&) { thrown = true; }
        assert(thrown);
    }
    {
        EventBus bus;
        int calls {0};
        bus.subscribe("X", [&calls](const Event&) { ++calls; });
        bus.publish({"X", "1"});
        bus.publish({"X", "2"});
        assert(calls == 2);
    }
    {
        WaybillsAdapter a("non-existent-file.txt");
        auto lines {a.lines()};
        assert(lines.empty());
    }
    {
        TypeFactory f;
        registerDefaultTypes(f);
        std::vector<std::string> fields = {"VAN", "V777VV", "Ford", "80", "40", "3000", "6"};
        auto v {f.create("VAN", fields)};
        assert(v->kind() == "VAN");
    }

    std::cout << "Все тесты пройдены\n";
    return 0;
}