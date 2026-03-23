#include "CamApp.h"
#include "imgui.h"
#include <string>
#include <vector>
#include <cmath>
#include <algorithm>

void updateMath(AppState& state) {
    if (!state.needsUpdate) return;

    std::vector<DataPoint> pts;
    pts.push_back({state.peakLift, 0.0}); // Peak lift is at 0 degrees

    for (const auto& in : state.standardInputs) {
        if (in.active && in.duration > 0 && in.lift < state.peakLift) {
            pts.push_back({in.lift, in.duration});
        }
    }

    // Add overrides from the predicted table
    for (const auto& pred : state.predictedTable) {
        if (pred.isDurationOverridden) {
            pts.push_back({pred.predictedLift, pred.userOverriddenDuration});
        }
    }

    // Anchor to 0 lift
    if (!pts.empty()) {
        std::sort(pts.begin(), pts.end(), [](const DataPoint& a, const DataPoint& b) {
            return a.duration < b.duration;
        });
        double lastDur = pts.back().duration;
        if (pts.back().lift > 0.001) {
            pts.push_back({0.0, lastDur + 30.0});
        }
        pts.push_back({0.0, 720.0});
    }

    state.spline.prepareSpline(pts);

    // Save previous overrides
    auto prevTable = state.predictedTable;
    state.predictedTable.clear();

    double step = 0.010;
    for (double l = step; l < state.peakLift; l += step) {
        // Find the duration for this lift. We can binary search the duration.
        double minD = 0;
        double maxD = 360; // Max half duration is 360
        double bestD = 0;
        for (int i = 0; i < 50; ++i) { // Simple binary search
            double mid = (minD + maxD) / 2.0;
            double liftAtMid = state.spline.getLiftAtAngle(mid);
            if (liftAtMid > l) {
                minD = mid; // Needs higher duration (lower lift)
            } else {
                maxD = mid; // Needs lower duration (higher lift)
            }
            bestD = mid;
        }
        double totalDuration = bestD * 4.0;

        AppState::PredictedPoint p;
        p.predictedLift = l;
        p.predictedDuration = totalDuration;

        // Restore override if existed
        for (const auto& prev : prevTable) {
            if (std::abs(prev.predictedLift - l) < 0.001) {
                if (prev.isDurationOverridden) {
                    p.isDurationOverridden = true;
                    p.userOverriddenDuration = prev.userOverriddenDuration;
                }
            }
        }
        state.predictedTable.push_back(p);
    }

    // Reverse it to be top-down (highest lift first)
    std::reverse(state.predictedTable.begin(), state.predictedTable.end());

    state.needsUpdate = false;
}

void renderUI(AppState& state) {
    ImGui::Begin("Camshaft Inputs");

    if (ImGui::InputDouble("Base Circle Dia. (in)", &state.baseRadius)) state.needsUpdate = true;
    if (ImGui::InputDouble("Lifter Dia. (in)", &state.lifterDia)) state.needsUpdate = true;
    if (ImGui::InputDouble("Lifter Crown Drop (in)", &state.crownDrop)) state.needsUpdate = true;
    if (ImGui::InputDouble("Peak Lift (in)", &state.peakLift)) state.needsUpdate = true;

    ImGui::Separator();

    ImGui::Columns(2, "tables_columns");
    ImGui::Text("Standard Durations");
    ImGui::BeginChild("StandardTable", ImVec2(0, 300), true);
    for (auto& in : state.standardInputs) {
        ImGui::PushID(&in);
        bool b = in.active;
        if (ImGui::Checkbox("##act", &b)) { in.active = b; state.needsUpdate = true; }
        ImGui::SameLine();
        ImGui::Text("@ %.3f\" : ", in.lift);
        ImGui::SameLine();
        float d = in.duration;
        ImGui::SetNextItemWidth(-1);
        if (ImGui::InputFloat("##dur", &d, 0, 0, "%.1f")) {
            in.duration = d;
            state.needsUpdate = true;
        }
        ImGui::PopID();
    }
    ImGui::EndChild();

    ImGui::NextColumn();

    ImGui::Text("Predicted Interpolated Durations (Every 0.010\" Lift)");
    ImGui::BeginChild("PredictedTable", ImVec2(0, 300), true);
    for (auto& p : state.predictedTable) {
        ImGui::PushID(&p);
        bool b = p.isDurationOverridden;
        if (ImGui::Checkbox("##ovr", &b)) {
            p.isDurationOverridden = b;
            if (b) p.userOverriddenDuration = p.predictedDuration;
            state.needsUpdate = true;
        }
        ImGui::SameLine();
        ImGui::Text("@ %.3f\" : ", p.predictedLift);
        ImGui::SameLine();

        ImGui::SetNextItemWidth(-1);
        if (p.isDurationOverridden) {
            float d = p.userOverriddenDuration;
            if (ImGui::InputFloat("##dur", &d, 0, 0, "%.1f")) {
                p.userOverriddenDuration = d;
                state.needsUpdate = true;
            }
        } else {
            ImGui::Text("%.1f (Predicted)", p.predictedDuration);
        }
        ImGui::PopID();
    }
    ImGui::EndChild();
    ImGui::Columns(1);

    if (ImGui::Button(state.isPlaying ? "Pause Animation" : "Play Animation")) {
        state.isPlaying = !state.isPlaying;
    }

    ImGui::End();
}
