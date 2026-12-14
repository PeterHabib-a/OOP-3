#include "BoardGame_Framework.h"
#include "FourInARow_game.h"
#include <iostream>
#include <memory>

void play_four_in_a_row() {
    auto ui = std::make_shared<FourInARow_UI>();
    auto board = std::make_shared<FourInARow_Board>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

int main() {
    while (true) {
        std::cout << "\n==============================\n"
            << "   FCAI Board Games Menu\n"
            << "==============================\n"
            << "1. Four-in-a-row\n"
            << "0. Exit\n"
            << "Choose a game: ";

        int choice;
        if (!(std::cin >> choice)) {
            std::cin.clear();
            std::cin.ignore(1000, '\n');
            continue;
        }

        if (choice == 0) break;

        switch (choice) {
        case 1:
            play_four_in_a_row();
            break;
        default:
            std::cout << "Invalid choice. Try again.\n";
            break;
        }
    }
    return 0;
}