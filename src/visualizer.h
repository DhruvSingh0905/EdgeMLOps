#pragma once
#include "diagnostics.h" 
#include <iostream>
#include <string>
#include <vector>
#include <iomanip>

#define C_RESET  "\033[0m"
#define C_RED    "\033[31m"
#define C_BG_RED "\033[41m"
#define C_GREEN  "\033[32m"
#define C_YELLOW "\033[33m"
#define C_BLUE   "\033[34m"
#define C_CYAN   "\033[36m"
#define C_WHITE  "\033[37m"
#define C_BOLD   "\033[1m"
#define C_BLINK  "\033[5m"

class Visualizer {
public:
    static void ClearScreen() { std::cout << "\033[2J\033[1;1H"; }
    static void MoveTo(int row, int col) { std::cout << "\033[" << row << ";" << col << "H"; }

    static std::string DrawBar(float value, float max, int width, std::string color) {
        float ratio = value / max;
        if (ratio > 1.0f) ratio = 1.0f;
        if (ratio < 0.0f) ratio = 0.0f;
        int fill_len = static_cast<int>(ratio * width);
        std::string bar = "[";
        bar += color;
        for (int i = 0; i < width; ++i) {
            if (i < fill_len) bar += "|"; else bar += ".";
        }
        bar += C_RESET;
        bar += "]";
        return bar;
    }

    static void DrawBox(int x, int y, int w, int h, std::string title) {
        MoveTo(y, x);
        std::cout << C_CYAN << "+" << std::string(w - 2, '-') << "+" << C_RESET;
        MoveTo(y, x + 2);
        std::cout << C_BOLD << " " << title << " " << C_RESET;
        for (int i = 1; i < h - 1; ++i) {
            MoveTo(y + i, x);
            std::cout << C_CYAN << "|" << std::string(w - 2, ' ') << "|" << C_RESET;
        }
        MoveTo(y + h - 1, x);
        std::cout << C_CYAN << "+" << std::string(w - 2, '-') << "+" << C_RESET;
    }

    static void DrawHeader() {
        MoveTo(1, 1);
        std::cout << C_BOLD << C_BLUE << "SENTINEL // EDGE ANOMALY DETECTOR // v2.3" << C_RESET;
        MoveTo(2, 1);
        std::cout << "Target: JLTV-42 | Model: AutoEncoder-V1 | Status: ONLINE" << std::endl;
        std::cout << std::string(60, '=') << std::endl;
    }

    static void DrawAlertModal(const IncidentReport& report) {
        // Modal logic remains similar but centered
        int x = 5, y = 8, w = 50, h = 14;
        MoveTo(y, x); std::cout << C_RED << C_BOLD << "+" << std::string(w - 2, '=') << "+" << C_RESET;
        for(int i=1; i<h-1; ++i) { MoveTo(y+i, x); std::cout << C_RED << C_BOLD << "|" << std::string(w - 2, ' ') << "|" << C_RESET; }
        MoveTo(y+h-1, x); std::cout << C_RED << C_BOLD << "+" << std::string(w - 2, '=') << "+" << C_RESET;

        MoveTo(y+1, x+2); std::cout << C_BG_RED << C_BOLD << C_WHITE << "  !!! PHYSICS VIOLATION !!!  " << C_RESET;
        MoveTo(y+3, x+4); std::cout << "SUSPECT  : " << C_YELLOW << report.root_cause << C_RESET;
        MoveTo(y+4, x+4); std::cout << "SEVERITY : " << C_RED << std::fixed << std::setprecision(4) << report.severity_score << C_RESET;
        MoveTo(y+6, x+4); std::cout << "LAST KNOWN STATE:" << C_RESET;
        MoveTo(y+7, x+6); std::cout << "Val: " << report.snap_val;
        MoveTo(y+8, x+6); std::cout << "RPM: " << (int)report.snap_rpm;
        MoveTo(y+11, x+8); std::cout << C_BLINK << C_RED << "REC: " << report.recommendation << C_RESET;
        MoveTo(y+13, x+4); std::cout << C_WHITE << C_BOLD << "[ PRESS SPACE TO ACKNOWLEDGE ]" << C_RESET;
    }
};