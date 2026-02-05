#include "simulation_utils.h"
#include "slippage_model.h"
#include "market_impact_model.h"
#include <iostream>
#include <iomanip>
#include <sstream>

namespace TradeSim {

std::string formatOptionalDouble(const std::optional<double>& opt_val, int precision = 2, const std::string& na_string = "N/A") {
    if (opt_val.has_value()) {
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(precision) << *opt_val;
        return oss.str();
    }
    return na_string;
}

SimulationOutputs calculateSimulationMetrics(
    const OrderBook& book,
    const UserInputs& inputs,
    bool is_buy_order
) {
    SimulationOutputs outputs;

    outputs.initial_usd_quantity = inputs.usd_quantity;
    outputs.is_buy_order_simulated = is_buy_order;

    auto best_bid_opt = book.getBestBid();
    if (best_bid_opt && best_bid_opt->isValid()) {
        outputs.best_bid_price_snap = best_bid_opt->price;
        outputs.best_bid_qty_snap = best_bid_opt->quantity;
    }
    auto best_ask_opt = book.getBestAsk();
    if (best_ask_opt && best_ask_opt->isValid()) {
        outputs.best_ask_price_snap = best_ask_opt->price;
        outputs.best_ask_qty_snap = best_ask_opt->quantity;
    }
    outputs.current_spread_snap = book.getSpread();
    outputs.current_mid_price_snap = book.getMidPrice();

    std::optional<double> ideal_price_ref_opt;
    if (is_buy_order) {
        ideal_price_ref_opt = outputs.best_ask_price_snap;
    } else {
        ideal_price_ref_opt = outputs.best_bid_price_snap;
    }

    if (!ideal_price_ref_opt || *ideal_price_ref_opt <= 1e-9) {
        ideal_price_ref_opt = outputs.current_mid_price_snap;
    }

    if (!ideal_price_ref_opt || *ideal_price_ref_opt <= 1e-9) {
        outputs.simulation_possible = false;
        return outputs;
    }
    outputs.ideal_price_for_conversion = *ideal_price_ref_opt;

    outputs.estimated_base_asset_to_trade = inputs.usd_quantity / outputs.ideal_price_for_conversion;

    if (outputs.estimated_base_asset_to_trade <= 1e-9) {
        outputs.simulation_possible = false;
        return outputs;
    }

    PriceLevel execution_simulation_result = book.simulateMarketOrder(
        outputs.estimated_base_asset_to_trade,
        is_buy_order
    );
    outputs.quantity_filled_base = execution_simulation_result.quantity;
    outputs.avg_fill_price_simulated = execution_simulation_result.price;

    if (outputs.quantity_filled_base <= 1e-9) {
        outputs.simulation_possible = false;
        return outputs;
    }
    outputs.simulation_possible = true;

    SlippageModel slippage_predictor;
    MarketImpactModel market_impact_predictor;
    
    outputs.predicted_slippage_usd = slippage_predictor.predictSlippageCostUSD(
        outputs.quantity_filled_base,
        outputs.ideal_price_for_conversion,
        is_buy_order,
        inputs.volatility,
        book
    );

    outputs.predicted_market_impact_usd = market_impact_predictor.predictMarketImpactCostUSD(
        outputs.quantity_filled_base,
        outputs.ideal_price_for_conversion,
        inputs.volatility,
        book,
        is_buy_order
    );

    double total_predicted_adverse_price_deviation_per_unit = 0.0;
    if (outputs.quantity_filled_base > 1e-9) {
         total_predicted_adverse_price_deviation_per_unit =
            (outputs.predicted_slippage_usd + outputs.predicted_market_impact_usd) / outputs.quantity_filled_base;
    }

    double effective_predicted_fill_price;
    if (is_buy_order) {
        effective_predicted_fill_price = outputs.ideal_price_for_conversion + total_predicted_adverse_price_deviation_per_unit;
    } else {
        effective_predicted_fill_price = outputs.ideal_price_for_conversion - total_predicted_adverse_price_deviation_per_unit;
    }
    outputs.effective_predicted_execution_value_usd = effective_predicted_fill_price * outputs.quantity_filled_base;

    outputs.fees_usd = std::abs(outputs.effective_predicted_execution_value_usd) * inputs.fee_rate;

    if (is_buy_order) {
        outputs.net_cost_or_proceeds_usd = outputs.effective_predicted_execution_value_usd + outputs.fees_usd;
    } else {
        outputs.net_cost_or_proceeds_usd = outputs.effective_predicted_execution_value_usd - outputs.fees_usd;
    }

    outputs.taker_proportion = 1.0;

    return outputs;
}

void printSimulationResults(
    const std::string& timestamp,
    const std::string& symbol,
    const UserInputs& inputs,
    const SimulationOutputs& outputs,
    std::chrono::microseconds latency
) {
    std::cout << std::fixed;
    std::cout << "Timestamp: " << timestamp << " | Symbol: " << symbol << std::endl;
    std::cout << "  Input USD Quantity: $" << std::setprecision(2) << inputs.usd_quantity << std::endl;
    std::cout << "  Input Volatility: " << std::setprecision(4) << inputs.volatility
              << " | Fee Rate: " << std::setprecision(4) << inputs.fee_rate * 100.0 << "%" << std::endl;
    std::cout << "  Order Type: " << (outputs.is_buy_order_simulated ? "BUY" : "SELL")
              << " | Base Asset To Trade (Intended): " << std::setprecision(8) << outputs.estimated_base_asset_to_trade << std::endl;

    std::cout << "--- Order Book Snapshot ---" << std::endl;
    std::cout << "  Best Ask: " << formatOptionalDouble(outputs.best_ask_price_snap, 2)
              << " Qty: " << formatOptionalDouble(outputs.best_ask_qty_snap, 4)
              << std::endl;
    std::cout << "  Best Bid: " << formatOptionalDouble(outputs.best_bid_price_snap, 2)
              << " Qty: " << formatOptionalDouble(outputs.best_bid_qty_snap, 4)
              << std::endl;
    std::cout << "  Mid Price: " << formatOptionalDouble(outputs.current_mid_price_snap, 2)
              << " | Spread: " << formatOptionalDouble(outputs.current_spread_snap, 2)
              << std::endl;

    std::cout << "--- Simulation Results ---" << std::endl;
    if (outputs.simulation_possible) {
        std::cout << "  Avg. Fill Price (Simulated Book Walk): $" << std::setprecision(5) << outputs.avg_fill_price_simulated << std::endl;
        std::cout << "  Quantity Actively Fillable (Base): " << std::setprecision(8) << outputs.quantity_filled_base << std::endl;
        std::cout << "  --- Predicted Metrics for Net Cost ---" << std::endl;
        std::cout << "    Ideal Reference Price (for conversion): $" << std::setprecision(5) << outputs.ideal_price_for_conversion << std::endl;
        std::cout << "    Predicted Slippage (USD): $" << std::setprecision(5) << outputs.predicted_slippage_usd << std::endl;
        std::cout << "    Predicted Market Impact (USD): $" << std::setprecision(5) << outputs.predicted_market_impact_usd << std::endl;
        std::cout << "    Effective Predicted Execution Value (USD): $" << std::setprecision(2) << outputs.effective_predicted_execution_value_usd << std::endl;
        std::cout << "    Predicted Fees (USD): $" << std::setprecision(5) << outputs.fees_usd << std::endl;

        if (outputs.is_buy_order_simulated) {
             std::cout << "    Net Predicted Cost (USD): $" << std::setprecision(2) << outputs.net_cost_or_proceeds_usd << std::endl;
        } else {
             std::cout << "    Net Predicted Proceeds (USD): $" << std::setprecision(2) << outputs.net_cost_or_proceeds_usd << std::endl;
        }
        std::cout << "  Taker Proportion: " << std::setprecision(2) << outputs.taker_proportion * 100.0 << "%" << std::endl;
    } else {
        std::cout << "  Simulation not possible or no quantity fillable." << std::endl;
    }
    std::cout << "  Internal Latency: " << latency.count() << " us" << std::endl;
    std::cout << "----------------------------------------------------" << std::endl;
    std::cout << std::defaultfloat;
}

}