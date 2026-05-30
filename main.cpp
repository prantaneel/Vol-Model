#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <iomanip>

// Include volatility library headers
#include "include/Types.h"
#include "include/DataLoader.h"
#include "include/VolatilityModels.h"
#include "include/Forecasting.h"
#include "include/VolatilitySurface.h"
#include "include/Utils.h"

void saveResults(
    const std::string& filename,
    const std::string& header,
    const std::vector<double>& data) {
    
    std::ofstream file(filename);
    file << header << "\n";
    
    std::streamsize old_precision = file.precision();
    file << std::fixed << std::setprecision(8);
    
    for (double val : data) {
        file << val << "\n";
    }
    
    file.close();
    std::cout << "Saved to " << filename << std::endl;
}

void saveForecast(
    const std::string& filename,
    const VolatilityForecast& forecast) {
    
    std::ofstream file(filename);
    file << "Horizon,Forecast,Lower_95%,Upper_95%\n";
    file << std::fixed << std::setprecision(8);
    
    for (int i = 0; i < forecast.horizon; ++i) {
        file << (i+1) << ","
             << forecast.forecasts[i] << ","
             << forecast.confidence_lower[i] << ","
             << forecast.confidence_upper[i] << "\n";
    }
    
    file.close();
    std::cout << "Saved forecast to " << filename << std::endl;
}

int main() {
    try {
        std::cout << "====== Volatility Modeling Library ======\n" << std::endl;
        
        // ============= PHASE 1: Data Ingestion =============
        std::cout << "[PHASE 1] Loading and processing market data...\n" << std::endl;
        
        MarketData data = DataLoader::loadCSV("SPY.csv");
        DataLoader::printDataSummary(data);
        
        // ============= PHASE 2: Historical Volatility =============
        std::cout << "\n[PHASE 2] Computing historical volatility...\n" << std::endl;
        
        double hist_vol = HistoricalVolatility::calculate(data.returns);
        double annualized_vol = hist_vol * std::sqrt(252);
        
        std::cout << "Daily volatility: " << std::scientific << hist_vol << std::endl;
        std::cout << "Annualized volatility: " << std::defaultfloat << annualized_vol << std::endl;
        
        // Rolling volatility
        std::vector<double> rolling_vol = 
            HistoricalVolatility::rollingVolatility(data.returns, 10);
        
        // Save rolling volatility
        saveResults("output/rolling_volatility.csv", 
                   "Rolling_Vol_10d", rolling_vol);
        
        // ============= PHASE 3: GARCH Modeling =============
        std::cout << "\n[PHASE 3] Calibrating GARCH(1,1) model...\n" << std::endl;
        
        // Initial guess for GARCH parameters
        GARCHParams initial = {0.0001, 0.1, 0.85, 0.0};
        
        // In production, use NLopt for optimization
        // For now, use the initial parameters as calibrated value
        GARCHParams garch_params = initial;
        
        // Verify stationarity
        if (garch_params.isValid()) {
            std::cout << "GARCH parameters are valid (stationary)." << std::endl;
        } else {
            std::cout << "WARNING: Parameters may not satisfy stationarity." << std::endl;
        }
        
        OutputFormatter::printGARCHParams(garch_params);
        
        // Compute conditional volatility
        std::vector<double> cond_vol = 
            GARCH::conditionalVolatility(data.returns, garch_params);
        
        saveResults("output/conditional_volatility.csv",
                   "Conditional_Vol", cond_vol);
        
        // Likelihood evaluation
        double ll = GARCH::likelihood(data.returns, garch_params);
        std::cout << "\nLog-likelihood (per observation): " << ll << std::endl;
        
        // ============= PHASE 4: Volatility Forecasting =============
        std::cout << "\n[PHASE 4] Forecasting volatility (10-day horizon)...\n" << std::endl;
        
        int forecast_horizon = 10;
        VolatilityForecast forecast = 
            VolatilityForecaster::forecastGARCH(data.returns, garch_params, forecast_horizon);
        
        std::cout << "Volatility Forecast (daily):" << std::endl;
        std::cout << std::fixed << std::setprecision(6);
        for (int i = 0; i < forecast_horizon; ++i) {
            std::cout << "  Day " << (i+1) << ": " << forecast.forecasts[i]
                      << " [" << forecast.confidence_lower[i] 
                      << " - " << forecast.confidence_upper[i] << "]" << std::endl;
        }
        
        saveForecast("output/volatility_forecast.csv", forecast);
        
        // ============= PHASE 5: Volatility Surface Modeling =============
        std::cout << "\n[PHASE 5] Constructing volatility surface...\n" << std::endl;
        
        // Create moneyness grid (-2 to +2 standard deviations)
        std::vector<double> moneyness_grid;
        for (double k = -2.0; k <= 2.0; k += 0.2) {
            moneyness_grid.push_back(k);
        }
        
        // Construct volatility surface across time
        VolatilitySurface::Surface surface(moneyness_grid);
        
        // SVI parameters that evolve over time
        SVIParams svi_initial = {
            0.01,      // a: minimum variance
            0.05,      // b: slope
            -0.4,      // rho: correlation (negative for skew)
            0.0,       // m: center at ATM
            0.3        // sigma: volatility of volatility
        };
        
        // Simulate surface evolution (simplified: constant for now)
        for (int t = 0; t < 5; ++t) {
            SVIParams svi = svi_initial;
            // In production, calibrate from market data at each time
            svi.a += 0.001 * t;  // Slight evolution
            surface.addSlice(svi, (double)t);
        }
        
        surface.printSummary();
        
        // Save surface slices
        std::ofstream surf_file("output/volatility_surface.csv");
        surf_file << "Moneyness";
        for (size_t t = 0; t < surface.times.size(); ++t) {
            surf_file << ",T" << t;
        }
        surf_file << "\n" << std::fixed << std::setprecision(8);
        
        for (size_t i = 0; i < moneyness_grid.size(); ++i) {
            surf_file << moneyness_grid[i];
            for (size_t t = 0; t < surface.vols.size(); ++t) {
                surf_file << "," << surface.vols[t][i];
            }
            surf_file << "\n";
        }
        surf_file.close();
        std::cout << "Saved volatility surface to output/volatility_surface.csv" << std::endl;
        
        // ============= PHASE 6: Risk Metrics =============
        std::cout << "\n[PHASE 6] Computing risk metrics...\n" << std::endl;
        
        double sharpe = ReturnMetrics::sharpeRatio(data.returns);
        double max_dd = ReturnMetrics::maxDrawdown(data.returns);
        double skew = Statistics::skewness(data.returns);
        double kurt = Statistics::kurtosis(data.returns);
        
        std::cout << "Sharpe Ratio: " << sharpe << std::endl;
        std::cout << "Maximum Drawdown: " << std::fixed << std::setprecision(4) 
                  << (max_dd * 100) << "%" << std::endl;
        std::cout << "Skewness: " << std::defaultfloat << skew << std::endl;
        std::cout << "Excess Kurtosis: " << kurt << std::endl;
        
        // ============= Summary Report =============
        std::cout << "\n====== Analysis Complete ======\n" << std::endl;
        std::cout << "Output files generated:" << std::endl;
        std::cout << "  - output/rolling_volatility.csv" << std::endl;
        std::cout << "  - output/conditional_volatility.csv" << std::endl;
        std::cout << "  - output/volatility_forecast.csv" << std::endl;
        std::cout << "  - output/volatility_surface.csv" << std::endl;
        
        return 0;
        
    } catch (const std::exception& e) {
        std::cerr << "ERROR: " << e.what() << std::endl;
        return 1;
    }
}
