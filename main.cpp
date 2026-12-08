#include <iostream>
#include <limits>
#include <memory>

#include "Game #12/Ultimate_XO.cpp"
#include "Game #9_Kamel/Numerical_Game.h"

void play_ultimate_xo() {
    std::cout << "\nUltimate XO rules\n"
              << "1. Same board for opponent\n"
              << "2. Free board choice\n"
              << "Choose: ";

    int rule_choice;
    while (!(std::cin >> rule_choice) || (rule_choice != 1 && rule_choice != 2)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Choose 1 or 2: ";
    }

    auto ui = std::make_shared<UltimateXOConsoleUI>();
    auto board = std::make_shared<UltimateXO>(rule_choice == 2);
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_numerical() {
    auto ui = std::make_shared<NumericalUI>();
    auto board = std::make_shared<NumericalBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<int> game(board, players, ui);
    game.run();
}

int main() {
    while (true) {
        std::cout << "\nBoard games\n"
                  << "1. Ultimate XO\n"
                  << "2. Numerical Game\n"
                  << "0. Exit\n"
                  << "Choose a game: ";

        int choice;
        if (!(std::cin >> choice)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }

        switch (choice) {
        case 1:
            play_ultimate_xo();
            break;
        case 2:
            play_numerical();
            break;
        case 0:
            return 0;
        default:
            std::cout << "Invalid choice. Try again.\n";
            break;
        }
    }
}
