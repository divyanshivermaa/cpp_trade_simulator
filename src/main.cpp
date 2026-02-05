#include <iostream>
#include <string>
#include <chrono>
#include <thread>
#include <csignal>
#include <atomic>
#include <limits>
#include <iomanip>

#ifdef _WIN32
#include <winsock2.h>
#endif

#include <QApplication>
#include <QMetaObject>
#include "mainwindow.h"
#include "websocket_client.h"
#include "nlohmann/json.hpp"
#include "order_book.h"
#include "simulation_utils.h"

const std::string WEBSOCKET_URI = "wss://ws.gomarket-cpp.goquant.io/ws/l2-orderbook/okx/BTC-USDT-SWAP";
const std::string EXPECTED_SYMBOL = "BTC-USDT-SWAP";

void signalHandler(int signum) {
    std::cout << "\nInterrupt signal (" << signum << ") received via console.\n";
    if (QApplication::instance()) {
        std::cout << "Attempting to quit Qt application gracefully..." << std::endl;
        QMetaObject::invokeMethod(QApplication::instance(), &QApplication::quit, Qt::QueuedConnection);
    }
}

void getUserInputsAndSuggestToUi(MainWindow& mainWindow) {
    std::cout << "\n--- Suggest Initial UI Parameters via Console ---\n";
    std::string line;

    double console_usd_quantity = mainWindow.getUsdQuantity();
    double console_volatility = mainWindow.getVolatility();
    double console_fee_rate = mainWindow.getFeeRate();

    std::cout << "Enter Initial Quantity in USD (e.g., 100) [current UI default: " << console_usd_quantity << "]: ";
    if (std::getline(std::cin, line) && !line.empty()) {
        try { double val = std::stod(line); if (val > 0) console_usd_quantity = val; else std::cout << "Invalid. Keeping current default.\n"; }
        catch (const std::exception& e) { std::cout << "Invalid input ("<< e.what() <<"). Keeping current default.\n"; }
    }
    std::cout << "Enter Initial Annualized Volatility (e.g., 0.6 for 60%) [current UI default: " << console_volatility << "]: ";
    if (std::getline(std::cin, line) && !line.empty()) {
        try { double val = std::stod(line); if (val >= 0 && val <= 5.0) console_volatility = val; else std::cout << "Invalid. Keeping current default.\n"; }
        catch (const std::exception& e) { std::cout << "Invalid input ("<< e.what() <<"). Keeping current default.\n"; }
    }
    std::cout << "Enter Initial Taker Fee Rate (e.g., 0.001 for 0.1%) [current UI default: " << console_fee_rate * 100.0 << "%]: ";
    if (std::getline(std::cin, line) && !line.empty()) {
        try { double val = std::stod(line); if (val >= 0 && val < 0.1) console_fee_rate = val; else std::cout << "Invalid. Keeping current default.\n"; }
        catch (const std::exception& e) { std::cout << "Invalid input ("<< e.what() <<"). Keeping current default.\n"; }
    }

    std::cout << "\nConsole Inputs Processed:" << std::endl;
    std::cout << "  Suggested USD Quantity: " << console_usd_quantity << std::endl;
    std::cout << "  Suggested Volatility:   " << console_volatility << std::endl;
    std::cout << "  Suggested Fee Rate:     " << console_fee_rate << " (" << console_fee_rate * 100.0 << "%)" << std::endl;
    std::cout << "--------------------------------\n" << std::endl;

    mainWindow.setUsdQuantity(console_usd_quantity);
    mainWindow.setVolatility(console_volatility);
    mainWindow.setFeeRate(console_fee_rate);
}

int main(int argc, char *argv[]) {
#ifdef _WIN32
    WSADATA wsaData;
    int iResult = WSAStartup(MAKEWORD(2, 2), &wsaData);
    if (iResult != 0) {
        std::cerr << "WSAStartup failed: " << iResult << std::endl; return 1;
    }
    std::cout << "MAIN: WSAStartup successful." << std::endl;
#endif

    QApplication app(argc, argv);
    QApplication::setApplicationName("TradeSimulator");
    QApplication::setApplicationVersion("0.1");

    signal(SIGINT, signalHandler);
    signal(SIGTERM, signalHandler);

    TradeSim::OrderBookManager orderBookManagerInstance;
    TradeSim::WebSocketClient webSocketClientInstance;
    MainWindow mainWindowInstance;

    getUserInputsAndSuggestToUi(mainWindowInstance);

    std::string csv_filename = "slippage_regression_data.csv";

    std::cout << "Trade Simulator Application Starting (GUI Mode)..." << std::endl;

    webSocketClientInstance.setUri(WEBSOCKET_URI);

    webSocketClientInstance.setOnOpenCallback(
        [&mainWindowInstance]() {
            std::cout << "MAIN_CB: WebSocket connection opened." << std::endl;
            mainWindowInstance.onConnectionStatusChanged("Connected");
        }
    );

    webSocketClientInstance.setOnMessageCallback(
        [&mainWindowInstance, &orderBookManagerInstance](const nlohmann::json& msg) {
        auto processing_start_time = std::chrono::high_resolution_clock::now();
        std::string timestamp_str = "N/A";
        std::string symbol_str = "N/A";

        try {
            if (msg.contains("timestamp") && msg.contains("exchange") &&
                msg.contains("symbol") && msg.contains("asks") && msg.contains("bids")) {

                timestamp_str = msg["timestamp"].get<std::string>();
                symbol_str = msg["symbol"].get<std::string>();

                if (symbol_str != EXPECTED_SYMBOL) { return; }

                const auto& asks_json = msg["asks"];
                const auto& bids_json = msg["bids"];

                orderBookManagerInstance.updateOrderBook(symbol_str, asks_json, bids_json);
                const TradeSim::OrderBook& currentBook = orderBookManagerInstance.getBtcUsdtOrderBook();

                TradeSim::UserInputs current_user_inputs = {
                    mainWindowInstance.getUsdQuantity(),
                    mainWindowInstance.getVolatility(),
                    mainWindowInstance.getFeeRate()
                };
                constexpr bool simulate_as_buy_order = true;

                TradeSim::SimulationOutputs sim_outputs = TradeSim::calculateSimulationMetrics(
                    currentBook, current_user_inputs, simulate_as_buy_order
                );

                auto processing_end_time = std::chrono::high_resolution_clock::now();
                auto latency_us_val = std::chrono::duration_cast<std::chrono::microseconds>(processing_end_time - processing_start_time);

                mainWindowInstance.onNewSimulationDataReceived(sim_outputs, timestamp_str, symbol_str, latency_us_val.count());
            }
        } catch (const nlohmann::json::exception& e) {
            std::cerr << "MAIN_CB_JSON_ERROR (TS: " << timestamp_str << "): " << e.what() << std::endl;
        } catch (const std::exception& e) {
            std::cerr << "MAIN_CB_STD_ERROR (TS: " << timestamp_str << "): " << e.what() << std::endl;
        }
    });

    webSocketClientInstance.setOnCloseCallback(
        [&mainWindowInstance](const ix::WebSocketCloseInfo& closeInfo){
            std::cout << "MAIN_CB: WebSocket connection closed. Code: " << closeInfo.code << " Reason: " << closeInfo.reason << std::endl;
            mainWindowInstance.onConnectionStatusChanged("Connected");
        }
    );

    webSocketClientInstance.setOnErrorCallback(
        [&mainWindowInstance](const ix::WebSocketErrorInfo& errorInfo){
            std::cerr << "MAIN_CB: WebSocket error. Reason: " << errorInfo.reason << std::endl;
            mainWindowInstance.onConnectionStatusChanged(QString("Error - %1").arg(QString::fromStdString(errorInfo.reason)));
        }
    );

    mainWindowInstance.show();

    if (!WEBSOCKET_URI.empty()) {
        std::cout << "Attempting to connect WebSocket: " << WEBSOCKET_URI << std::endl;
        mainWindowInstance.onConnectionStatusChanged("Connecting...");
        webSocketClientInstance.connect();
    } else {
        std::cerr << "WebSocket URI is empty. Cannot connect." << std::endl;
        mainWindowInstance.onConnectionStatusChanged("Error - No URI");
    }

    int exec_result = app.exec();

    std::cout << "MAIN: Qt event loop finished. Shutting down..." << std::endl;
    if (webSocketClientInstance.isConnected()) {
        std::cout << "MAIN: Disconnecting WebSocket..." << std::endl;
        webSocketClientInstance.disconnect();
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }

#ifdef _WIN32
    WSACleanup();
    std::cout << "MAIN: WSACleanup called." << std::endl;
#endif
    std::cout << "Trade Simulator Application Exiting." << std::endl;
    return exec_result;
}