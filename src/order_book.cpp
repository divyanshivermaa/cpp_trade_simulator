#include "order_book.h"
#include <iostream>
#include <iomanip>
#include <stdexcept>
#include <algorithm>
#include <numeric>

namespace TradeSim {

const std::string OrderBookManager::MAIN_SYMBOL = "BTC-USDT-SWAP";

template<typename Compare>
void OrderBook::parseLevels(const nlohmann::json& levels_json, std::map<double, double, Compare>& book_side) {
    book_side.clear();
    if (!levels_json.is_array()) {
        std::cerr << "OrderBook::parseLevels Warning: Expected a JSON array for order book levels. Input: "
                  << levels_json.type_name() << std::endl;
        return;
    }

    for (const auto& level_item : levels_json) {
        if (level_item.is_array() && level_item.size() == 2 &&
            level_item[0].is_string() && level_item[1].is_string()) {
            try {
                double price = std::stod(level_item[0].get<std::string>());
                double quantity = std::stod(level_item[1].get<std::string>());
                if (price > 0 && quantity > 0 && !std::isnan(price) && !std::isinf(price) && !std::isnan(quantity) && !std::isinf(quantity)) {
                    book_side[price] += quantity;
                }
            } catch (const std::invalid_argument& ia) {
                std::cerr << "OrderBook::parseLevels Error (invalid_argument): " << ia.what()
                          << " for level: " << level_item.dump() << std::endl;
            } catch (const std::out_of_range& oor) {
                std::cerr << "OrderBook::parseLevels Error (out_of_range): " << oor.what()
                          << " for level: " << level_item.dump() << std::endl;
            }
        } else {
            std::cerr << "OrderBook::parseLevels Warning: Malformed order book level item: " << level_item.dump() << std::endl;
        }
    }
}

template void OrderBook::parseLevels<std::greater<double>>(const nlohmann::json&, OrderBook::BidBook&);
template void OrderBook::parseLevels<std::less<double>>(const nlohmann::json&, OrderBook::AskBook&);

void OrderBook::update(const nlohmann::json& asks_json, const nlohmann::json& bids_json) {
    parseLevels(bids_json, _bids);
    parseLevels(asks_json, _asks);
    
    // Debug logging
    std::cout << "\nOrder Book Update:" << std::endl;
    std::cout << "Bids size: " << _bids.size() << std::endl;
    std::cout << "Asks size: " << _asks.size() << std::endl;
    
    if (!_bids.empty()) {
        std::cout << "Best bid: " << _bids.begin()->first << " @ " << _bids.begin()->second << std::endl;
    }
    if (!_asks.empty()) {
        std::cout << "Best ask: " << _asks.begin()->first << " @ " << _asks.begin()->second << std::endl;
    }
    
    auto spread = getSpread();
    auto mid = getMidPrice();
    std::cout << "Spread: " << (spread.has_value() ? std::to_string(*spread) : "N/A") << std::endl;
    std::cout << "Mid: " << (mid.has_value() ? std::to_string(*mid) : "N/A") << std::endl;
    std::cout << "--------------------------------" << std::endl;
}

std::optional<PriceLevel> OrderBook::getBestBid() const {
    if (!_bids.empty()) {
        const auto& best_bid_iter = _bids.begin();
        return PriceLevel(best_bid_iter->first, best_bid_iter->second);
    }
    return std::nullopt;
}

std::optional<PriceLevel> OrderBook::getBestAsk() const {
    if (!_asks.empty()) {
        const auto& best_ask_iter = _asks.begin();
        return PriceLevel(best_ask_iter->first, best_ask_iter->second);
    }
    return std::nullopt;
}

bool OrderBook::hasValidBBO() const {
    return getBestBid().has_value() && getBestAsk().has_value();
}

std::optional<double> OrderBook::getSpread() const {
    auto best_ask_opt = getBestAsk();
    auto best_bid_opt = getBestBid();

    std::cout << "\nSpread Calculation Debug:" << std::endl;
    if (best_ask_opt && best_bid_opt) {
        std::cout << "Best ask price: " << best_ask_opt->price << std::endl;
        std::cout << "Best bid price: " << best_bid_opt->price << std::endl;
        double spread = best_ask_opt->price - best_bid_opt->price;
        std::cout << "Calculated spread: " << spread << std::endl;
        if (spread >= 0) {
            std::cout << "Returning valid spread" << std::endl;
            return spread;
        } else {
            std::cout << "Spread is negative, returning nullopt" << std::endl;
        }
    } else {
        std::cout << "Missing best ask or bid" << std::endl;
        if (!best_ask_opt) std::cout << "Best ask is nullopt" << std::endl;
        if (!best_bid_opt) std::cout << "Best bid is nullopt" << std::endl;
    }
    return std::nullopt;
}

std::optional<double> OrderBook::getMidPrice() const {
    auto best_ask_opt = getBestAsk();
    auto best_bid_opt = getBestBid();

    if (best_ask_opt && best_bid_opt) {
        if (best_ask_opt->price >= best_bid_opt->price) {
            return (best_ask_opt->price + best_bid_opt->price) / 2.0;
        }
    }
    return std::nullopt;
}

void OrderBook::clear() {
    _bids.clear();
    _asks.clear();
}

void OrderBook::printOrderBook(size_t levels_to_print) const {
    std::cout << std::fixed << std::setprecision(4);

    std::cout << "--- ASKS (Price | Quantity) --- Top " << levels_to_print << " ---" << std::endl;
    if (_asks.empty()) {
        std::cout << "(No asks)" << std::endl;
    } else {
        size_t count = 0;
        for (const auto& ask_level : _asks) {
            if (count >= levels_to_print) break;
            std::cout << ask_level.first << " | " << ask_level.second << std::endl;
            count++;
        }
    }

    std::cout << "--- BIDS (Price | Quantity) --- Top " << levels_to_print << " ---" << std::endl;
    if (_bids.empty()) {
        std::cout << "(No bids)" << std::endl;
    } else {
        size_t count = 0;
        for (const auto& bid_level : _bids) {
            if (count >= levels_to_print) break;
            std::cout << bid_level.first << " | " << bid_level.second << std::endl;
            count++;
        }
    }
    std::cout << "------------------------------------" << std::endl;
    std::cout << std::defaultfloat;
}

PriceLevel OrderBook::simulateMarketOrder(double quantity_to_trade, bool is_buy_order) const {
    if (quantity_to_trade <= 1e-9) {
        return PriceLevel(0.0, 0.0);
    }

    double quantity_remaining = quantity_to_trade;
    double total_quantity_filled = 0.0;
    double total_value_transacted = 0.0;

    if (is_buy_order) {
        if (_asks.empty()) {
            return PriceLevel(0.0, 0.0);
        }
        for (const auto& ask_level : _asks) {
            if (quantity_remaining <= 1e-9) break;
            double price = ask_level.first;
            double available_quantity_at_level = ask_level.second;
            double quantity_to_fill_at_this_level = std::min(quantity_remaining, available_quantity_at_level);

            total_quantity_filled += quantity_to_fill_at_this_level;
            total_value_transacted += quantity_to_fill_at_this_level * price;
            quantity_remaining -= quantity_to_fill_at_this_level;
        }
    } else {
        if (_bids.empty()) {
            return PriceLevel(0.0, 0.0);
        }
        for (const auto& bid_level : _bids) {
            if (quantity_remaining <= 1e-9) break;
            double price = bid_level.first;
            double available_quantity_at_level = bid_level.second;
            double quantity_to_fill_at_this_level = std::min(quantity_remaining, available_quantity_at_level);

            total_quantity_filled += quantity_to_fill_at_this_level;
            total_value_transacted += quantity_to_fill_at_this_level * price;
            quantity_remaining -= quantity_to_fill_at_this_level;
        }
    }

    if (total_quantity_filled <= 1e-9) {
        return PriceLevel(0.0, 0.0);
    }

    double average_fill_price = total_value_transacted / total_quantity_filled;
    return PriceLevel(average_fill_price, total_quantity_filled);
}

double OrderBook::getLiquidity(bool is_buy_order, size_t levels_to_sum) const {
    double total_liquidity = 0.0;
    size_t count = 0;

    if (is_buy_order) {
        for (const auto& level : _asks) {
            if (count >= levels_to_sum) break;
            total_liquidity += level.second;
            count++;
        }
    } else {
        for (const auto& level : _bids) {
            if (count >= levels_to_sum) break;
            total_liquidity += level.second;
            count++;
        }
    }
    return total_liquidity > 1e-9 ? total_liquidity : 1e-9;
}

OrderBookManager::OrderBookManager() {
}

void OrderBookManager::updateOrderBook(const std::string& symbol, const nlohmann::json& asks_json, const nlohmann::json& bids_json) {
    if (symbol == MAIN_SYMBOL) {
        _btc_usdt_swap_book.update(asks_json, bids_json);
    } else {
        std::cerr << "OrderBookManager: Received update for unmanaged symbol: " << symbol << std::endl;
    }
}

const OrderBook* OrderBookManager::getOrderBook(const std::string& symbol) const {
    if (symbol == MAIN_SYMBOL) {
        return &_btc_usdt_swap_book;
    }
    return nullptr;
}

OrderBook* OrderBookManager::getOrderBook(const std::string& symbol) {
    if (symbol == MAIN_SYMBOL) {
        return &_btc_usdt_swap_book;
    }
    return nullptr;
}

const OrderBook& OrderBookManager::getBtcUsdtOrderBook() const {
    return _btc_usdt_swap_book;
}

OrderBook& OrderBookManager::getBtcUsdtOrderBook() {
    return _btc_usdt_swap_book;
}

}