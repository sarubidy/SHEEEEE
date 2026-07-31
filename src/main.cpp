#include <iostream>
#include <cstdlib>

enum class GameState {
    MainMenu,
    StoryMode,
    FreeCombat,
    Quit
};

int main() {
    GameState currentState = GameState::MainMenu;

    while (currentState != GameState::Quit) {
        
        // 1. MENU PRINCIPAL
        if (currentState == GameState::MainMenu) {
            std::cout << "\n=======================================\n";
            std::cout << "      VILLE ARCADE 90s - MENU          \n";
            std::cout << "=======================================\n";
            std::cout << "1. Mode Histoire (Rues de la ville)\n";
            std::cout << "2. Combat Libre (Arene 1v1)\n";
            std::cout << "3. Quitter\n";
            std::cout << "Choix : ";

            int choice = 0;
            if (!(std::cin >> choice)) {
                std::cin.clear();
                std::cin.ignore(1000, '\n');
                continue;
            }

            switch (choice) {
                case 1: currentState = GameState::StoryMode; break;
                case 2: currentState = GameState::FreeCombat; break;
                case 3: currentState = GameState::Quit; break;
                default: std::cout << "Option invalide !\n";
            }
        }
        
        // 2. MODE HISTOIRE
        else if (currentState == GameState::StoryMode) {
            std::cout << "\n[STORY MODE] Tu avances dans les rues illuminées par les néons...\n";
            std::cout << "Tape 0 pour revenir au menu : ";
            int choice;
            std::cin >> choice;
            if (choice == 0) currentState = GameState::MainMenu;
        }

        // 3. COMBAT LIBRE
        else if (currentState == GameState::FreeCombat) {
            std::cout << "\n[COMBAT LIBRE] Arene de baston activee !\n";
            std::cout << "Tape 0 pour revenir au menu : ";
            int choice;
            std::cin >> choice;
            if (choice == 0) currentState = GameState::MainMenu;
        }
    }

    std::cout << "\nFermeture du jeu. A bientot !\n";
    return 0;
}