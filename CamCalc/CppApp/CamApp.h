#ifndef CAM_APP_H
#define CAM_APP_H

#include "CamMath.h"
#include <vector>
#include <string>

struct AppState {
    double baseRadius = 0.75; // 1.5 dia
    double lifterDia = 0.842;
    double crownDrop = 0.000;
    double peakLift = 0.500;

    // Original input table
    struct InputPoint {
        double lift;
        double duration;
        bool active = true;
    };
    std::vector<InputPoint> standardInputs = {
        {0.010, 250.0, true},
        {0.020, 240.0, true},
        {0.040, 220.0, true},
        {0.050, 200.0, true},
        {0.100, 150.0, true},
        {0.150, 100.0, true},
        {0.200, 80.0, true},
        {0.250, 60.0, true},
        {0.300, 40.0, true},
        {0.350, 30.0, true},
        {0.400, 20.0, true},
        {0.450, 10.0, true},
        {0.500, 0.0, true}
    };

    // Predicted 10 degree table
    struct PredictedPoint {
        double predictedLift; // Lift predicted at this degree
        double predictedDuration; // Duration predicted at every 0.010" lift (10 thou)
        double userOverriddenDuration;
        bool isDurationOverridden = false;
    };
    std::vector<PredictedPoint> predictedTable;

    CamMath spline;
    bool needsUpdate = true;

    double animationAngle = 0.0;
    bool isPlaying = false;
};

void renderUI(AppState& state);
void renderAnimation(AppState& state);
void updateMath(AppState& state);

#endif // CAM_APP_H
