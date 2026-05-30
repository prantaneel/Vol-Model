#pragma once

#include "Types.h"
#include "VolatilityModels.h"
#include <cmath>
#include <vector>

class VolatilityForecaster {
public:
    static VolatilityForecast forecastGARCH(
        const std::vector<double>& returns,
        const GARCHParams& params,
        int horizon = 10,
        int num_simulations = 1000) {
        
        VolatilityForecast forecast;
        forecast.horizon = horizon;
        
        auto cond_var = GARCH::conditionalVariance(returns, params);
        double current_var = cond_var.back();
        double long_run_var = params.omega / (1.0 - params.alpha - params.beta);
        
        // Calculate multi-step ahead forecasts
        for (int h = 1; h <= horizon; ++h) {
            double forecast_var = long_run_var;
            
            if (h == 1) {
                double last_ret = returns.back() - params.mu;
                forecast_var = params.omega + 
                              params.alpha * last_ret * last_ret + 
                              params.beta * current_var;
            } else {
                // Multi-step: converges to long-run variance
                double decay = std::pow(params.alpha + params.beta, h - 1);
                forecast_var = long_run_var * (1.0 - decay) + 
                              current_var * decay;
            }
            
            double forecast_vol = std::sqrt(std::max(0.0, forecast_var));
            forecast.forecasts.push_back(forecast_vol);
        }
        
        // Calculate confidence intervals (95%)
        double z_score = 1.96;
        for (int i = 0; i < horizon; ++i) {
            double margin = z_score * forecast.forecasts[i];
            forecast.confidence_lower.push_back(
                std::max(0.0, forecast.forecasts[i] - margin)
            );
            forecast.confidence_upper.push_back(
                forecast.forecasts[i] + margin
            );
        }
        
        return forecast;
    }
    
    static std::vector<double> forecastVolatilityPath(
        const std::vector<double>& returns,
        const GARCHParams& params,
        int horizon,
        int num_scenarios = 100) {
        
        auto cond_var = GARCH::conditionalVariance(returns, params);
        std::vector<double> expected_path(horizon);
        
        // Monte Carlo simulation of volatility paths
        for (int t = 0; t < horizon; ++t) {
            double sum_vol = 0.0;
            
            for (int s = 0; s < num_scenarios; ++s) {
                double var_t = cond_var.back();
                
                // Simulate forward
                for (int tau = 0; tau <= t; ++tau) {
                    double shock = (s % 2 == 0 ? 1.0 : -1.0) * 
                                  (0.001 + 0.01 * (tau / (double)(t+1)));
                    double ret = params.mu + shock;
                    
                    var_t = params.omega + 
                           params.alpha * ret * ret + 
                           params.beta * var_t;
                }
                
                sum_vol += std::sqrt(std::max(0.0, var_t));
            }
            
            expected_path[t] = sum_vol / num_scenarios;
        }
        
        return expected_path;
    }
};
