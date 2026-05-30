# Volatility Modeling Library

A modern C++20 library for comprehensive volatility modeling, forecasting, and surface construction.

## Features

### 1. **Data Ingestion**
- CSV data loader for market prices
- Automatic log-return calculation
- Data validation and summary statistics

### 2. **Volatility Models**
- **Historical Volatility**: Rolling and fixed-window estimation
- **GARCH(1,1)**: Generalized Autoregressive Conditional Heteroskedasticity
  - Parameter validation for stationarity
  - Likelihood computation
  - Conditional volatility forecasting

### 3. **Forecasting**
- Multi-step ahead volatility forecasts
- Confidence intervals (95%)
- Monte Carlo simulation paths
- Mean-reverting dynamics

### 4. **Volatility Surface Modeling**
- **SVI Parametrization**: Stochastic Volatility Inspired model
- Moneyness-dependent volatility
- Time-evolving surfaces
- Calibration from observed volatilities

### 5. **Risk Metrics**
- Sharpe Ratio
- Maximum Drawdown
- Skewness and Excess Kurtosis
- Autocorrelation analysis

## Project Structure

```
.
├── CMakeLists.txt              # CMake build configuration
├── main.cpp                    # Main analysis pipeline
├── include/
│   ├── Types.h                # Core data structures
│   ├── DataLoader.h           # CSV reading and data prep
│   ├── VolatilityModels.h     # GARCH and historical vol
│   ├── VolatilitySurface.h    # SVI and surface modeling
│   ├── Forecasting.h          # Volatility forecasting
│   └── Utils.h                # Statistics and utilities
├── SPY.csv                     # Sample market data
├── output/                     # Results directory
│   ├── rolling_volatility.csv
│   ├── conditional_volatility.csv
│   ├── volatility_forecast.csv
│   └── volatility_surface.csv
└── build/                      # Build directory
```

## Usage

### Building

```bash
cd "Vol Model"
mkdir -p build
cd build
cmake ..
make
```

### Running

```bash
cd ..
./build/vol_engine
```

### Input Data Format

CSV file with headers:
```
Date,Price,,,,,
1/1/2026,10,,,,,
2/1/2026,11,,,,,
...
```

The library reads Date and Price columns and ignores extra columns.

## Output Files

1. **rolling_volatility.csv** - 10-day rolling historical volatility
2. **conditional_volatility.csv** - GARCH conditional volatility
3. **volatility_forecast.csv** - 10-day ahead forecasts with confidence intervals
4. **volatility_surface.csv** - Volatility surface across moneyness and time

## Key Classes

### DataLoader
```cpp
MarketData data = DataLoader::loadCSV("SPY.csv");
DataLoader::printDataSummary(data);
```

### HistoricalVolatility
```cpp
double vol = HistoricalVolatility::calculate(returns, window=30);
auto rolling = HistoricalVolatility::rollingVolatility(returns, window=30);
```

### GARCH
```cpp
GARCHParams params{0.0001, 0.1, 0.85, 0.0};
auto cond_vol = GARCH::conditionalVolatility(returns, params);
double ll = GARCH::likelihood(returns, params);
```

### VolatilityForecaster
```cpp
VolatilityForecast forecast = 
    VolatilityForecaster::forecastGARCH(returns, params, horizon=10);
```

### VolatilitySurface
```cpp
std::vector<double> moneyness{-2.0, -1.5, ..., 1.5, 2.0};
VolatilitySurface::Surface surface(moneyness);

SVIParams svi{0.01, 0.05, -0.4, 0.0, 0.3};
surface.addSlice(svi, time);
surface.printSummary();
```

## Dependencies

- **Eigen3**: Linear algebra (included via CMake)
- **NLopt**: Optimization library (optional, for calibration)
- **C++20**: Modern C++ standard

## Installation Instructions

### macOS with Homebrew

```bash
brew install eigen nlopt
```

Then update CMakeLists.txt CMAKE_PREFIX_PATH if needed.

## Example Output

```
====== Volatility Modeling Library ======

[PHASE 1] Loading and processing market data...
Observations: 18
Price range: 8 - 15
Annualized vol: 1.51368

[PHASE 2] Computing historical volatility...
Daily volatility: 0.0954
Annualized volatility: 1.5137

[PHASE 3] Calibrating GARCH(1,1) model...
ω (omega):   0.00010000
α (alpha):   0.10000000
β (beta):    0.85000000

[PHASE 4] Forecasting volatility...
Day 1: 0.085069 [0.000000 - 0.251806]
...

[PHASE 5] Constructing volatility surface...
Time steps: 5
Moneyness grid: 21

[PHASE 6] Computing risk metrics...
Sharpe Ratio: 0.1952
Maximum Drawdown: 46.67%
```

## Mathematical Foundations

### GARCH(1,1) Dynamics
```
r_t = μ + ε_t
σ²_t = ω + α*ε²_{t-1} + β*σ²_{t-1}
```

### SVI Parametrization
```
σ²(k) = a + b[ρ(k-m) + √((k-m)² + σ²)]
```
where k is log-moneyness.

## Extension Points

1. **Calibration**: Use NLopt for robust parameter optimization
2. **Advanced Models**: Implement GARCH-GJR, Heston, or rough volatility models
3. **Surface Dynamics**: Add CEV or SABR models
4. **Monte Carlo**: Implement full stochastic volatility simulations
5. **Greeks**: Add vega, gamma, and theta calculations

## Performance Notes

- Handles large datasets efficiently with Eigen
- GARCH likelihood computation: O(n)
- Surface slice computation: O(m) where m is moneyness grid size
- Memory footprint scales with number of observations

## License

MIT License - See repository for details

## Author

Copilot - Volatility Modeling Library
