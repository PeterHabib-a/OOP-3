#include "Diamond_TicTacToe.h"

int main() {
    auto ui = std::make_shared<DiamondTicTacToeUI>();
    auto board = std::make_shared<DiamondTicTacToeBoard>();
    bgf::GameEngine<char> game(board, ui->setup_players(), ui);
    game.run();
}
