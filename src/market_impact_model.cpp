#include "market_impact_model.h"

namespace TradeSim {

MarketImpactModel::MarketImpactModel() : _coeffs() {}

MarketImpactModel::MarketImpactModel(const Coefficients& coeffs) : _coeffs(coeffs) {}

double MarketImpactModel::predictMarketImpactCostUSD(
    double quantity_traded_base,
    double ideal_price_ref,
    double annualized_volatility,
    const OrderBook& current_book,
    bool is_buy_order
) const {
    if (quantity_traded_base <= 1e-9 || ideal_price_ref <= 1e-9 || annualized_volatility < 0) {
        return 0.0;
    }

    double liquidity_measure = current_book.getLiquidity(is_buy_order, _coeffs.liquidity_levels_to_consider);

    double size_to_liquidity_ratio = quantity_traded_base / liquidity_measure;

    double fractional_price_deviation =
        _coeffs.impact_constant *
        annualized_volatility *
        std::pow(size_to_liquidity_ratio, _coeffs.size_to_liquidity_exponent);

    double total_market_impact_cost_usd = fractional_price_deviation * ideal_price_ref * quantity_traded_base;

    return std::max(0.0, total_market_impact_cost_usd);
}

}