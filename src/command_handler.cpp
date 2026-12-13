#include "command_handler.hpp"
#include <sstream>

std::string handle_command(TickerStore& store, const std::string& line)
{
    std::istringstream in(line);
    std::string cmd;
    if (!(in >> cmd)) return "ERROR\n";

    if (cmd == "PUT") {
        std::string name;
        int price;
        if (!(in >> name >> price)) return "ERROR\n";
        std::size_t count = store.add_ticker(name, price);
        return "OK " + std::to_string(count) + "\n";
    }

    if (cmd == "AVG") {
        std::string name;
        if (!(in >> name)) return "ERROR\n";
        const Ticker* t = store.find_ticker_by_name(name);
        if (t == nullptr) return "NOTFOUND\n";
        std::ostringstream out;
        out << "OK " << t->get_avg() << " " << t->count() << "\n";
        return out.str();
    }

    if (cmd == "HILO") {
        std::string name;
        if (!(in >> name)) return "ERROR\n";
        const Ticker* t = store.find_ticker_by_name(name);
        if (t == nullptr) return "NOTFOUND\n";
        std::ostringstream out;
        out << "HIGHEST: " << t->get_highest() << " , LOWEST: " << t->get_lowest() << "\n";
        return out.str();
    }

    if (cmd == "LAST") {
        std::size_t n;
        std::string name;
        if (!(in >> n >> name)) return "ERROR\n";
        const Ticker* t = store.find_ticker_by_name(name);
        if (t == nullptr) return "NOTFOUND\n";
        std::ostringstream out;
        out << "OK";
        for (int price : t->get_last_n(n)) {
            out << " " << price;
        }
        out << "\n";
        return out.str();
    }

    return "ERROR unknown command\n";
}