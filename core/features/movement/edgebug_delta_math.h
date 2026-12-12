#pragma once
#include <algorithm>
#include <cmath>

namespace n_edgebug_delta {
inline double normalize(double yaw) { return std::remainder(yaw,360.0); }
// Exact integration of a rate-limited exponential: frame-rate independent,
// short-arc across +/-180, and it cannot overshoot a stationary target.
inline double follow(double yaw,double target,double seconds,double speed) {
    if(!std::isfinite(yaw)||!std::isfinite(target)||!std::isfinite(seconds)||!std::isfinite(speed)||seconds<=0) return yaw;
    speed=std::clamp(speed,1.0,1440.0);
    constexpr double response=12.0;
    const double error=normalize(target-yaw), magnitude=std::fabs(error), threshold=speed/response;
    double left=magnitude;
    if(left>threshold) {
        const double cruise=(std::min)(seconds,(left-threshold)/speed);
        left-=speed*cruise; seconds-=cruise;
    }
    left*=std::exp(-response*seconds);
    return normalize(yaw+std::copysign(magnitude-left,error));
}
}
