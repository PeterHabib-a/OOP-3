#include "TicTacToe5x5_Game.h"
#include <iostream>
#include <limits>
#include <memory>

int main() {
    int choice = -1;

    while (choice != 0) {
        std::cout << "==============================\n";
        std::cout << "   FCAI Board Games Menu\n";
        std::cout << "==============================\n";
        std::cout << "1. 5x5 Tic-Tac-Toe\n";
        std::cout << "0. Exit\n";
        std::cout << "Choose a game: ";

        if (!(std::cin >> choice)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Invalid choice. Try again.\n\n";
            choice = -1;
            continue;
        }

        switch (choice) {
        case 1: {
            auto ui = std::make_shared<TicTacToe5x5_UI>();
            auto board = std::make_shared<TicTacToe5x5_Board>();
            auto players = ui->setup_players();

            bgf::GameEngine<char> game(board, players, ui);
            game.run();
            std::cout << "\n";
            break;
        }
        case 0:
            std::cout << "Goodbye!\n";
            break;
        default:
            std::cout << "Invalid choice. Try again.\n\n";
            break;
        }
    }

    return 0;
}