#pragma once
#include <chrono>
#include <iomanip>
#include <sstream>
#include <string>

struct Clock {
    std::chrono::time_point<std::chrono::steady_clock> start_time;

    void start() {
        start_time = std::chrono::steady_clock::now();
    }

    double elapsed() {
        auto end_time = std::chrono::steady_clock::now();
        std::chrono::duration<double> duration = end_time - start_time;
        return duration.count();
    }

    std::string elapsed_str() {
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(3) << elapsed() << "s";
        return oss.str();
    }
};