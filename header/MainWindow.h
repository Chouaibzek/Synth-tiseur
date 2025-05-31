//
// Created by choua on 31-05-25.
//

#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#pragma once

#include <SDL3/SDL.h>
#include "../librairies/imgui/imgui.h"
#include "../librairies/imgui/backends/imgui_impl_sdl3.h"
#include "../librairies/imgui/backends/imgui_impl_sdlrenderer3.h"
#include "AudioGenerator.h"

class MainWindow {
public:
    MainWindow();
    ~MainWindow();

    bool initialize();
    void run();
    void shutdown();

private:
    void processEvents();
    void render();
    void renderSynthesizerUI();

    SDL_Window* window;
    SDL_Renderer* renderer;
    bool running;

    // Audio
    AudioGenerator audioGenerator;
    bool audioRunning;

    // Window dimensions
    static constexpr int WINDOW_WIDTH = 1280;
    static constexpr int WINDOW_HEIGHT = 720;
};


#endif //MAINWINDOW_H
