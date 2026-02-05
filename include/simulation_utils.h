#pragma once

#include "order_book.h" 
#include <string>
#include <chrono>       
#include <cmath>       
#include <optional>  

namespace TradeSim {

struct UserInputs {
    double usd_quantity = 100.0;    
    double volatility = 0.6;       
    double fee_rate = 0.001;       
    
};

struct SimulationOutputs {
    double initial_usd_quantity = 0.0;
    bool   is_buy_order_simulated = true;

    std::optional<double> best_bid_price_snap; 
    std::optional<double> best_bid_qty_snap;
    std::optional<double> best_ask_price_snap;
    std::optional<double> best_ask_qty_snap;
    std::optional<double> current_spread_snap;
    std::optional<double> current_mid_price_snap;

    double ideal_price_for_conversion = 0.0; 
    double estimated_base_asset_to_trade = 0.0; 
    double avg_fill_price_simulated = 0.0;   
    double quantity_filled_base = 0.0;    

    
    double predicted_slippage_usd = 0.0;
    double predicted_market_impact_usd = 0.0;
    double fees_usd = 0.0;                 

   
    double effective_predicted_execution_value_usd = 0.0; 
    double net_cost_or_proceeds_usd = 0.0; 
    double taker_proportion = 1.0;        

    bool   simulation_possible = false;    

   
    SimulationOutputs() = default;
};

SimulationOutputs calculateSimulationMetrics(
    const OrderBook& book,
    const UserInputs& inputs,
    bool is_buy_order 
);

void printSimulationResults(
    const std::string& timestamp,
    const std::string& symbol,
    const UserInputs& inputs,
    const SimulationOutputs& outputs,
    std::chrono::microseconds latency
);

} 