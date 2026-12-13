#include "ticker.hpp"
#include <algorithm>
Ticker::Ticker(std::string name, int first_price):ticker_name(name), highest(first_price), lowest(first_price), sum(first_price)
{
    this->prices.push_back(first_price);
}
int Ticker::get_highest() const{ return this->highest;}
int Ticker::get_lowest()const{ return this->lowest;}
double Ticker::get_avg()const { return static_cast<double>(this->sum)/this->prices.size();}
void Ticker::add_price(int price)
{
    this->prices.push_back(price);
    this->sum+=price;
    this->highest=std::max(this->highest, price);
    this->lowest=std::min(this->lowest, price);
}
std::vector<int> Ticker::get_last_n(int n) const
{
    int size= std::min(static_cast<std::size_t>(n), prices.size());
    return std::vector(prices.end()-size, prices.end());
}
int Ticker::count() const
{
    return this->prices.size();
}
std::string Ticker:: get_name() const
{
    return this->ticker_name;
}
int Ticker::get_last() const
{
    return this->prices.back();
}