#pragma once

#include "order_book.h"
#include <string>
#include <cmath>

namespace TradeSim {

class SlippageModel {
public:
    struct Coefficients {
        double k_base_price_impact = 0.0;
        double k_order_size_factor = 0.49989400;
        double k_spread_factor = 0.0;
        double k_volatility_factor = 0.0;
        size_t liquidity_levels_to_consider = 5;
    };

    SlippageModel();
    explicit SlippageModel(const Coefficients& coeffs);

    double predictSlippageCostUSD(
        double quantity_to_trade_base,
        double ideal_price_ref,
        bool is_buy_order,
        double annualized_volatility,
        const OrderBook& current_book
    ) const;

private:
    Coefficients _coeffs;
};

}