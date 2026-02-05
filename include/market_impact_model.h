#pragma once

#include "order_book.h" 
#include <string>
#include <cmath>        
namespace TradeSim {

class MarketImpactModel {
public:
    struct Coefficients {
        double impact_constant = 0.1;     
        double size_to_liquidity_exponent = 0.5; 
        size_t liquidity_levels_to_consider = 5; 
    };

    MarketImpactModel(); 
    explicit MarketImpactModel(const Coefficients& coeffs);

    double predictMarketImpactCostUSD(
        double quantity_traded_base,
        double ideal_price_ref,
        double annualized_volatility,
        const OrderBook& current_book,
        bool is_buy_order
    ) const;

private:
    Coefficients _coeffs;
   
};

}
