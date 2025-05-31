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
    // Style personnalisé avec tailles plus grandes
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(25, 25));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(15, 15));
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(10, 10));
    ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarSize, 20.0f);
    ImGui::PushStyleColor(ImGuiCol_Header, ImVec4(0.2f, 0.4f, 0.6f, 0.5f));
    ImGui::PushStyleColor(ImGuiCol_HeaderHovered, ImVec4(0.3f, 0.5f, 0.7f, 0.5f));
    ImGui::PushStyleColor(ImGuiCol_HeaderActive, ImVec4(0.4f, 0.6f, 0.8f, 0.5f));

    // Utiliser toute la fenêtre
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(viewport->Pos);
    ImGui::SetNextWindowSize(viewport->Size);
    
    ImGui::Begin("Synthesizer", nullptr, 
                 ImGuiWindowFlags_NoDecoration | 
                 ImGuiWindowFlags_NoMove | 
                 ImGuiWindowFlags_NoResize);

    float windowWidth = ImGui::GetWindowWidth();
    float windowHeight = ImGui::GetWindowHeight();
    float panelWidth = windowWidth * 0.8f;
    
    // Titre centré avec police plus grande
    ImGui::PushFont(ImGui::GetIO().Fonts->Fonts[0]);
    float fontScale = 1.5f;
    ImGui::SetWindowFontScale(fontScale);
    const char* title = "Virtual Synthesizer";
    float titleWidth = ImGui::CalcTextSize(title).x;
    ImGui::SetCursorPosX((windowWidth - titleWidth) * 0.5f);
    ImGui::Text("%s", title);
    ImGui::SetWindowFontScale(1.2f); // Police légèrement plus grande pour le reste
    ImGui::PopFont();
    
    ImGui::Spacing();
    ImGui::Spacing();
    
    // S'assurer que l'audio est initialisé
    if (!audioRunning && !audioGenerator.init()) {
        SDL_LogError(SDL_LOG_CATEGORY_AUDIO, "Failed to initialize audio");
    } else {
        audioRunning = true;
    }
    
    // Colonnes pour une meilleure organisation
    ImGui::Columns(2, "MainColumns", false);
    ImGui::SetColumnWidth(0, windowWidth * 0.5f);
    
    // Colonne de gauche : Oscillateurs et Enveloppe
    if (ImGui::CollapsingHeader("Oscillators", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.15f, 0.15f, 0.2f, 0.5f));
        ImGui::PushItemWidth(windowWidth * 0.4f);
        
        // OSC1 Controls avec taille augmentée
        bool osc1Enabled = audioGenerator.isOsc1Enabled();
        if (ImGui::Checkbox("OSC1 Enable", &osc1Enabled)) {
            audioGenerator.setOsc1Enabled(osc1Enabled);
        }
        
        static const char* waveforms[] = { "Sine", "Square", "Saw" };
        static int currentWaveform = 0;
        if (ImGui::Combo("Waveform##OSC1", &currentWaveform, waveforms, IM_ARRAYSIZE(waveforms))) {
            switch (currentWaveform) {
                case 0: audioGenerator.setOsc1Waveform(Waveform::SINE); break;
                case 1: audioGenerator.setOsc1Waveform(Waveform::SQUARE); break;
                case 2: audioGenerator.setOsc1Waveform(Waveform::SAW); break;
            }
        }
        
        float osc1Offset = audioGenerator.getOsc1FrequencyOffset();
        if (ImGui::SliderFloat("Frequency Offset##OSC1", &osc1Offset, -5.0f, 5.0f, "%.1f Hz")) {
            audioGenerator.setOsc1FrequencyOffset(osc1Offset);
        }
        
        ImGui::Spacing();
        
        // OSC2 Controls
        bool osc2Enabled = audioGenerator.isOsc2Enabled();
        if (ImGui::Checkbox("OSC2 Enable", &osc2Enabled)) {
            audioGenerator.setOsc2Enabled(osc2Enabled);
        }
        
        ImGui::PopItemWidth();
        ImGui::PopStyleColor();
    }
    
    if (ImGui::CollapsingHeader("Envelope", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.15f, 0.2f, 0.15f, 0.5f));
        ImGui::PushItemWidth(windowWidth * 0.4f);
        
        float attack = audioGenerator.getAttackTime();
        if (ImGui::SliderFloat("Attack Time", &attack, 0.0f, 1.0f, "%.3f sec")) {
            audioGenerator.setAttackTime(attack);
        }
        
        float release = audioGenerator.getReleaseTime();
        if (ImGui::SliderFloat("Release Time", &release, 0.0f, 2.0f, "%.3f sec")) {
            audioGenerator.setReleaseTime(release);
        }
        
        ImGui::PopItemWidth();
        ImGui::PopStyleColor();
    }
    
    // Colonne de droite : Filtre et Delay
    ImGui::NextColumn();
    
    if (ImGui::CollapsingHeader("Filter", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.2f, 0.15f, 0.15f, 0.5f));
        ImGui::PushItemWidth(windowWidth * 0.4f);
        
        float filterCutoff = audioGenerator.getFilterCutoff();
        if (ImGui::SliderFloat("Cutoff", &filterCutoff, 20.0f, 20000.0f, "%.1f Hz", ImGuiSliderFlags_Logarithmic)) {
            audioGenerator.setFilterCutoff(filterCutoff);
        }
        
        float filterResonance = audioGenerator.getFilterResonance();
        if (ImGui::SliderFloat("Resonance", &filterResonance, 0.0f, 1.0f, "%.3f")) {
            audioGenerator.setFilterResonance(filterResonance);
        }
        
        ImGui::PopItemWidth();
        ImGui::PopStyleColor();
    }
    
    if (ImGui::CollapsingHeader("Delay", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.15f, 0.15f, 0.2f, 0.5f));
        ImGui::PushItemWidth(windowWidth * 0.4f);
        
        float delayTime = audioGenerator.getDelayTime();
        if (ImGui::SliderFloat("Time", &delayTime, 0.1f, 2.0f, "%.2f sec")) {
            audioGenerator.setDelayTime(delayTime);
        }
        
        float delayMix = audioGenerator.getDelayMix();
        if (ImGui::SliderFloat("Mix", &delayMix, 0.0f, 1.0f, "%.2f")) {
            audioGenerator.setDelayMix(delayMix);
        }
        
        ImGui::PopItemWidth();
        ImGui::PopStyleColor();
    }
    
    // Master Controls
    if (ImGui::CollapsingHeader("Master", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.2f, 0.2f, 0.2f, 0.5f));
        ImGui::PushItemWidth(windowWidth * 0.4f);
        
        float frequency = audioGenerator.getFrequency();
        if (ImGui::SliderFloat("Base Frequency", &frequency, 20.0f, 2000.0f, "%.1f Hz")) {
            audioGenerator.setFrequency(frequency);
        }
        
        float volume = audioGenerator.getVolume();
        if (ImGui::SliderFloat("Master Volume", &volume, 0.0f, 1.0f, "%.2f")) {
            audioGenerator.setVolume(volume);
        }
        
        ImGui::PopItemWidth();
        ImGui::PopStyleColor();
    }
    
    ImGui::Columns(1);
    
    // Clavier virtuel en bas avec plus d'espace
    ImGui::SetCursorPosY(windowHeight - 150);
    renderVirtualKeyboard();
    
    ImGui::PopStyleVar(4);
    ImGui::PopStyleColor(3);
    ImGui::End();
}

void MainWindow::renderVirtualKeyboard() {
    ImGui::Separator();
    ImGui::Text("Clavier Virtuel - Disposition piano sur AZERTY");
    ImGui::Text("Touches blanches : Q,S,D,F,G,H,J");
    ImGui::Text("Touches noires  : Z,E,T,Y,U");
    
    // Calcul de la largeur totale disponible
    float availWidth = ImGui::GetContentRegionAvail().x;
    float buttonWidth = (availWidth - (NUM_KEYS - 1) * ImGui::GetStyle().ItemSpacing.x) / NUM_KEYS;
    
    // Noms des notes
    const char* noteNames[NUM_KEYS] = {
        "Do", "Do#", "Ré", "Ré#", "Mi", "Fa", "Fa#", "Sol", "Sol#", "La", "La#", "Si"
    };
    
    for (int i = 0; i < NUM_KEYS; i++) {
        if (i > 0) ImGui::SameLine();
        
        ImGui::PushID(i);
        
        // Détermine si c'est une note dièse (noire)
        bool isSharpNote = (i == 1 || i == 3 || i == 6 || i == 8 || i == 10);
        ImVec4 buttonColor = isSharpNote ? ImVec4(0.2f, 0.2f, 0.2f, 1.0f) : ImVec4(0.9f, 0.9f, 0.9f, 1.0f);
        ImVec4 textColor = isSharpNote ? ImVec4(0.9f, 0.9f, 0.9f, 1.0f) : ImVec4(0.1f, 0.1f, 0.1f, 1.0f);
        
        ImGui::PushStyleColor(ImGuiCol_Button, buttonColor);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(buttonColor.x * 1.1f, buttonColor.y * 1.1f, buttonColor.z * 1.1f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(buttonColor.x * 0.9f, buttonColor.y * 0.9f, buttonColor.z * 0.9f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_Text, textColor);
        
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0, 20));
        
        // Affiche le nom de la note
        if (ImGui::Button(noteNames[i], ImVec2(buttonWidth, 0))) {
            // Note ON - Monophonique : arrête la note précédente si elle existe
            if (currentNote != i) {
                if (currentNote != -1) {
                    audioGenerator.noteOff();
                }
                currentNote = i;
                audioGenerator.noteOn(i);  // La formule 220 * 2^(n/12) est appliquée dans AudioGenerator
            }
        }
        else if (ImGui::IsItemDeactivated() && currentNote == i) {
            // Note OFF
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