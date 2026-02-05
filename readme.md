# High-Performance Trade Simulator (OKX L2)

A high-performance **C++ trade simulator** that consumes **real-time Level-2 order book data** from the OKX cryptocurrency exchange to estimate realistic transaction costs before executing a trade.  
The simulator models **slippage, fees, and market impact** and presents results through a responsive **Qt-based GUI**.

---

## 🚀 Project Overview

This project connects to the **OKX WebSocket API** and streams live L2 order book data for the **BTCUSDT-SWAP** instrument.  
Users can input trade parameters such as order size and side, and the system simulates a market order to estimate execution costs in real time.

The system is designed to **process incoming market data faster than the stream rate**, ensuring accurate and responsive simulations even under high-frequency updates.

---

## ✨ Key Features

- Real-time L2 order book ingestion via WebSocket  
- Low-latency processing optimized for high-frequency data streams  
- Transaction cost estimation including:
  - Slippage
  - Exchange fees
  - Market impact (Almgren–Chriss inspired model)
- Net execution cost calculation for simulated market orders  
- Interactive Qt 6 graphical interface  
- Clean separation of data ingestion, simulation logic, and UI rendering  

---

## 🛠️ Tech Stack

- **Language:** C++ (C++17)
- **UI Framework:** Qt 6
- **Build System:** CMake
- **Dependency Management:** vcpkg
- **IDE:** Visual Studio Code

### Libraries Used
- **ixwebsocket** – WebSocket client for real-time market data  
- **nlohmann/json** – JSON parsing  
- **STL** – Core data structures and algorithms  

---

## 🏗️ Project Structure

```text
.
├── src/            # C++ source files
├── include/        # Header files
├── CMakeLists.txt  # CMake build configuration
├── vcpkg.json      # vcpkg dependencies
├── vcpkg-configuration.json
└── README.md
