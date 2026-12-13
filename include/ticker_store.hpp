#pragma once

#include "ticker.hpp"
#include <vector>
#include <string>

class TickerStore
{
private:
    std::vector<Ticker> ticker_store;
public:
    TickerStore();
    std::vector<Ticker> get_all();
    int add_ticker(std::string name, int price);
    Ticker* find_ticker_by_name(std::string name);
};