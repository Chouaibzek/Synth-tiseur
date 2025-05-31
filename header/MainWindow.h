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
    void renderVirtualKeyboard();

    SDL_Window* window;
    SDL_Renderer* renderer;
    bool running;

    // Audio
    AudioGenerator audioGenerator;
    bool audioRunning;
    int currentNote;  // -1 si aucune note n'est jouée

    // Constantes du clavier virtuel
    static constexpr int FIRST_NOTE = 36;  // Do2 (C2), deux octaves plus bas que le Do central
    static constexpr int NUM_KEYS = 12;    // 12 notes
    static constexpr SDL_Scancode KEY_MAPPINGS[NUM_KEYS] = {
        SDL_SCANCODE_Q,  // Q
        SDL_SCANCODE_W,  // Z en AZERTY
        SDL_SCANCODE_S,  // S
        SDL_SCANCODE_E,  // E
        SDL_SCANCODE_D,  // D
        SDL_SCANCODE_F,  // F
        SDL_SCANCODE_T,  // T
        SDL_SCANCODE_G,  // G
        SDL_SCANCODE_Y,  // Y
        SDL_SCANCODE_H,  // H
        SDL_SCANCODE_U,  // U
        SDL_SCANCODE_J   // J
    };

    // Window dimensions
    static constexpr int WINDOW_WIDTH = 1280;
    static constexpr int WINDOW_HEIGHT = 720;
};


#endif //MAINWINDOW_H
