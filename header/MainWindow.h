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
    static constexpr int NUM_KEYS = 12;    // 12 notes, fréquence = 220 * 2^(numeroNote/12.0)
    static constexpr SDL_Scancode KEY_MAPPINGS[12] = {
        SDL_SCANCODE_A,  // Do (C)       - touche blanche (physique A)
        SDL_SCANCODE_W,  // Do# (C#)     - touche noire (physique Z)
        SDL_SCANCODE_S,  // Ré (D)       - touche blanche
        SDL_SCANCODE_E,  // Ré# (D#)     - touche noire
        SDL_SCANCODE_D,  // Mi (E)       - touche blanche
        SDL_SCANCODE_F,  // Fa (F)       - touche blanche
        SDL_SCANCODE_T,  // Fa# (F#)     - touche noire
        SDL_SCANCODE_G,  // Sol (G)      - touche blanche
        SDL_SCANCODE_Y,  // Sol# (G#)    - touche noire
        SDL_SCANCODE_H,  // La (A)       - touche blanche
        SDL_SCANCODE_U,  // La# (A#)     - touche noire
        SDL_SCANCODE_J   // Si (B)       - touche blanche
    };

    // Window dimensions
    static constexpr int WINDOW_WIDTH = 1280;
    static constexpr int WINDOW_HEIGHT = 720;
};


#endif //MAINWINDOW_H
