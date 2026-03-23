#pragma once

#include <vector>
#include <cmath>
#include <algorithm>

struct DataPoint {
    double lift;
    double duration;
};

class CamMath {
public:
    std::vector<double> x;
    std::vector<double> y;
    std::vector<double> m; // Slopes

    void prepareSpline(std::vector<DataPoint>& rawPoints) {
        if (rawPoints.empty()) return;

        // Sort by duration ascending
        std::sort(rawPoints.begin(), rawPoints.end(), [](const DataPoint& a, const DataPoint& b) {
            return a.duration < b.duration;
        });

        int n = rawPoints.size();
        x.resize(n);
        y.resize(n);
        m.resize(n, 0.0);

        for (int i = 0; i < n; i++) {
            x[i] = rawPoints[i].duration / 4.0;
            y[i] = rawPoints[i].lift;
        }

        if (n < 2) return;

        std::vector<double> secants(n - 1);
        for (int i = 0; i < n - 1; i++) {
            double dx = x[i+1] - x[i];
            if (dx == 0) dx = 1e-9;
            secants[i] = (y[i+1] - y[i]) / dx;
        }

        for (int i = 1; i < n - 1; i++) {
            m[i] = (secants[i-1] + secants[i]) / 2.0;
            if (secants[i-1] * secants[i] <= 0) m[i] = 0.0;
        }
        m[0] = 0.0;
        m[n-1] = 0.0;
    }

    double getLiftAtAngle(double deg) {
        double absDeg = std::abs(deg);
        if (x.empty() || absDeg > x.back()) return 0.0;

        int i = 0;
        int n = x.size();
        while (i < n - 1 && absDeg > x[i+1]) i++;
        if (i >= n - 1) return 0.0;

        double h = x[i+1] - x[i];
        if (h == 0) h = 1e-9;
        double t = (absDeg - x[i]) / h;
        double t2 = t * t;
        double t3 = t2 * t;

        double h00 = 2.0*t3 - 3.0*t2 + 1.0;
        double h10 = t3 - 2.0*t2 + t;
        double h01 = -2.0*t3 + 3.0*t2;
        double h11 = t3 - t2;

        return h00 * y[i] + h10 * h * m[i] + h01 * y[i+1] + h11 * h * m[i+1];
    }

    double getLiftDerivative(double deg) {
        double absDeg = std::abs(deg);
        if (x.empty() || absDeg > x.back()) return 0.0;

        int i = 0;
        int n = x.size();
        while (i < n - 1 && absDeg > x[i+1]) i++;
        if (i >= n - 1) return 0.0;

        double h = x[i+1] - x[i];
        if (h == 0) h = 1e-9;
        double t = (absDeg - x[i]) / h;
        double t2 = t * t;

        double h00p = 6.0*t2 - 6.0*t;
        double h10p = 3.0*t2 - 4.0*t + 1.0;
        double h01p = -6.0*t2 + 6.0*t;
        double h11p = 3.0*t2 - 2.0*t;

        double dpdt = h00p * y[i] + h10p * h * m[i] + h01p * y[i+1] + h11p * h * m[i+1];
        double deriv = (dpdt / h) / (M_PI / 180.0);
        return deg < 0 ? -deriv : deriv;
    }
};