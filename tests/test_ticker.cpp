#include <gtest/gtest.h>

#include "command_handler.hpp"
#include "ticker.hpp"
#include "ticker_store.hpp"

TEST(Ticker, StartsWithFirstPrice)
{
    Ticker t("AAPL", 10);
    EXPECT_EQ(t.get_name(), "AAPL");
    EXPECT_EQ(t.count(), 1);
    EXPECT_EQ(t.get_highest(), 10);
    EXPECT_EQ(t.get_lowest(), 10);
    EXPECT_EQ(t.get_last(), 10);
    EXPECT_DOUBLE_EQ(t.get_avg(), 10.0);
}

TEST(Ticker, TracksHighLowAndAverage)
{
    Ticker t("AAPL", 2);
    t.add_price(5);
    t.add_price(1);
    EXPECT_EQ(t.count(), 3);
    EXPECT_EQ(t.get_highest(), 5);
    EXPECT_EQ(t.get_lowest(), 1);
    EXPECT_EQ(t.get_last(), 1);
    EXPECT_DOUBLE_EQ(t.get_avg(), 8.0 / 3.0);
}

TEST(Ticker, AverageIsNotTruncated)
{
    Ticker t("AAPL", 1);
    t.add_price(2);
    EXPECT_DOUBLE_EQ(t.get_avg(), 1.5);
}

TEST(Ticker, LastNReturnsNewestPrices)
{
    Ticker t("AAPL", 1);
    t.add_price(2);
    t.add_price(3);
    EXPECT_EQ(t.get_last_n(2), (std::vector<int>{2, 3}));
    EXPECT_EQ(t.get_last_n(10), (std::vector<int>{1, 2, 3}));
}

TEST(TickerStore, AddsNewAndExistingTickers)
{
    TickerStore store;
    EXPECT_EQ(store.add_ticker("AAPL", 10), 1);
    EXPECT_EQ(store.add_ticker("MSFT", 20), 2);
    EXPECT_EQ(store.add_ticker("AAPL", 12), 2);

    Ticker* t = store.find_ticker_by_name("AAPL");
    ASSERT_NE(t, nullptr);
    EXPECT_EQ(t->count(), 2);
    EXPECT_EQ(store.find_ticker_by_name("GOOG"), nullptr);
}

TEST(CommandHandler, PutAndQuery)
{
    TickerStore store;
    EXPECT_EQ(handle_command(store, "PUT AAPL 1"), "OK 1\n");
    EXPECT_EQ(handle_command(store, "PUT AAPL 2"), "OK 1\n");
    EXPECT_EQ(handle_command(store, "AVG AAPL"), "OK 1.5 2\n");
    EXPECT_EQ(handle_command(store, "HILO AAPL"), "HIGHEST: 2 , LOWEST: 1\n");
    EXPECT_EQ(handle_command(store, "LAST 1 AAPL"), "OK 2\n");
}

TEST(CommandHandler, Errors)
{
    TickerStore store;
    EXPECT_EQ(handle_command(store, ""), "ERROR\n");
    EXPECT_EQ(handle_command(store, "PUT AAPL"), "ERROR\n");
    EXPECT_EQ(handle_command(store, "AVG NOPE"), "NOTFOUND\n");
    EXPECT_EQ(handle_command(store, "FOO"), "ERROR unknown command\n");
}
