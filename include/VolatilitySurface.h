#pragma once

#include "Types.h"
#include <cmath>
#include <vector>

class VolatilitySurface {
public:
    // Stochastic Volatility Inspired (SVI) parametrization
    // Variance = a + b * (rho * (k - m) + sqrt((k - m)^2 + sigma^2))
    // where k is log-moneyness
    
    static double sviVariance(double moneyness, const SVIParams& params) {
        double km = moneyness - params.m;
        double term = params.rho * km + 
                     std::sqrt(km * km + params.sigma * params.sigma);
        return params.a + params.b * term;
    }
    
    static double sviVolatility(double moneyness, const SVIParams& params) {
        double var = sviVariance(moneyness, params);
        return std::sqrt(std::max(0.0, var));
    }
    
    static std::vector<double> surfaceSlice(
        const std::vector<double>& moneyness_grid,
        const SVIParams& params) {
        
        std::vector<double> vols;
        for (double k : moneyness_grid) {
            vols.push_back(sviVolatility(k, params));
        }
        return vols;
    }
    
    // Calibrate SVI parameters from observed vols
    static SVIParams calibrateFromVols(
        const std::vector<double>& moneyness,
        const std::vector<double>& observed_vols,
        const SVIParams& initial_guess = {0.01, 0.1, -0.5, 0.0, 0.3}) {
        
        // Simple calibration: minimize least squares error
        // In production, use NLopt for robust optimization
        
        SVIParams best = initial_guess;
        double best_error = calculateCalibrationError(
            moneyness, observed_vols, best);
        
        // Grid search for better initialization
        for (double b = 0.05; b < 0.5; b += 0.1) {
            for (double rho = -0.9; rho < 0.9; rho += 0.3) {
                SVIParams trial = initial_guess;
                trial.b = b;
                trial.rho = rho;
                
                double error = calculateCalibrationError(
                    moneyness, observed_vols, trial);
                
                if (error < best_error) {
                    best_error = error;
                    best = trial;
                }
            }
        }
        
        return best;
    }
    
    static double calculateCalibrationError(
        const std::vector<double>& moneyness,
        const std::vector<double>& observed_vols,
        const SVIParams& params) {
        
        double error = 0.0;
        
        for (size_t i = 0; i < moneyness.size(); ++i) {
            double model_vol = sviVolatility(moneyness[i], params);
            double diff = model_vol - observed_vols[i];
            error += diff * diff;
        }
        
        return error / moneyness.size();
    }
    
    // Surface evolution over time
    class Surface {
    public:
        std::vector<std::vector<double>> vols;
        std::vector<SVIParams> params_evolution;
        std::vector<double> times;
        std::vector<double> moneyness_grid;
        
        Surface(const std::vector<double>& mg) : moneyness_grid(mg) {}
        
        void addSlice(const SVIParams& params, double time) {
            params_evolution.push_back(params);
            times.push_back(time);
            
            std::vector<double> slice = surfaceSlice(moneyness_grid, params);
            vols.push_back(slice);
        }
        
        void printSummary() const {
            std::cout << "\n=== Volatility Surface ===" << std::endl;
            std::cout << "Time steps: " << times.size() << std::endl;
            std::cout << "Moneyness grid: " << moneyness_grid.size() << std::endl;
            
            if (!params_evolution.empty()) {
                std::cout << "\nSVI Parameters at first time:" << std::endl;
                std::cout << "  a (min var): " << params_evolution[0].a << std::endl;
                std::cout << "  b (slope): " << params_evolution[0].b << std::endl;
                std::cout << "  rho (correlation): " << params_evolution[0].rho << std::endl;
                std::cout << "  m (center): " << params_evolution[0].m << std::endl;
                std::cout << "  sigma (vol of vol): " << params_evolution[0].sigma << std::endl;
            }
        }
    };
};
