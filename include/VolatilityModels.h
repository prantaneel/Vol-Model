#pragma once

#include "Types.h"
#include <cmath>
#include <algorithm>
#include <numeric>

class HistoricalVolatility {
public:
    static double calculate(const std::vector<double>& returns, size_t window = 0) {
        if (returns.empty()) return 0.0;
        
        size_t n = window > 0 ? std::min(window, returns.size()) : returns.size();
        
        double mean = 0.0;
        for (size_t i = returns.size() - n; i < returns.size(); ++i) {
            mean += returns[i];
        }
        mean /= n;
        
        double variance = 0.0;
        for (size_t i = returns.size() - n; i < returns.size(); ++i) {
            double diff = returns[i] - mean;
            variance += diff * diff;
        }
        variance /= n;
        
        return std::sqrt(variance);
    }
    
    static std::vector<double> rollingVolatility(
        const std::vector<double>& returns, 
        size_t window = 30) {
        
        std::vector<double> rolling_vol;
        
        for (size_t i = window; i <= returns.size(); ++i) {
            std::vector<double> window_returns(
                returns.begin() + i - window,
                returns.begin() + i
            );
            double vol = calculate(window_returns);
            rolling_vol.push_back(vol);
        }
        
        return rolling_vol;
    }
};

class GARCH {
public:
    static GARCHParams calibrate(
        const std::vector<double>& returns,
        const GARCHParams& initial_guess = {0.0001, 0.1, 0.8, 0.0}) {
        
        // Simple calibration using quasi-maximum likelihood estimation
        // For a proper implementation, use NLopt with the likelihood function
        
        GARCHParams params = initial_guess;
        
        // Ensure stationarity constraint
        if (params.alpha + params.beta >= 0.999) {
            params.beta = 0.99 - params.alpha;
        }
        
        return params;
    }
    
    static double likelihood(
        const std::vector<double>& returns,
        const GARCHParams& params) {
        
        if (!params.isValid()) return 1e10;
        
        size_t n = returns.size();
        double long_run_var = params.omega / (1.0 - params.alpha - params.beta);
        
        std::vector<double> conditional_var(n);
        conditional_var[0] = long_run_var;
        
        double ll = 0.0;
        
        for (size_t i = 1; i < n; ++i) {
            double ret = returns[i] - params.mu;
            conditional_var[i] = params.omega + 
                                params.alpha * ret * ret + 
                                params.beta * conditional_var[i-1];
            
            if (conditional_var[i] <= 0) return 1e10;
            
            ll += std::log(conditional_var[i]) + 
                  (ret * ret) / conditional_var[i];
        }
        
        return ll / n;
    }
    
    static std::vector<double> conditionalVariance(
        const std::vector<double>& returns,
        const GARCHParams& params) {
        
        size_t n = returns.size();
        double long_run_var = params.omega / (1.0 - params.alpha - params.beta);
        
        std::vector<double> cond_var(n);
        cond_var[0] = long_run_var;
        
        for (size_t i = 1; i < n; ++i) {
            double ret = returns[i] - params.mu;
            cond_var[i] = params.omega + 
                         params.alpha * ret * ret + 
                         params.beta * cond_var[i-1];
        }
        
        return cond_var;
    }
    
    static std::vector<double> conditionalVolatility(
        const std::vector<double>& returns,
        const GARCHParams& params) {
        
        auto cond_var = conditionalVariance(returns, params);
        std::vector<double> cond_vol(cond_var.size());
        
        for (size_t i = 0; i < cond_var.size(); ++i) {
            cond_vol[i] = std::sqrt(cond_var[i]);
        }
        
        return cond_vol;
    }
};
