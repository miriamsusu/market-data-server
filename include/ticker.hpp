#pragma once

#include <string>
#include <vector>

class Ticker
{
private:
    std::string ticker_name;
    std::vector<int> prices;
    int highest;
    int lowest;
    long long sum;

public:
    Ticker(std::string name, int first_price);
    int get_highest() const;
    int get_lowest() const;
    double get_avg() const;
    void add_price(int price);
    std::vector<int> get_last_n(int n) const;
    int count() const;
    std::string get_name() const;
    int get_last() const;
};