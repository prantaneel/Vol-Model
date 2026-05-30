#pragma once

#include <vector>
#include <string>
#include <chrono>
#include <Eigen/Dense>

using MatrixXd = Eigen::MatrixXd;
using VectorXd = Eigen::VectorXd;

struct MarketData {
    std::vector<std::string> dates;
    std::vector<double> prices;
    std::vector<double> returns;  // log returns
    
    size_t size() const { return prices.size(); }
};

struct GARCHParams {
    double omega;   // constant term
    double alpha;   // ARCH coefficient
    double beta;    // GARCH coefficient
    double mu;      // mean return (optional)
    
    bool isValid() const {
        return omega > 0 && alpha >= 0 && beta >= 0 && (alpha + beta) < 1.0;
    }
};

struct SVIParams {
    double a;       // minimum variance
    double b;       // slope
    double rho;     // correlation parameter
    double m;       // moneyness center
    double sigma;   // volatility of volatility
};

struct VolatilityForecast {
    std::vector<double> forecasts;
    std::vector<double> confidence_lower;
    std::vector<double> confidence_upper;
    int horizon;
};
