#include <functional>
#include <iomanip>
#include <iostream>
#include <map>
#include <string>
#include <vector>
#include <fstream>
#include <locale>
#include "value.hpp"
#include "errors.hpp"
#include "model.hpp"
#include "storage.hpp"
#include "repository.hpp"
#include "commands.hpp"
#include "analytics.hpp"
#include "utils.hpp"
#include "app.hpp"

namespace
{
    void clearLine() { std::cout << std::string(60, '-') << '\n'; }
    void printHeader(const std::string& t) { std::cout << "\n=== " << t << " ===\n"; }
    std::string ask(const std::string& p) 
    {
        std::cout << p;
        std::string s;
        std::getline(std::cin, s);
        return s;
    }
    int askInt(const std::string& p, int def) 
    {
        std::string s {ask(p)};
        if (s.empty()) return def;
        try { return std::stoi(s); } catch (...) { return def; }
    }
    double askDouble(const std::string& p, double def) 
    {
        std::string s {ask(p)};
        if (s.empty()) return def;
        try { return std::stod(s); } catch (...) { return def; }
    }
    void pause() 
    {
        std::cout << "\nНажмите Enter для продолжения...";
        std::string d;
        std::getline(std::cin, d);
    }
}

int main()
{
    setlocale(LC_ALL, "ru.UTF-8");
    try
    {
        FileLogger logger("output/errors.log");
        FileDataSource fleetSrc("data/fleet.txt");
        FileDataSource opSrc("data/operations.txt");
        WaybillsAdapter waybills("data/waybills.txt");

        Application app(logger, fleetSrc, opSrc, waybills);
        app.loadFleet();
        app.loadPolicy("data/policy.txt");
        app.loadOperations();
        app.loadWaybills();

        auto& repo {app.repo()};
        auto& cmds {app.commands()};

        auto doList = [&] {
            printHeader("Парк транспортных средств");
            if (repo.index().empty()) { std::cout << "Парк пуст.\n"; return; }
            for (const auto& p : repo.index())
                std::cout << std::left << std::setw(12) << p.first
                          << std::setw(8) << p.second->kind()
                          << std::setw(20) << p.second->model()
                          << "топливо=" << p.second->fuel()
                          << " пробег=" << p.second->mileage() << '\n';
            std::cout << "Всего: " << repo.size() << " ТС\n";
        };
        auto doFind = [&] {
            printHeader("Поиск по госномеру");
            std::string plate {ask("Госномер: ")};
            Vehicle* v {repo.find(plate)};
            std::cout << v->plate() << " | " << v->kind() << " | " << v->model()
                      << " | топливо=" << v->fuel() << " | пробег=" << v->mileage()
                      << " | эффективный расход=" << app.effectiveConsumption(*v) << '\n';
        };
        auto doRange = [&] {
            printHeader("Запас хода");
            auto v {vehiclesByRangeDesc(repo)};
            if (v.empty()) std::cout << "Парк пуст.\n";
            for (Vehicle* x : v)
                std::cout << std::left << std::setw(12) << x->plate()
                          << "запас хода = " << x->range() << " км\n";
        };
        auto doFuel = [&] {
            printHeader("Расход топлива");
            double price {askDouble("Цена за литр (56.40): ", 56.40)};
            auto s {totalConsumption(repo, price)};
            std::cout << "Расход = " << s.liters << " л\n"
                      << "Стоимость = " << s.cost << " руб\n";
        };
        auto doLoad = [&] {
            printHeader("Максимальная нагрузка");
            Vehicle* v {maxLoadVehicle(repo)};
            if (v) std::cout << v->plate() << " — " << v->maxLoadKg() << " кг\n";
            else std::cout << "Парк пуст.\n";
        };
        auto doService = [&] {
            printHeader("Требуют ТО");
            auto v {needService(repo)};
            if (v.empty()) std::cout << "Все в порядке.\n";
            for (Vehicle* x : v)
                std::cout << x->plate() << " — после ТО " << (x->mileage() - x->lastService()) << " км\n";
        };
        auto doTrip = [&] {
            printHeader("Проверка поездки");
            double dist {askDouble("Дистанция (км, 250): ", 250.0)};
            std::cout << (allCanTrip(repo, dist) ? "Все доедут.\n" : "Не все доедут:\n");
            for (Vehicle* x : whoCannotTrip(repo, dist))
                std::cout << "  не доедет: " << x->plate() << '\n';
        };
        auto doMonth = [&] {
            printHeader("Самый загруженный месяц");
            std::cout << "Месяц: " << busiestMonth(repo) << '\n';
        };
        auto doTop = [&] {
            printHeader("Топ по расходу");
            int n {askInt("Сколько показать (3): ", 3)};
            for (Vehicle* x : topByConsumption(repo, n))
                std::cout << x->plate() << " — расход " << x->consumption() << " л/100км\n";
        };
        auto doRun = [&] {
            printHeader("Выполнение операций");
            app.runOperations();
        };
        auto doWait = [&] {
            printHeader("Лист ожидания");
            if (cmds.waitList().empty()) { std::cout << "Пусто.\n"; return; }
            for (const auto& c : cmds.waitList())
                std::cout << "  " << c->name() << '\n';
        };
        auto doUndo = [&] {
            printHeader("Отмена последней операции");
            std::cout << (app.undo() ? "Отменено.\n" : "Стек отмены пуст.\n");
        };
        auto doHistory = [&] {
            printHeader("История событий");
            for (const auto& s : app.history().history()) std::cout << "  " << s << '\n';
        };
        auto doReport = [&] {
            printHeader("Формирование отчётов");
            app.writeReports();
        };
        auto doMode = [&] {
            printHeader("Смена режима движения");
            std::string code {ask("CITY / HIGHWAY / MIXED: ")};
            try { app.setMode(code); std::cout << "Текущий: " << app.modeCode() << '\n'; }
            catch (const std::exception& e) { std::cerr << "Ошибка: " << e.what() << '\n'; }
        };
        auto doModeInfo = [&] {
            printHeader("Текущий режим");
            std::cout << app.modeCode() << '\n';
        };

        struct MenuItem { std::string key; std::string title; std::function<void()> action; };
        std::vector<MenuItem> items 
        {
            {"1", "Список парка",                 doList},
            {"2", "Поиск по госномеру",           doFind},
            {"3", "Запас хода",                   doRange},
            {"4", "Расход топлива",               doFuel},
            {"5", "Максимальная нагрузка",        doLoad},
            {"6", "Требуют ТО",                   doService},
            {"7", "Проверка поездки",             doTrip},
            {"8", "Загруженный месяц",            doMonth},
            {"9", "Топ по расходу",               doTop},
            {"10", "Выполнить операции",          doRun},
            {"11", "Лист ожидания",               doWait},
            {"12", "Отменить операцию",           doUndo},
            {"13", "История событий",             doHistory},
            {"14", "Сформировать отчёты",         doReport},
            {"15", "Сменить режим",               doMode},
            {"16", "Текущий режим",               doModeInfo},
            {"0", "Выход",                        {}}
        };

        auto showMenu = [&] 
        {
            clearLine();
            std::cout << "  ГЛАВНОЕ МЕНЮ\n";
            clearLine();
            for (const auto& it : items)
                std::cout << std::right << std::setw(3) << it.key << ". " << it.title << '\n';
            clearLine();
        };

        std::string cmd;
        bool quit {false};
        while (!quit) 
        {
            showMenu();
            std::cout << "Выберите пункт: ";
            if (!std::getline(std::cin, cmd)) { quit = true; continue; }
            bool found {false};
            for (const auto& it : items) 
            {
                if (it.key == cmd) 
                {
                    found = true;
                    if (it.key == "0") { quit = true; }
                    else 
                    {
                        try { it.action(); }
                        catch (const std::exception& e) { std::cerr << "Ошибка: " << e.what() << '\n'; }
                        pause();
                    }
                }
            }
            if (!found) { std::cout << "Неизвестный пункт.\n"; pause(); }
        }
        std::cout << "До свидания!\n";
    }
    catch (const std::exception& e)
    {
        std::cerr << "Критическая ошибка: " << e.what() << '\n';
        return 1;
    }
    return 0;
}