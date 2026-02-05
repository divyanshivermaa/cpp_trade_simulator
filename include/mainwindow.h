#pragma once

#include <QMainWindow>
#include <QString>

class QLabel;
class QLineEdit;
class QComboBox;
class QDoubleSpinBox;
class QPushButton;
class QFormLayout;
class QHBoxLayout;
class QVBoxLayout;
class QWidget;
class QGroupBox;

namespace TradeSim {
    struct SimulationOutputs;
}

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

    double getUsdQuantity() const;
    double getVolatility() const;
    double getFeeRate() const;

    void setUsdQuantity(double quantity);
    void setVolatility(double volatility);
    void setFeeRate(double feeRate);

    void onNewSimulationDataReceived(const TradeSim::SimulationOutputs& outputs,
                                     const std::string& timestamp,
                                     const std::string& symbol,
                                     long long latency_us);

    void onConnectionStatusChanged(const QString& status_text);

public slots:
    void updateSimulationDataDisplay(
        const TradeSim::SimulationOutputs& outputs,
        const QString& timestamp_qstr,
        const QString& symbol_qstr,
        long long internal_latency_us
    );

    void updateConnectionStatusDisplay(const QString& status_text);
    void handleUpdateParametersClicked();

private:
    void setupUiStructure();
    void createInputPanelWidgets();
    void populateInputPanelLayout();
    void createOutputPanelWidgets();
    void populateOutputPanelLayout();
    void connectUiSignalsToSlots();

    QWidget* centralWidget_ptr = nullptr;
    QHBoxLayout* mainLayout_ptr = nullptr;
    QGroupBox* inputGroup_ptr = nullptr;
    QGroupBox* outputGroup_ptr = nullptr;

    QFormLayout* inputLayout_ptr = nullptr;
    QComboBox* exchangeComboBox_ptr = nullptr;
    QComboBox* assetComboBox_ptr = nullptr;
    QComboBox* orderTypeComboBox_ptr = nullptr;
    QDoubleSpinBox* quantitySpinBox_ptr = nullptr;
    QDoubleSpinBox* volatilitySpinBox_ptr = nullptr;
    QDoubleSpinBox* feeTierSpinBox_ptr = nullptr;
    QPushButton* updateParamsButton_ptr = nullptr;
    QLabel* connectionStatusLabel_ptr = nullptr;

    QFormLayout* outputLayout_ptr = nullptr;
    QLabel* timestampLabelValue_ptr = nullptr;
    QLabel* symbolLabelValue_ptr = nullptr;

    QLabel* bestAskLabelValue_ptr = nullptr;
    QLabel* bestBidLabelValue_ptr = nullptr;
    QLabel* spreadLabelValue_ptr = nullptr;
    QLabel* midPriceLabelValue_ptr = nullptr;

    QLabel* idealPriceRefLabelValue_ptr = nullptr;

    QLabel* slippageLabelValue_ptr = nullptr;
    QLabel* marketImpactLabelValue_ptr = nullptr;
    QLabel* feesLabelValue_ptr = nullptr;
    QLabel* netCostLabelValue_ptr = nullptr;
    QLabel* makerTakerLabelValue_ptr = nullptr;
    QLabel* latencyLabelValue_ptr = nullptr;
    QLabel* fillableQtyLabelValue_ptr = nullptr;
    QLabel* simulatedAvgFillPriceLabelValue_ptr = nullptr;
    QLabel* valueFromPredictionsLabelValue_ptr = nullptr;
};