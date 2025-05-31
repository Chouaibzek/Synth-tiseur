//
// Created by choua on 31-05-25.
//

#include "../header/MainWindow.h"
#include <stdexcept>

MainWindow::MainWindow() 
    : window(nullptr)
    , renderer(nullptr)
    , running(false)
    , audioRunning(false)
    , currentNote(-1) {
}

MainWindow::~MainWindow() {
    shutdown();
}

bool MainWindow::initialize() {
    // Initialize SDL with required subsystems
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) < 0) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "SDL initialization failed: %s", SDL_GetError());
        return false;
    }

    // Set SDL hint for video driver if needed
    SDL_SetHint(SDL_HINT_RENDER_DRIVER, "direct3d11");

    // Create window with proper flags
    window = SDL_CreateWindow("Audio Synthesizer",
                            WINDOW_WIDTH, 
                            WINDOW_HEIGHT,
                            SDL_WINDOW_RESIZABLE | 
                            SDL_WINDOW_HIGH_PIXEL_DENSITY | 
                            SDL_WINDOW_MAXIMIZED);
    if (!window) {
        SDL_LogError(SDL_LOG_CATEGORY_VIDEO, "Window creation failed: %s", SDL_GetError());
        return false;
    }

    // Create renderer with proper flags
    renderer = SDL_CreateRenderer(window, nullptr);
    if (!renderer) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Renderer creation failed: %s", SDL_GetError());
        SDL_DestroyWindow(window);
        window = nullptr;
        return false;
    }

    // Initialize ImGui
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    ImGui::StyleColorsDark();

    // Initialize ImGui SDL3 backend
    if (!ImGui_ImplSDL3_InitForSDLRenderer(window, renderer)) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "ImGui SDL3 initialization failed");
        return false;
    }

    // Initialize ImGui Renderer backend
    if (!ImGui_ImplSDLRenderer3_Init(renderer)) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "ImGui SDL3 Renderer initialization failed");
        ImGui_ImplSDL3_Shutdown();
        return false;
    }

    // Initialize audio - Note: We don't initialize audio here anymore
    // It will be initialized when the user clicks the Start button
    running = true;
    return true;
}

void MainWindow::run() {
    while (running) {
        processEvents();
        
        // Start ImGui frame
        ImGui_ImplSDLRenderer3_NewFrame();
        ImGui_ImplSDL3_NewFrame();
        ImGui::NewFrame();

        // Render UI
        renderSynthesizerUI();

        // Rendering
        ImGui::Render();
        SDL_SetRenderDrawColor(renderer, 64, 64, 64, 255);
        SDL_RenderClear(renderer);
        
        // Correction de l'appel au rendu ImGui
        ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), renderer);
        SDL_RenderPresent(renderer);
    }
}

void MainWindow::processEvents() {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        ImGui_ImplSDL3_ProcessEvent(&event);
        
        switch (event.type) {
            case SDL_EVENT_QUIT:
                running = false;
                break;
            
            case SDL_EVENT_KEY_DOWN:
                if (!event.key.repeat) {
                    // Cherche si la touche correspond à une note
                    for (int i = 0; i < NUM_KEYS; i++) {
                        if (event.key.scancode == KEY_MAPPINGS[i]) {
                            if (currentNote != i) {
                                if (currentNote != -1) {
                                    audioGenerator.noteOff();
                                }
                                currentNote = i;
                                audioGenerator.noteOn(i);
                            }
                            break;
                        }
                    }
                }
                break;
            
            case SDL_EVENT_KEY_UP:
                // Vérifie si c'est la touche actuellement jouée qui est relâchée
                for (int i = 0; i < NUM_KEYS; i++) {
                    if (event.key.scancode == KEY_MAPPINGS[i] && currentNote == i) {
                        audioGenerator.noteOff();
                        currentNote = -1;
                        break;
                    }
                }
                break;
                
            case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
                if (event.window.windowID == SDL_GetWindowID(window)) {
                    running = false;
                }
                break;
        }
    }
}

void MainWindow::renderSynthesizerUI() {
    // Utiliser toute la fenêtre pour l'interface
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(viewport->Pos);
    ImGui::SetNextWindowSize(viewport->Size);
    
    ImGui::Begin("Synthesizer Controls", nullptr, 
                 ImGuiWindowFlags_NoDecoration | 
                 ImGuiWindowFlags_NoMove | 
                 ImGuiWindowFlags_NoResize | 
                 ImGuiWindowFlags_NoBringToFrontOnFocus |
                 ImGuiWindowFlags_NoBackground);
    
    // Centrer le bouton Start/Stop
    float windowWidth = ImGui::GetWindowWidth();
    float windowHeight = ImGui::GetWindowHeight();
    float buttonWidth = windowWidth * 0.4f;
    float buttonHeight = 60.0f;
    
    // Ajouter un espace en haut
    ImGui::SetCursorPosY(windowHeight * 0.1f);
    
    // Centrer le bouton
    ImGui::SetCursorPosX((windowWidth - buttonWidth) * 0.5f);
    if (ImGui::Button(audioRunning ? "Stop Audio" : "Start Audio", 
                      ImVec2(buttonWidth, buttonHeight))) {
        if (!audioRunning) {
            if (audioGenerator.init()) {
                audioRunning = true;
                SDL_LogInfo(SDL_LOG_CATEGORY_AUDIO, "Audio started successfully");
            } else {
                SDL_LogError(SDL_LOG_CATEGORY_AUDIO, "Failed to start audio");
            }
        } else {
            audioGenerator.close();
            audioRunning = false;
            SDL_LogInfo(SDL_LOG_CATEGORY_AUDIO, "Audio stopped");
        }
    }

    ImGui::Spacing();
    ImGui::Spacing();
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
    ImGui::Spacing();
    ImGui::Spacing();
    
    // Contrôles audio dans une zone centrale
    ImGui::BeginDisabled(!audioRunning);
    
    float controlWidth = windowWidth * 0.7f;
    float controlHeight = 50.0f;
    
    // Centrer les contrôles
    ImGui::SetCursorPosX((windowWidth - controlWidth) * 0.5f);
    
    ImGui::PushItemWidth(controlWidth);
    
    // Oscillator controls
    bool osc1Enabled = audioGenerator.isOsc1Enabled();
    bool osc2Enabled = audioGenerator.isOsc2Enabled();
    
    float checkboxWidth = controlWidth * 0.4f;
    ImGui::SetCursorPosX((windowWidth - checkboxWidth * 2 - 20) * 0.5f);
    
    if (ImGui::Checkbox("OSC1", &osc1Enabled)) {
        audioGenerator.setOsc1Enabled(osc1Enabled);
    }
    ImGui::SameLine();
    if (ImGui::Checkbox("OSC2", &osc2Enabled)) {
        audioGenerator.setOsc2Enabled(osc2Enabled);
    }

    ImGui::Spacing();
    ImGui::Spacing();

    // Sélection de la forme d'onde pour OSC1
    static const char* waveforms[] = { "Sine", "Square", "Saw" };
    static int currentWaveform = 0;
    
    ImGui::SetCursorPosX((windowWidth - controlWidth) * 0.5f);
    if (ImGui::Combo("OSC1 Waveform", &currentWaveform, waveforms, IM_ARRAYSIZE(waveforms))) {
        switch (currentWaveform) {
            case 0: audioGenerator.setOsc1Waveform(Waveform::SINE); break;
            case 1: audioGenerator.setOsc1Waveform(Waveform::SQUARE); break;
            case 2: audioGenerator.setOsc1Waveform(Waveform::SAW); break;
        }
    }

    ImGui::Spacing();
    ImGui::Spacing();

    // Décalage de fréquence pour OSC1
    ImGui::SetCursorPosX((windowWidth - controlWidth) * 0.5f);
    float osc1Offset = audioGenerator.getOsc1FrequencyOffset();
    if (ImGui::SliderFloat("OSC1 Frequency Offset", &osc1Offset, -5.0f, 5.0f, "%.1f Hz")) {
        audioGenerator.setOsc1FrequencyOffset(osc1Offset);
    }

    ImGui::Spacing();
    ImGui::Spacing();

    // Contrôle de l'attaque
    ImGui::SetCursorPosX((windowWidth - controlWidth) * 0.5f);
    float attack = audioGenerator.getAttackTime();
    if (ImGui::SliderFloat("Attack", &attack, 0.0f, 1.0f, "%.3f sec")) {
        audioGenerator.setAttackTime(attack);
    }

    ImGui::Spacing();
    ImGui::Spacing();

    // Contrôle de la release
    ImGui::SetCursorPosX((windowWidth - controlWidth) * 0.5f);
    float release = audioGenerator.getReleaseTime();
    if (ImGui::SliderFloat("Release", &release, 0.0f, 2.0f, "%.3f sec")) {
        audioGenerator.setReleaseTime(release);
    }

    ImGui::Spacing();
    ImGui::Spacing();
    
    ImGui::SetCursorPosX((windowWidth - controlWidth) * 0.5f);
    float frequency = audioGenerator.getFrequency();
    if (ImGui::SliderFloat("Frequency (Hz)", &frequency, 20.0f, 2000.0f, "%.1f Hz")) {
        audioGenerator.setFrequency(frequency);
    }

    ImGui::Spacing();
    ImGui::Spacing();
    ImGui::Spacing();
    
    ImGui::SetCursorPosX((windowWidth - controlWidth) * 0.5f);
    float volume = audioGenerator.getVolume();
    if (ImGui::SliderFloat("Volume", &volume, 0.0f, 1.0f, "%.2f")) {
        audioGenerator.setVolume(volume);
    }

    ImGui::Spacing();
    ImGui::Spacing();
    ImGui::Spacing();

    // Contrôle du filtre passe-bas
    ImGui::SetCursorPosX((windowWidth - controlWidth) * 0.5f);
    float filterCutoff = audioGenerator.getFilterCutoff();
    if (ImGui::SliderFloat("Filter Cutoff", &filterCutoff, 20.0f, 20000.0f, "%.1f Hz", ImGuiSliderFlags_Logarithmic)) {
        audioGenerator.setFilterCutoff(filterCutoff);
    }

    ImGui::Spacing();
    ImGui::Spacing();

    // Contrôle de la résonance du filtre
    ImGui::SetCursorPosX((windowWidth - controlWidth) * 0.5f);
    float filterResonance = audioGenerator.getFilterResonance();
    if (ImGui::SliderFloat("Filter Resonance", &filterResonance, 0.0f, 1.0f, "%.3f")) {
        audioGenerator.setFilterResonance(filterResonance);
    }

    ImGui::Spacing();
    ImGui::Spacing();

    // Contrôle du delay
    ImGui::SetCursorPosX((windowWidth - controlWidth) * 0.5f);
    float delayTime = audioGenerator.getDelayTime();
    if (ImGui::SliderFloat("Delay Time", &delayTime, 0.1f, 2.0f, "%.2f s")) {
        audioGenerator.setDelayTime(delayTime);
    }
    ImGui::SameLine();
    ImGui::TextDisabled("(?)");
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Temps entre les échos (0.1 à 2.0 secondes)");
    }

    ImGui::Spacing();
    ImGui::Spacing();

    // Contrôle du mix du delay
    ImGui::SetCursorPosX((windowWidth - controlWidth) * 0.5f);
    float delayMix = audioGenerator.getDelayMix();
    if (ImGui::SliderFloat("Delay Mix", &delayMix, 0.0f, 1.0f, "%.2f")) {
        audioGenerator.setDelayMix(delayMix);
    }
    ImGui::SameLine();
    ImGui::TextDisabled("(?)");
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Balance entre le signal original et l'écho (0 = original, 1 = écho)");
    }

    ImGui::PopItemWidth();
    ImGui::EndDisabled();
    
    renderVirtualKeyboard();
    
    ImGui::End();
}

void MainWindow::renderVirtualKeyboard() {
    ImGui::Separator();
    ImGui::Text("Clavier Virtuel");
    
    // Calcul de la largeur totale disponible
    float availWidth = ImGui::GetContentRegionAvail().x;
    float buttonWidth = (availWidth - (NUM_KEYS - 1) * ImGui::GetStyle().ItemSpacing.x) / NUM_KEYS;
    
    for (int i = 0; i < NUM_KEYS; i++) {
        if (i > 0) ImGui::SameLine();
        
        // Crée un ID unique pour chaque bouton
        ImGui::PushID(i);
        
        // Détermine si c'est une note dièse (noire)
        bool isSharpNote = (i == 1 || i == 3 || i == 6 || i == 8 || i == 10);
        ImVec4 buttonColor = isSharpNote ? ImVec4(0.2f, 0.2f, 0.2f, 1.0f) : ImVec4(0.9f, 0.9f, 0.9f, 1.0f);
        ImVec4 textColor = isSharpNote ? ImVec4(0.9f, 0.9f, 0.9f, 1.0f) : ImVec4(0.1f, 0.1f, 0.1f, 1.0f);
        
        ImGui::PushStyleColor(ImGuiCol_Button, buttonColor);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(buttonColor.x * 1.1f, buttonColor.y * 1.1f, buttonColor.z * 1.1f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(buttonColor.x * 0.9f, buttonColor.y * 0.9f, buttonColor.z * 0.9f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_Text, textColor);
        
        // Définit la largeur du bouton
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0, 20));
        
        // Affiche le numéro de la touche (0 à 11)
        char buttonLabel[4];
        snprintf(buttonLabel, sizeof(buttonLabel), "%d", i);
        
        if (ImGui::Button(buttonLabel, ImVec2(buttonWidth, 0))) {
            // Gestion du clic sur une note
            if (currentNote != i) {
                if (currentNote != -1) {
                    audioGenerator.noteOff();
                }
                currentNote = i;
                audioGenerator.noteOn(i);
            }
        }
        else if (ImGui::IsItemDeactivated() && currentNote == i) {
            // Relâchement de la note
            audioGenerator.noteOff();
            currentNote = -1;
        }
        
        ImGui::PopStyleVar();
        ImGui::PopStyleColor(4);
        ImGui::PopID();
    }
}

void MainWindow::shutdown() {
    if (audioRunning) {
        audioGenerator.close();
        audioRunning = false;
    }

    ImGui_ImplSDLRenderer3_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();

    if (renderer) {
        SDL_DestroyRenderer(renderer);
        renderer = nullptr;
    }
    
    if (window) {
        SDL_DestroyWindow(window);
        window = nullptr;
    }
    
    SDL_Quit();
}