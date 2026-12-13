#pragma once

#include "ticker_store.hpp"
#include <string>
std::string handle_command(TickerStore& store, const std::string& line);