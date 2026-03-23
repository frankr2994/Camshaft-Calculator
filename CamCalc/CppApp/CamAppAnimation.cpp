#include "CamApp.h"
#include "imgui.h"
#include "implot.h"
#include <cmath>
#include <iostream>
#include <limits>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

void renderAnimation(AppState& state) {
    if (state.isPlaying) {
        state.animationAngle += ImGui::GetIO().DeltaTime * 60.0 * 0.025;
        if (state.animationAngle >= 360.0) state.animationAngle -= 360.0;
    }

    // Fill the available space
    ImVec2 available_size = ImGui::GetContentRegionAvail();

    // Split into Animation (top) and Graph (bottom)
    // Or left-right if wide
    bool vertical_split = available_size.x < available_size.y;

    if (!vertical_split) {
        ImGui::Columns(2, "anim_graph_cols", true);
        ImGui::SetColumnWidth(0, available_size.x / 2.0f);
    }

    ImVec2 canvas_size = ImGui::GetContentRegionAvail();
    if (vertical_split) {
        canvas_size.y = available_size.y / 2.0f;
    } else {
        canvas_size.y = available_size.y;
    }

    // Make canvas square-ish for the animation
    float side = std::min(canvas_size.x, canvas_size.y);
    ImVec2 anim_size(side, side);

    ImGui::Text("Animation");

    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    ImVec2 p = ImGui::GetCursorScreenPos();

    float w = anim_size.x;
    float h = anim_size.y;
    float cx = p.x + w / 2;
    float cy = p.y + h / 2 + 60;
    float scale = w * 0.35; // Scale based on window width

    draw_list->AddRectFilled(p, ImVec2(p.x + w, p.y + h), IM_COL32(240, 240, 240, 255));

    if (state.spline.x.size() < 3) {
        draw_list->AddText(ImVec2(cx - 100, cy - 60), IM_COL32(100, 100, 100, 255), "Enter peak lift and 3+ duration points");
    } else {
        float lifterR = (state.lifterDia / 2.0) * scale;

        double Rc_inches = std::numeric_limits<double>::infinity();
        if (state.crownDrop > 0.0) {
            double r_in = state.lifterDia / 2.0;
            Rc_inches = (r_in * r_in + state.crownDrop * state.crownDrop) / (2.0 * state.crownDrop);
        }
        double Rc = Rc_inches * scale;

        double maxLobeY = -999.0;
        double contactX = 0;
        double maxContactOffset_in = 0;

        double A = state.animationAngle * M_PI / 180.0;
        double cosA = std::cos(A);
        double sinA = std::sin(A);

        for (int i = 0; i < 360; i += 1) {
            double theta = (i <= 180 ? i : i - 360);
            double lift = state.spline.getLiftAtAngle(theta);
            double rad = theta * M_PI / 180.0;
            double Rb = state.baseRadius;
            double Lprime = state.spline.getLiftDerivative(theta);

            double actualContactOffset_in = std::abs(Lprime);
            if (Rc_inches != std::numeric_limits<double>::infinity()) {
                actualContactOffset_in = std::abs(Lprime) * (Rc_inches / (Rc_inches + Rb + lift));
            }
            if (actualContactOffset_in > maxContactOffset_in) maxContactOffset_in = actualContactOffset_in;

            double maxLprime = (state.lifterDia / 2.0) * 1.1;
            if (Lprime > maxLprime) Lprime = maxLprime;
            if (Lprime < -maxLprime) Lprime = -maxLprime;

            double radFromNose = std::abs(rad);
            if (radFromNose < M_PI / 2.0) {
                double maxLprimeUndercut = (Rb + lift) * std::tan(radFromNose);
                if (Lprime < -maxLprimeUndercut) Lprime = -maxLprimeUndercut;
                if (Lprime > maxLprimeUndercut) Lprime = maxLprimeUndercut;
            }

            double camX = ((Rb + lift) * std::sin(rad) + Lprime * std::cos(rad)) * scale;
            double camY = -((Rb + lift) * std::cos(rad) - Lprime * std::sin(rad)) * scale;

            double x_g = camX * cosA - camY * sinA;
            double y_g = camX * sinA + camY * cosA;

            double upY = -y_g;

            if (std::abs(x_g) <= lifterR) {
                double localDrop = 0;
                if (Rc != std::numeric_limits<double>::infinity()) {
                    double val = Rc * Rc - x_g * x_g;
                    if (val > 0) localDrop = Rc - std::sqrt(val);
                }
                double effectivePushY = upY - localDrop;
                if (effectivePushY > maxLobeY) {
                    maxLobeY = effectivePushY;
                    contactX = x_g;
                }
            }
        }

        double lifterBottomY = cy - maxLobeY;
        double lifterWidth = state.lifterDia * scale;
        double lifterHeight = 200.0;

        // Draw Cam
        std::vector<ImVec2> camPoints;
        for (int i = 0; i < 360; i += 1) {
            double theta = (i <= 180 ? i : i - 360);
            double L = state.spline.getLiftAtAngle(theta);
            double rad = theta * M_PI / 180.0;
            double Rb = state.baseRadius;
            double Lprime = state.spline.getLiftDerivative(theta);

            double maxLprime = (state.lifterDia / 2.0) * 1.1;
            if (Lprime > maxLprime) Lprime = maxLprime;
            if (Lprime < -maxLprime) Lprime = -maxLprime;

            double radFromNose = std::abs(rad);
            if (radFromNose < M_PI / 2.0) {
                double maxLprimeUndercut = (Rb + L) * std::tan(radFromNose);
                if (Lprime < -maxLprimeUndercut) Lprime = -maxLprimeUndercut;
                if (Lprime > maxLprimeUndercut) Lprime = maxLprimeUndercut;
            }

            double camX = ((Rb + L) * std::sin(rad) + Lprime * std::cos(rad)) * scale;
            double camY = -((Rb + L) * std::cos(rad) - Lprime * std::sin(rad)) * scale;

            double rotatedX = camX * cosA - camY * sinA;
            double rotatedY = camX * sinA + camY * cosA;

            camPoints.push_back(ImVec2(cx + rotatedX, cy + rotatedY));
        }

        draw_list->AddConvexPolyFilled(camPoints.data(), camPoints.size(), IM_COL32(180, 180, 180, 255));
        draw_list->AddPolyline(camPoints.data(), camPoints.size(), IM_COL32(50, 50, 50, 255), ImDrawFlags_Closed, 2.0f);

        // Shaft
        draw_list->AddCircleFilled(ImVec2(cx, cy), 25, IM_COL32(80, 80, 80, 255));
        draw_list->AddCircle(ImVec2(cx, cy), 25, IM_COL32(30, 30, 30, 255));

        // Lifter
        std::vector<ImVec2> lifterPoints;
        lifterPoints.push_back(ImVec2(cx - lifterWidth/2, lifterBottomY - lifterHeight));
        lifterPoints.push_back(ImVec2(cx + lifterWidth/2, lifterBottomY - lifterHeight));

        if (Rc == std::numeric_limits<double>::infinity()) {
            lifterPoints.push_back(ImVec2(cx + lifterWidth/2, lifterBottomY));
            lifterPoints.push_back(ImVec2(cx - lifterWidth/2, lifterBottomY));
        } else {
            for (double x = lifterWidth/2; x >= -lifterWidth/2; x -= 2.0) {
                double val = Rc * Rc - x * x;
                double drop = (val > 0) ? Rc - std::sqrt(val) : 0;
                lifterPoints.push_back(ImVec2(cx + x, lifterBottomY - drop));
            }
        }

        draw_list->AddConvexPolyFilled(lifterPoints.data(), lifterPoints.size(), IM_COL32(200, 200, 200, 255));
        draw_list->AddPolyline(lifterPoints.data(), lifterPoints.size(), IM_COL32(50, 50, 50, 255), ImDrawFlags_Closed, 2.0f);

        // Contact point
        double actualContactY = lifterBottomY;
        if (Rc != std::numeric_limits<double>::infinity()) {
            double val = Rc * Rc - contactX * contactX;
            actualContactY = lifterBottomY - ((val > 0) ? Rc - std::sqrt(val) : 0);
        }
        draw_list->AddCircleFilled(ImVec2(cx + contactX, actualContactY), 5, IM_COL32(255, 0, 0, 255));

        // Readouts
        double currentLift = (maxLobeY / scale) - state.baseRadius;
        currentLift = std::max(0.0, currentLift);
        char liftStr[64];
        snprintf(liftStr, sizeof(liftStr), "Lift: %.3f\"", currentLift);
        draw_list->AddText(ImVec2(p.x + 10, p.y + 10), IM_COL32(0, 0, 0, 255), liftStr);

        char minDiaStr[64];
        snprintf(minDiaStr, sizeof(minDiaStr), "Min Req Dia: %.3f\"", maxContactOffset_in * 2.0);
        draw_list->AddText(ImVec2(p.x + 10, p.y + 30), IM_COL32(0, 0, 0, 255), minDiaStr);
    }

    // Invisible dummy to advance cursor
    ImGui::Dummy(anim_size);

    if (!vertical_split) {
        ImGui::NextColumn();
    }

    // Graph
    ImGui::Text("Lift Profile Graph");
    ImVec2 plot_size = ImGui::GetContentRegionAvail();
    if (vertical_split) {
        plot_size.y = std::max(100.0f, plot_size.y);
    }

    if (ImPlot::BeginPlot("Cam Profile", plot_size)) {
        ImPlot::SetupAxes("Cam Degrees", "Lift (in)", ImPlotAxisFlags_None, ImPlotAxisFlags_None);

        std::vector<double> xs, ys, vels;
        for (int i = -90; i <= 90; ++i) {
            xs.push_back(i);
            ys.push_back(state.spline.getLiftAtAngle(i));
            vels.push_back(state.spline.getLiftDerivative(i)); // velocity curve
        }

        ImPlot::PlotLine("Lift", xs.data(), ys.data(), xs.size());
        ImPlotSpec specVel;
        specVel.LineColor = ImVec4(1, 0, 0, 0.5f);
        ImPlot::PlotLine("Velocity/Offset", xs.data(), vels.data(), xs.size(), specVel);

        // Points
        std::vector<double> px, py;
        for (const auto& in : state.standardInputs) {
            if (in.active && in.duration > 0 && in.lift < state.peakLift) {
                px.push_back(in.duration / 4.0); py.push_back(in.lift);
                px.push_back(-in.duration / 4.0); py.push_back(in.lift);
            }
        }
        px.push_back(0); py.push_back(state.peakLift);

        ImPlotSpec specScatter;
        specScatter.Marker = ImPlotMarker_Circle;
        ImPlot::PlotScatter("Input Points", px.data(), py.data(), px.size(), specScatter);

        ImPlot::EndPlot();
    }

    if (!vertical_split) {
        ImGui::Columns(1);
    }
}