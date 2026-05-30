#pragma once

#include "Types.h"
#include <fstream>
#include <sstream>
#include <cmath>
#include <iomanip>

class DataLoader {
public:
    static MarketData loadCSV(const std::string& filepath) {
        MarketData data;
        std::ifstream file(filepath);
        
        if (!file.is_open()) {
            throw std::runtime_error("Could not open file: " + filepath);
        }
        
        std::string line;
        bool header = true;
        
        while (std::getline(file, line)) {
            if (header) {
                header = false;
                continue;  // Skip header row
            }
            
            std::istringstream iss(line);
            std::string date_str, price_str;
            
            // Parse CSV: Date, Price, ...
            if (std::getline(iss, date_str, ',') && 
                std::getline(iss, price_str, ',')) {
                try {
                    double price = std::stod(price_str);
                    data.dates.push_back(date_str);
                    data.prices.push_back(price);
                } catch (...) {
                    // Skip malformed lines
                    continue;
                }
            }
        }
        
        // Calculate log returns
        calculateReturns(data);
        
        return data;
    }
    
    static void calculateReturns(MarketData& data) {
        data.returns.clear();
        data.returns.push_back(0.0);  // First return is 0
        
        for (size_t i = 1; i < data.prices.size(); ++i) {
            double ret = std::log(data.prices[i] / data.prices[i-1]);
            data.returns.push_back(ret);
        }
    }
    
    static void printDataSummary(const MarketData& data) {
        std::cout << "=== Data Summary ===" << std::endl;
        std::cout << "Observations: " << data.size() << std::endl;
        std::cout << "Price range: " << *std::min_element(data.prices.begin(), data.prices.end())
                  << " - " << *std::max_element(data.prices.begin(), data.prices.end()) << std::endl;
        
        double mean_return = 0.0;
        for (double r : data.returns) mean_return += r;
        mean_return /= data.returns.size();
        
        double variance = 0.0;
        for (double r : data.returns) {
            variance += (r - mean_return) * (r - mean_return);
        }
        variance /= data.returns.size();
        double std_dev = std::sqrt(variance);
        
        std::cout << "Mean return: " << std::scientific << mean_return << std::endl;
        std::cout << "Std deviation: " << std_dev << std::endl;
        std::cout << "Annualized vol: " << std::defaultfloat << (std_dev * std::sqrt(252)) << std::endl;
    }
};
