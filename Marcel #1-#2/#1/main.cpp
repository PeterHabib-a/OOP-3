#include "BoardGame_Framework.h"
#include "SUS_game.h"
#include <iostream>
#include <limits>
#include <memory>

void play_sus() {
    auto ui = std::make_shared<SUS_UI>();
    auto board = std::make_shared<SUS_Board>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();

    std::cout << "\nFinal Score -> "
        << players[0]->get_name() << " (S): " << board->get_score('S')
        << " | "
        << players[1]->get_name() << " (U): " << board->get_score('U') << "\n";
}

int main() {
    while (true) {
        std::cout << "\n==============================\n"
            << "   FCAI Board Games Menu\n"
            << "==============================\n"
            << "1. SUS\n"
            << "0. Exit\n"
            << "Choose a game: ";

        int choice;
        if (!(std::cin >> choice)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }

        if (choice == 0) break;

        switch (choice) {
        case 1:
            play_sus();
            break;
        default:
            std::cout << "Invalid choice. Try again.\n";
            break;
        }
    }
    return 0;
}