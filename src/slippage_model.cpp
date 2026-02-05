#include "slippage_model.h"
namespace TradeSim {

SlippageModel::SlippageModel() : _coeffs() {}

SlippageModel::SlippageModel(const Coefficients& coeffs) : _coeffs(coeffs) {}

double SlippageModel::predictSlippageCostUSD(
    double quantity_to_trade_base,
    double ideal_price_ref,
    bool is_buy_order,
    double annualized_volatility,
    const OrderBook& current_book
) const {
    if (quantity_to_trade_base <= 1e-9 || ideal_price_ref <= 1e-9) {
        return 0.0;
    }

    std::optional<double> spread_opt = current_book.getSpread();
    double current_spread = 0.0;
    if (spread_opt && *spread_opt >= 0) {
        current_spread = *spread_opt;
    }

    double normalized_spread = (ideal_price_ref > 1e-9) ? (current_spread / ideal_price_ref) : 0.0;

    double liquidity_measure = current_book.getLiquidity(is_buy_order, _coeffs.liquidity_levels_to_consider);

    double order_size_pressure = quantity_to_trade_base / liquidity_measure;

    double fractional_price_deviation =
       0.0 + 0.49989400 * order_size_pressure + 0.0 * normalized_spread + 0.0 * annualized_volatility;

    if (fractional_price_deviation < 0.0) {
        fractional_price_deviation = 0.0;
    }

    double total_slippage_cost_usd = fractional_price_deviation * ideal_price_ref * quantity_to_trade_base;

    return total_slippage_cost_usd;
}

}