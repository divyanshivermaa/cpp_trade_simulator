#pragma once

#include <map>
#include <vector>
#include <string>
#include <functional>
#include <nlohmann/json.hpp>
#include <limits>
#include <algorithm>
#include <optional>

namespace TradeSim {

struct PriceLevel {
    double price;
    double quantity;

    PriceLevel() : price(0.0), quantity(0.0) {}
    PriceLevel(double p, double q) : price(p), quantity(q) {}

    bool isValid() const {
        return quantity > 0 && price > 0 && !std::isnan(price) && !std::isinf(price);
    }
};

class OrderBook {
public:
    using BidBook = std::map<double, double, std::greater<double>>;
    using AskBook = std::map<double, double, std::less<double>>;

    OrderBook() = default;

    void update(const nlohmann::json& asks_json, const nlohmann::json& bids_json);

    const BidBook& getBids() const { return _bids; }
    const AskBook& getAsks() const { return _asks; }

    std::optional<PriceLevel> getBestBid() const;
    std::optional<PriceLevel> getBestAsk() const;

    std::optional<double> getSpread() const;
    std::optional<double> getMidPrice() const;

    bool hasValidBBO() const;

    void clear();

    void printOrderBook(size_t levels_to_print = 5) const;

    PriceLevel simulateMarketOrder(double quantity_to_trade, bool is_buy_order) const;

    double getLiquidity(bool is_buy_order, size_t levels_to_sum) const;

private:
    BidBook _bids;
    AskBook _asks;

    template<typename Compare>
    void parseLevels(const nlohmann::json& levels_json, std::map<double, double, Compare>& book_side);
};

class OrderBookManager {
public:
    OrderBookManager();

    void updateOrderBook(const std::string& symbol, const nlohmann::json& asks_json, const nlohmann::json& bids_json);

    const OrderBook* getOrderBook(const std::string& symbol) const;

    OrderBook* getOrderBook(const std::string& symbol);

    const OrderBook& getBtcUsdtOrderBook() const;
    OrderBook& getBtcUsdtOrderBook();

private:
    OrderBook _btc_usdt_swap_book;
    static const std::string MAIN_SYMBOL;
};

}