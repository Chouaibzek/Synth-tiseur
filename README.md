# Synthétiseur Soustractif

**Auteur** : Zekhnini Chouaib (60992)

Un synthétiseur soustractif modulaire implémenté en C++ avec SDL3, PortAudio et Dear ImGui. L'architecture est composée de plusieurs modules audio interconnectés pour la génération et le traitement du son.

## Modules Audio

### Modules de Génération
- **OSC1** : Oscillateur principal configurable
    - Formes d'onde : Sinus, Carré, Dent de scie
    - Contrôlé par l'enveloppe AR
    - Frequency offset : -5Hz à +5Hz
    - Activation/désactivation via checkbox :
        * Quand désactivé : pas de son, touches sans effet
        * Quand activé : réagit aux touches avec enveloppe AR
    - Fréquence basée sur les touches du clavier virtuel
    - Amplitude normalisée : [-0.5, 0.5]

- **OSC2** : Oscillateur secondaire
    - Forme d'onde fixe en dent de scie
    - Suit la fréquence du clavier (même note que OSC1)
    - Pas de frequency offset
    - Activation/désactivation via checkbox :
        * Quand désactivé : pas de son, touches sans effet
        * Quand activé : réagit aux touches sans enveloppe
    - Amplitude normalisée : [-0.5, 0.5]

### Module de Modulation
- **Enveloppe AR** (OSC1 uniquement)
    - Attack : 0s à 2s
    - Release : 0s à 2s
    - Contrôle fluide des transitions

### Modules d'Effets
- **Filtre Passe-bas**
    - Fréquence de coupure : 20Hz à 20kHz
    - Résonance : 0.0 à 1.0
    - Implémentation précise des formules de filtrage

- **Delay**
    - Temps de delay : 0s à 2s
    - Feedback : 0 à 1
    - Mix : 0 à 1 (dry/wet)
    - Buffer circulaire pour efficacité mémoire

### Interface Utilisateur
- Interface graphique moderne avec Dear ImGui
- Organisation en sections distinctes
- Clavier virtuel avec touches noires et blanches
- Contrôle de volume général
- Visualisation claire des paramètres

### Contrôles Clavier
- Touches blanches : Q, S, D, F, G, H, J
- Touches noires : Z, E, T, Y, U
- Monophonique (une seule note à la fois)

## Spécifications Techniques

### Audio
- Fréquence d'échantillonnage : 44100 Hz
- Buffer size : 256 samples
- Sortie stéréo (2 canaux) en format entrelacé [L R L R ...]
- Amplitude normalisée : [-0.5, 0.5]
- Calcul des fréquences : f = 220 * 2^((n-57)/12) où n est le numéro de note MIDI
- Mixage 50/50 entre OSC1 et OSC2 quand les deux sont actifs

### Gestion des Buffers Audio
- Format entrelacé [L R L R ...] utilisé de bout en bout
- Buffers temporaires mono pour la génération des oscillateurs
- Mixage direct dans le buffer stéréo entrelacé
- Effets (delay, filtre) opérant sur le format entrelacé
- Pas de conversion de format inutile
- Accès mémoire séquentiel optimisé

### Implémentation PortAudio
- Callback audio sur thread parallèle
- Buffer d'entrée ignoré (pas d'enregistrement)
- Configuration cross-plateforme (Windows, Mac, Linux)
- Traitement temps réel des 256 frames par buffer
- Format des échantillons : 32-bit floating point
- Format audio entrelacé maintenu dans tout le traitement
- Gestion propre des erreurs et des ressources

### Thread Safety
- Paramètres protégés par des atomiques
- Gestion sûre du buffer audio
- Phase continue entre les buffers pour éviter les clics
- Pas de glitches audio lors des changements de paramètres

### Dépendances
- SDL3 : Gestion fenêtres et événements
- PortAudio : Moteur audio
- Dear ImGui : Interface graphique
- CMake : Système de build

## Compilation

1. Prérequis :
    - CMake 3.15+
    - Compilateur C++ supportant C++17
    - SDL3
    - PortAudio

2. Compilation :
```bash
mkdir build
cd build
cmake ..
cmake --build .
```

## Architecture

- `AudioGenerator` : Moteur audio principal
- `Oscillator` : Génération des formes d'onde
- `Envelope` : Gestion de l'enveloppe AR
- `Filter` : Implémentation du filtre passe-bas
- `Delay` : Effet de delay
- `MainWindow` : Interface graphique et gestion des événements

## Performance

- Traitement audio temps réel efficace
- Faible latence
- Utilisation mémoire optimisée
- Interface réactive

## Notes d'Implémentation

- Séparation claire audio/interface
- Code thread-safe avec utilisation de std::atomic
- Gestion propre des ressources
- Architecture modulaire et extensible
- Continuité de phase entre les buffers
