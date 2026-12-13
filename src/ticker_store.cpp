#include "ticker_store.hpp"
#include <algorithm>
TickerStore::TickerStore()
{

}
int TickerStore::add_ticker(std::string name, int price)
{
    auto it=find_ticker_by_name(name);
    if (it!=nullptr)
    {
        it->add_price(price);
    }
    else
    {
        ticker_store.emplace_back(name, price);
    }

    return this->ticker_store.size();
}
Ticker* TickerStore::find_ticker_by_name(std::string name)
{
    auto it=std::find_if(ticker_store.begin(), ticker_store.end(), [&](const Ticker& t){ return t.get_name()==name;});
    if (it == ticker_store.end()) return nullptr;
    return &*it;
}

std::vector<Ticker> TickerStore::get_all()
{
    return this->ticker_store;
}