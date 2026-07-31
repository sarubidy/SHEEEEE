#include <iostream>

// Définition des différents états du jeu
enum class GameState {
    MainMenu,
    StoryMode,
    FreeCombat
};

int main() {
    GameState currentState = GameState::MainMenu;
    bool isRunning = true;

    std::cout << "=== VILLE ARCADE 90s ===" << std::endl;

    // Boucle principale du jeu (Game Loop)
    while (isRunning) {
        
        // 1. GESTION DU MENU PRINCIPAL
        if (currentState == GameState::MainMenu) {
            std::cout << "\n--- MENU PRINCIPAL ---" << std::endl;
            std::cout << "1. Mode Histoire (Parcours de la ville)" << std::endl;
            std::cout << "2. Combat Libre (Arane)" << std::endl;
            std::cout << "3. Quitter" << std::endl;
            std::cout << "Choix : ";

            int choice;
            std::cin >> choice;

            switch (choice) {
                case 1:
                    currentState = GameState::StoryMode;
                    break;
                case 2:
                    currentState = GameState::FreeCombat;
                    break;
                case 3:
                    isRunning = false;
                    break;
                default:
                    std::cout << "Option invalide !" << std::endl;
            }
        }

        // 2. MODE HISTOIRE
        else if (currentState == GameState::StoryMode) {
            std::cout << "\n[MODE HISTOIRE] Vous etes dans les rues neon de la ville..." << std::endl;
            std::cout << "(Appuie sur 0 pour revenir au menu) : ";
            int input;
            std::cin >> input;
            if (input == 0) currentState = GameState::MainMenu;
        }

        // 3. COMBAT LIBRE
        else if (currentState == GameState::FreeCombat) {
            std::cout << "\n[COMBAT LIBRE] Arane 1v1 engagee !" << std::endl;
            std::cout << "(Appuie sur 0 pour revenir au menu) : ";
            int input;
            std::cin >> input;
            if (input == 0) currentState = GameState::MainMenu;
        }
    }

    std::cout << "Fermeture du jeu..." << std::endl;
    return 0;
}