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
    
    // Échelles de police pour différents éléments
    const float TITLE_SCALE = 1.8f;      // Titre principal
    const float HEADER_SCALE = 1.4f;     // En-têtes des sections
    const float CONTROL_SCALE = 1.3f;    // Contrôles et labels

    // Couleurs du thème bleu très clair
    const ImVec4 BACKGROUND_BLUE(0.85f, 0.90f, 0.95f, 1.0f);
    const ImVec4 CONTROL_BLUE(0.95f, 0.98f, 1.0f, 1.0f);
    const ImVec4 HOVER_BLUE(0.97f, 0.99f, 1.0f, 1.0f);
    const ImVec4 ACTIVE_BLUE(0.93f, 0.96f, 1.0f, 1.0f);
    const ImVec4 DARK_TEXT(0.1f, 0.1f, 0.1f, 1.0f);
    const ImVec4 CHECKBOX_BLUE(0.65f, 0.75f, 0.95f, 1.0f);     // Checkbox plus foncé
    const ImVec4 CHECKBOX_HOVER(0.70f, 0.80f, 0.97f, 1.0f);    // Hover un peu plus clair
    const ImVec4 CHECKBOX_ACTIVE(0.60f, 0.70f, 0.90f, 1.0f);   // Active encore plus foncé

    ImGui::PushStyleColor(ImGuiCol_WindowBg, BACKGROUND_BLUE);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, CHECKBOX_BLUE);        // Fond des checkboxes
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, CHECKBOX_HOVER);
    ImGui::PushStyleColor(ImGuiCol_FrameBgActive, CHECKBOX_ACTIVE);
    ImGui::PushStyleColor(ImGuiCol_SliderGrab, ACTIVE_BLUE);
    ImGui::PushStyleColor(ImGuiCol_SliderGrabActive, CONTROL_BLUE);
    ImGui::PushStyleColor(ImGuiCol_CheckMark, DARK_TEXT);          // Coche en noir pour contraste
    ImGui::PushStyleColor(ImGuiCol_Header, CONTROL_BLUE);
    ImGui::PushStyleColor(ImGuiCol_HeaderHovered, HOVER_BLUE);
    ImGui::PushStyleColor(ImGuiCol_HeaderActive, ACTIVE_BLUE);
    ImGui::PushStyleColor(ImGuiCol_Text, DARK_TEXT);
    ImGui::PushStyleColor(ImGuiCol_Button, CONTROL_BLUE);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, HOVER_BLUE);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ACTIVE_BLUE);
    ImGui::PushStyleColor(ImGuiCol_PopupBg, CONTROL_BLUE);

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
    
    // Titre principal avec police plus grande
    ImGui::SetWindowFontScale(TITLE_SCALE);
    const char* title = "Virtual Synthesizer";
    float titleWidth = ImGui::CalcTextSize(title).x;
    ImGui::SetCursorPosX((windowWidth - titleWidth) * 0.5f);
    ImGui::Text("%s", title);
    
    ImGui::Spacing();
    ImGui::Spacing();
    
    // S'assurer que l'audio est initialisé
    if (!audioRunning && !audioGenerator.init()) {
        SDL_LogError(SDL_LOG_CATEGORY_AUDIO, "Failed to initialize audio");
    } else {
        audioRunning = true;
    }
    
    // Oscillators Section
    ImGui::SetWindowFontScale(HEADER_SCALE);
    if (ImGui::CollapsingHeader("Oscillators", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::SetWindowFontScale(CONTROL_SCALE);
        ImGui::PushStyleColor(ImGuiCol_FrameBg, CONTROL_BLUE);
        ImGui::PushItemWidth(windowWidth * 0.4f);
        
        // OSC1 Controls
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
        if (ImGui::SliderFloat("Frequency Offset##OSC1", &osc1Offset, -5.0f, 5.0f, "%.3f Hz")) {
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
    
    ImGui::Spacing();
    
    // Envelope Section
    ImGui::SetWindowFontScale(HEADER_SCALE);
    if (ImGui::CollapsingHeader("Envelope", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::SetWindowFontScale(CONTROL_SCALE);
        ImGui::PushStyleColor(ImGuiCol_FrameBg, CONTROL_BLUE);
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
    
    ImGui::Spacing();
    
    // Filter Section
    ImGui::SetWindowFontScale(HEADER_SCALE);
    if (ImGui::CollapsingHeader("Filter", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::SetWindowFontScale(CONTROL_SCALE);
        ImGui::PushStyleColor(ImGuiCol_FrameBg, CONTROL_BLUE);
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
    
    ImGui::Spacing();
    
    // Delay Section
    ImGui::SetWindowFontScale(HEADER_SCALE);
    if (ImGui::CollapsingHeader("Delay", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::SetWindowFontScale(CONTROL_SCALE);
        ImGui::PushStyleColor(ImGuiCol_FrameBg, CONTROL_BLUE);
        ImGui::PushItemWidth(windowWidth * 0.4f);
        
        float delayTime = audioGenerator.getDelayTime();
        if (ImGui::SliderFloat("Time", &delayTime, 0.1f, 2.0f, "%.2f sec")) {
            audioGenerator.setDelayTime(delayTime);
        }
        
        float delayMix = audioGenerator.getDelayMix();
        if (ImGui::SliderFloat("Mix", &delayMix, 0.0f, 1.0f, "%.3f")) {
            audioGenerator.setDelayMix(delayMix);
        }
        
        ImGui::PopItemWidth();
        ImGui::PopStyleColor();
    }
    
    ImGui::Spacing();
    
    // Master Section
    ImGui::SetWindowFontScale(HEADER_SCALE);
    if (ImGui::CollapsingHeader("Master", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::SetWindowFontScale(CONTROL_SCALE);
        ImGui::PushStyleColor(ImGuiCol_FrameBg, CONTROL_BLUE);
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
    
    ImGui::Spacing();
    
    // Réinitialiser l'échelle de police pour le clavier virtuel
    ImGui::SetWindowFontScale(1.0f);
    
    // Clavier virtuel
    renderVirtualKeyboard();
    
    ImGui::PopStyleVar(4);
    ImGui::PopStyleColor(15);
    ImGui::End();
}

void MainWindow::renderVirtualKeyboard() {
    ImGui::Separator();
    ImGui::Text("Clavier Virtuel - Disposition piano sur AZERTY");
    ImGui::Text("Touches blanches : Q,S,D,F,G,H,J");
    ImGui::Text("Touches noires  : Z,E,T,Y,U");
    
    // Calcul de la largeur totale disponible
    float availWidth = ImGui::GetContentRegionAvail().x * 0.8f;
    float buttonWidth = (availWidth - (NUM_KEYS - 1) * ImGui::GetStyle().ItemSpacing.x) / NUM_KEYS;
    
    // Centrer les boutons
    ImGui::SetCursorPosX((ImGui::GetWindowWidth() - availWidth) * 0.5f);
    
    // Noms des notes
    const char* noteNames[NUM_KEYS] = {
        "Do", "Do#", "Ré", "Ré#", "Mi", "Fa", "Fa#", "Sol", "Sol#", "La", "La#", "Si"
    };
    
    // Couleurs du thème bleu très clair
    const ImVec4 CONTROL_BLUE(0.95f, 0.98f, 1.0f, 1.0f);    // Contrôles encore plus clairs
    const ImVec4 HOVER_BLUE(0.97f, 0.99f, 1.0f, 1.0f);      // Hover presque blanc
    const ImVec4 ACTIVE_BLUE(0.93f, 0.96f, 1.0f, 1.0f);     // Active légèrement plus foncé
    const ImVec4 DARK_TEXT(0.1f, 0.1f, 0.1f, 1.0f);         // Texte presque noir
    
    for (int i = 0; i < NUM_KEYS; i++) {
        if (i > 0) ImGui::SameLine();
        
        ImGui::PushID(i);
        
        ImGui::PushStyleColor(ImGuiCol_Button, CONTROL_BLUE);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, HOVER_BLUE);
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, ACTIVE_BLUE);
        ImGui::PushStyleColor(ImGuiCol_Text, DARK_TEXT);
        
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0, 10));
        
        // Affiche le nom de la note
        if (ImGui::Button(noteNames[i], ImVec2(buttonWidth, 0))) {
            if (currentNote != i) {
                if (currentNote != -1) {
                    audioGenerator.noteOff();
                }
                currentNote = i;
                audioGenerator.noteOn(i);
            }
        }
        else if (ImGui::IsItemDeactivated() && currentNote == i) {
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