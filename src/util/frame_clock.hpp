#pragma once

#include <chrono>
#include <algorithm>
#include <optional>

class frame_clock{
    using steady_clock = std::chrono::steady_clock;

    steady_clock::time_point last_time = steady_clock::now();

    double last_dt = 0.0;
    double accumulated = 0.0;
    double max_dt = 0.0;
    double step = 0.0;

    int frame_count = 0;
    double fps_timer = 0.0;

    public:
    frame_clock(double step, double max_dt){
        this->step = step;
        this->max_dt = max_dt;
    }

    //Call per frame. Returns how many ticks to run
    int tick(){
        auto now = steady_clock::now();
        last_dt = std::chrono::duration<double>(now - last_time).count();
        last_time = now;

        accumulated += std::clamp(last_dt, 0.0, max_dt);

        fps_timer += last_dt;
        frame_count++;

        int ticks = 0;
        while(accumulated >= step){
            accumulated -= step;
            ticks++;
        }

        return ticks;
    }

    std::optional<double> fps(double interval = 1.0){
        if(fps_timer < interval){
            return std::nullopt;
        }
        double fps = frame_count / fps_timer;
        frame_count = 0;
        fps_timer = 0.0;
        return fps;
    }
};
