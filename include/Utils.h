#pragma once

#include "Types.h"
#include <vector>
#include <cmath>
#include <numeric>
#include <algorithm>
#include <iostream>
#include <iomanip>

class Statistics {
public:
    static double mean(const std::vector<double>& data) {
        if (data.empty()) return 0.0;
        return std::accumulate(data.begin(), data.end(), 0.0) / data.size();
    }
    
    static double variance(const std::vector<double>& data) {
        if (data.empty()) return 0.0;
        double m = mean(data);
        double var = 0.0;
        for (double x : data) {
            var += (x - m) * (x - m);
        }
        return var / data.size();
    }
    
    static double stddev(const std::vector<double>& data) {
        return std::sqrt(variance(data));
    }
    
    static double skewness(const std::vector<double>& data) {
        if (data.size() < 3) return 0.0;
        double m = mean(data);
        double sd = stddev(data);
        if (sd == 0) return 0.0;
        
        double sum3 = 0.0;
        for (double x : data) {
            double z = (x - m) / sd;
            sum3 += z * z * z;
        }
        return sum3 / data.size();
    }
    
    static double kurtosis(const std::vector<double>& data) {
        if (data.size() < 4) return 0.0;
        double m = mean(data);
        double sd = stddev(data);
        if (sd == 0) return 0.0;
        
        double sum4 = 0.0;
        for (double x : data) {
            double z = (x - m) / sd;
            sum4 += z * z * z * z;
        }
        return sum4 / data.size() - 3.0;  // Excess kurtosis
    }
    
    static double autocorrelation(const std::vector<double>& data, int lag = 1) {
        if (data.size() <= lag) return 0.0;
        
        double m = mean(data);
        double cov = 0.0;
        double var = 0.0;
        
        for (size_t i = lag; i < data.size(); ++i) {
            double y1 = data[i] - m;
            double y0 = data[i - lag] - m;
            cov += y0 * y1;
            var += y0 * y0;
        }
        
        if (var == 0) return 0.0;
        return cov / var;
    }
};

class ReturnMetrics {
    
public:
    static double sharpeRatio(
        const std::vector<double>& returns,
        double risk_free_rate = 0.02 / 252) {  // daily risk-free rate
        
        if (returns.empty()) return 0.0;
        
        double mean_ret = Statistics::mean(returns);
        double vol = Statistics::stddev(returns);
        
        if (vol == 0) return 0.0;
        return (mean_ret - risk_free_rate) / vol;
    }
    
    static double maxDrawdown(const std::vector<double>& returns) {
        if (returns.empty()) return 0.0;
        
        std::vector<double> cumulative(returns.size());
        cumulative[0] = std::exp(returns[0]);
        
        for (size_t i = 1; i < returns.size(); ++i) {
            cumulative[i] = cumulative[i-1] * std::exp(returns[i]);
        }
        
        double max_dd = 0.0;
        double running_max = cumulative[0];
        
        for (double val : cumulative) {
            running_max = std::max(running_max, val);
            double dd = (running_max - val) / running_max;
            max_dd = std::max(max_dd, dd);
        }
        
        return max_dd;
    }
};

class OutputFormatter {
public:
    static void printVector(
        const std::string& name,
        const std::vector<double>& vec,
        int precision = 6,
        int limit = 10) {
        
        std::cout << "\n" << name << ":" << std::endl;
        std::cout << std::fixed << std::setprecision(precision);
        
        for (size_t i = 0; i < std::min(vec.size(), (size_t)limit); ++i) {
            std::cout << "  [" << i << "] = " << vec[i] << std::endl;
        }
        
        if (vec.size() > limit) {
            std::cout << "  ... (" << vec.size() - limit << " more)" << std::endl;
        }
    }
    
    static void printGARCHParams(const GARCHParams& params) {
        std::cout << "\n=== GARCH(1,1) Parameters ===" << std::endl;
        std::cout << std::fixed << std::setprecision(8);
        std::cout << "ω (omega):   " << params.omega << std::endl;
        std::cout << "α (alpha):   " << params.alpha << std::endl;
        std::cout << "β (beta):    " << params.beta << std::endl;
        std::cout << "μ (mu):      " << params.mu << std::endl;
        std::cout << "α + β:       " << (params.alpha + params.beta) << std::endl;
    }
};
