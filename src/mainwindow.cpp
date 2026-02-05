#include "mainwindow.h"
#include "simulation_utils.h"

#include <QApplication>
#include <QGroupBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QPushButton>
#include <QDebug>
#include <QMetaObject>
#include <QString>
#include <string>
#include <iomanip>
#include <cmath>
#include <chrono>

double MainWindow::getUsdQuantity() const {
    return quantitySpinBox_ptr ? quantitySpinBox_ptr->value() : 0.0;
}

double MainWindow::getVolatility() const {
    return volatilitySpinBox_ptr ? volatilitySpinBox_ptr->value() : 0.0;
}

double MainWindow::getFeeRate() const {
    return feeTierSpinBox_ptr ? (feeTierSpinBox_ptr->value() / 100.0) : 0.0;
}

void MainWindow::setUsdQuantity(double quantity) {
    if (quantitySpinBox_ptr) {
        quantitySpinBox_ptr->setValue(quantity);
    }
}

void MainWindow::setVolatility(double volatility) {
    if (volatilitySpinBox_ptr) {
        volatilitySpinBox_ptr->setValue(volatility);
    }
}

void MainWindow::setFeeRate(double feeRateDecimal) {
    if (feeTierSpinBox_ptr) {
        feeTierSpinBox_ptr->setValue(feeRateDecimal * 100.0);
    }
}

MainWindow::MainWindow(QWidget *parent) :
    QMainWindow(parent)
{
    setupUiStructure();
    connectUiSignalsToSlots();
}

MainWindow::~MainWindow()
{
}

void MainWindow::setupUiStructure() {
    this->setWindowTitle(tr("Trade Simulator"));
    this->resize(1000, 700);

    centralWidget_ptr = new QWidget(this);
    this->setCentralWidget(centralWidget_ptr);

    mainLayout_ptr = new QHBoxLayout(centralWidget_ptr);

    inputGroup_ptr = new QGroupBox(tr("Input Parameters"));
    QVBoxLayout* leftPanelVerticalLayout = new QVBoxLayout();
    inputLayout_ptr = new QFormLayout();
    createInputPanelWidgets();
    populateInputPanelLayout();
    leftPanelVerticalLayout->addLayout(inputLayout_ptr);
    leftPanelVerticalLayout->addStretch(1);
    inputGroup_ptr->setLayout(leftPanelVerticalLayout);
    mainLayout_ptr->addWidget(inputGroup_ptr, 1);

    outputGroup_ptr = new QGroupBox(tr("Output Parameters"));
    QVBoxLayout* rightPanelVerticalLayout = new QVBoxLayout();
    outputLayout_ptr = new QFormLayout();
    createOutputPanelWidgets();
    populateOutputPanelLayout();
    rightPanelVerticalLayout->addLayout(outputLayout_ptr);
    rightPanelVerticalLayout->addStretch(1);
    outputGroup_ptr->setLayout(rightPanelVerticalLayout);
    mainLayout_ptr->addWidget(outputGroup_ptr, 2);
}

void MainWindow::createInputPanelWidgets() {
    exchangeComboBox_ptr = new QComboBox();
    assetComboBox_ptr = new QComboBox();
    orderTypeComboBox_ptr = new QComboBox();
    quantitySpinBox_ptr = new QDoubleSpinBox();
    volatilitySpinBox_ptr = new QDoubleSpinBox();
    feeTierSpinBox_ptr = new QDoubleSpinBox();
    updateParamsButton_ptr = new QPushButton(tr("Log Current Parameters"));
    connectionStatusLabel_ptr = new QLabel(tr("Status: Initializing..."));
}

void MainWindow::populateInputPanelLayout() {
    exchangeComboBox_ptr->addItem("OKX");
    exchangeComboBox_ptr->setEnabled(false);

    assetComboBox_ptr->addItem("BTC-USDT-SWAP");
    assetComboBox_ptr->setEnabled(false);

    orderTypeComboBox_ptr->addItem("Market");
    orderTypeComboBox_ptr->setEnabled(false);

    quantitySpinBox_ptr->setRange(1.0, 1000000.0);
    quantitySpinBox_ptr->setDecimals(2);
    quantitySpinBox_ptr->setSuffix(tr(" USD"));
    quantitySpinBox_ptr->setSingleStep(100.0);
    quantitySpinBox_ptr->setValue(100.0);

    volatilitySpinBox_ptr->setRange(0.0, 5.0);
    volatilitySpinBox_ptr->setDecimals(4);
    volatilitySpinBox_ptr->setSingleStep(0.01);
    volatilitySpinBox_ptr->setValue(0.60);

    feeTierSpinBox_ptr->setRange(0.0, 10.0);
    feeTierSpinBox_ptr->setDecimals(4);
    feeTierSpinBox_ptr->setSuffix(tr(" %"));
    feeTierSpinBox_ptr->setSingleStep(0.01);
    feeTierSpinBox_ptr->setValue(0.1);

    inputLayout_ptr->addRow(tr("Exchange:"), exchangeComboBox_ptr);
    inputLayout_ptr->addRow(tr("Spot Asset:"), assetComboBox_ptr);
    inputLayout_ptr->addRow(tr("Order Type:"), orderTypeComboBox_ptr);
    inputLayout_ptr->addRow(tr("Quantity (~USD):"), quantitySpinBox_ptr);
    inputLayout_ptr->addRow(tr("Volatility (ann.):"), volatilitySpinBox_ptr);
    inputLayout_ptr->addRow(tr("Fee Tier:"), feeTierSpinBox_ptr);
    inputLayout_ptr->addRow(updateParamsButton_ptr);
    inputLayout_ptr->addRow(tr("Connection Status:"), connectionStatusLabel_ptr);
}

void MainWindow::createOutputPanelWidgets() {
    timestampLabelValue_ptr = new QLabel(tr("N/A"));
    symbolLabelValue_ptr = new QLabel(tr("N/A"));
    bestAskLabelValue_ptr = new QLabel(tr("N/A"));
    bestBidLabelValue_ptr = new QLabel(tr("N/A"));
    spreadLabelValue_ptr = new QLabel(tr("N/A"));
    midPriceLabelValue_ptr = new QLabel(tr("N/A"));
    idealPriceRefLabelValue_ptr = new QLabel(tr("N/A"));
    slippageLabelValue_ptr = new QLabel(tr("N/A"));
    marketImpactLabelValue_ptr = new QLabel(tr("N/A"));
    feesLabelValue_ptr = new QLabel(tr("N/A"));
    netCostLabelValue_ptr = new QLabel(tr("N/A"));
    makerTakerLabelValue_ptr = new QLabel(tr("N/A"));
    latencyLabelValue_ptr = new QLabel(tr("N/A"));
    fillableQtyLabelValue_ptr = new QLabel(tr("N/A"));
    simulatedAvgFillPriceLabelValue_ptr = new QLabel(tr("N/A"));
    valueFromPredictionsLabelValue_ptr = new QLabel(tr("N/A"));
}

void MainWindow::populateOutputPanelLayout() {
    outputLayout_ptr->addRow(tr("Timestamp:"), timestampLabelValue_ptr);
    outputLayout_ptr->addRow(tr("Symbol:"), symbolLabelValue_ptr);
    outputLayout_ptr->addRow(new QLabel(tr("--- Order Book Snapshot ---")));
    outputLayout_ptr->addRow(tr("Best Ask:"), bestAskLabelValue_ptr);
    outputLayout_ptr->addRow(tr("Best Bid:"), bestBidLabelValue_ptr);
    outputLayout_ptr->addRow(tr("Spread:"), spreadLabelValue_ptr);
    outputLayout_ptr->addRow(tr("Mid Price:"), midPriceLabelValue_ptr);
    outputLayout_ptr->addRow(new QLabel(tr("--- Simulation Execution Details ---")));
    outputLayout_ptr->addRow(tr("Avg Fill Price (Book Walk):"), simulatedAvgFillPriceLabelValue_ptr);
    outputLayout_ptr->addRow(tr("Quantity Fillable (Base):"), fillableQtyLabelValue_ptr);
    outputLayout_ptr->addRow(new QLabel(tr("--- Predicted Metrics (for Net Cost) ---")));
    outputLayout_ptr->addRow(tr("Ideal Reference Price:"), idealPriceRefLabelValue_ptr);
    outputLayout_ptr->addRow(tr("Predicted Slippage (USD):"), slippageLabelValue_ptr);
    outputLayout_ptr->addRow(tr("Predicted Market Impact (USD):"), marketImpactLabelValue_ptr);
    outputLayout_ptr->addRow(tr("Effective Exec. Value (USD):"), valueFromPredictionsLabelValue_ptr);
    outputLayout_ptr->addRow(tr("Predicted Fees (USD):"), feesLabelValue_ptr);
    outputLayout_ptr->addRow(tr("Net Predicted Cost/Proceeds (USD):"), netCostLabelValue_ptr);
    outputLayout_ptr->addRow(new QLabel(tr("--- Other Metrics ---")));
    outputLayout_ptr->addRow(tr("Maker/Taker Proportion:"), makerTakerLabelValue_ptr);
    outputLayout_ptr->addRow(tr("Internal Processing Latency:"), latencyLabelValue_ptr);
}

void MainWindow::connectUiSignalsToSlots() {
    connect(updateParamsButton_ptr, &QPushButton::clicked, this, &MainWindow::handleUpdateParametersClicked);
}

void MainWindow::handleUpdateParametersClicked() {
    qDebug().noquote() << QString("UI Parameters Logged: Qty=%1 USD, Vol=%2, Fee=%3 % (%4 decimal)")
                          .arg(getUsdQuantity(), 0, 'f', 2)
                          .arg(getVolatility(), 0, 'f', 4)
                          .arg(feeTierSpinBox_ptr->value(), 0, 'f', 4)
                          .arg(getFeeRate(), 0, 'f', 5);
}

void MainWindow::updateSimulationDataDisplay(
    const TradeSim::SimulationOutputs& outputs,
    const QString& timestamp_qstr,
    const QString& symbol_qstr,
    long long internal_latency_us)
{
    auto ui_update_start_time = std::chrono::high_resolution_clock::now();

    timestampLabelValue_ptr->setText(timestamp_qstr);
    symbolLabelValue_ptr->setText(symbol_qstr);

    bestAskLabelValue_ptr->setText(outputs.best_ask_price_snap.has_value() ?
                                   QString("%1 @ %2").arg(outputs.best_ask_qty_snap.value_or(0.0), 0, 'f', 4)
                                                     .arg(outputs.best_ask_price_snap.value(), 0, 'f', 2) : tr("N/A"));
    bestBidLabelValue_ptr->setText(outputs.best_bid_price_snap.has_value() ?
                                   QString("%1 @ %2").arg(outputs.best_bid_qty_snap.value_or(0.0), 0, 'f', 4)
                                                     .arg(outputs.best_bid_price_snap.value(), 0, 'f', 2) : tr("N/A"));
    spreadLabelValue_ptr->setText(outputs.current_spread_snap.has_value() ?
                                  QString::number(outputs.current_spread_snap.value(), 'f', 2) : tr("N/A"));
    midPriceLabelValue_ptr->setText(outputs.current_mid_price_snap.has_value() ?
                                  QString::number(outputs.current_mid_price_snap.value(), 'f', 2) : tr("N/A"));

    if (outputs.simulation_possible) {
        simulatedAvgFillPriceLabelValue_ptr->setText("$" + QString::number(outputs.avg_fill_price_simulated, 'f', 5));
        fillableQtyLabelValue_ptr->setText(QString::number(outputs.quantity_filled_base, 'f', 8));
        idealPriceRefLabelValue_ptr->setText("$" + QString::number(outputs.ideal_price_for_conversion, 'f', 5));
        slippageLabelValue_ptr->setText("$" + QString::number(outputs.predicted_slippage_usd, 'f', 5));
        marketImpactLabelValue_ptr->setText("$" + QString::number(outputs.predicted_market_impact_usd, 'f', 5));
        valueFromPredictionsLabelValue_ptr->setText("$" + QString::number(outputs.effective_predicted_execution_value_usd, 'f', 2));
        feesLabelValue_ptr->setText("$" + QString::number(outputs.fees_usd, 'f', 5));
        QString netCostPrefix = outputs.is_buy_order_simulated ? tr("Net Predicted Cost: $") : tr("Net Predicted Proceeds: $");
        netCostLabelValue_ptr->setText(netCostPrefix + QString::number(outputs.net_cost_or_proceeds_usd, 'f', 2));
        makerTakerLabelValue_ptr->setText(QString::number(outputs.taker_proportion * 100.0, 'f', 1) + tr(" % Taker"));
    } else {
        const QString not_applicable = tr("N/A - No Fill/Sim");
        simulatedAvgFillPriceLabelValue_ptr->setText(not_applicable);
        fillableQtyLabelValue_ptr->setText(tr("N/A"));
        idealPriceRefLabelValue_ptr->setText(tr("N/A"));
        slippageLabelValue_ptr->setText(tr("N/A"));
        marketImpactLabelValue_ptr->setText(tr("N/A"));
        valueFromPredictionsLabelValue_ptr->setText(tr("N/A"));
        feesLabelValue_ptr->setText(tr("N/A"));
        netCostLabelValue_ptr->setText(tr("N/A"));
        makerTakerLabelValue_ptr->setText(tr("N/A"));
    }

    latencyLabelValue_ptr->setText(QString::number(internal_latency_us) + tr(" µs"));

    auto ui_update_end_time = std::chrono::high_resolution_clock::now();
    auto ui_latency_us_val = std::chrono::duration_cast<std::chrono::microseconds>(ui_update_end_time - ui_update_start_time);
    qDebug() << "LOG_UI_UPDATE_LATENCY_US," << ui_latency_us_val.count();
}

void MainWindow::updateConnectionStatusDisplay(const QString& status_text) {
    if (connectionStatusLabel_ptr) {
        connectionStatusLabel_ptr->setText(status_text);
    }
}

void MainWindow::onNewSimulationDataReceived(
    const TradeSim::SimulationOutputs& outputs,
    const std::string& timestamp,
    const std::string& symbol,
    long long latency_us)
{
    QMetaObject::invokeMethod(this, [=]() {
        updateSimulationDataDisplay(outputs,
            QString::fromStdString(timestamp),
            QString::fromStdString(symbol),
            latency_us);
    }, Qt::QueuedConnection);
}

void MainWindow::onConnectionStatusChanged(const QString& status_text) {
    QMetaObject::invokeMethod(this, [=]() {
        updateConnectionStatusDisplay(status_text);
    }, Qt::QueuedConnection);
}