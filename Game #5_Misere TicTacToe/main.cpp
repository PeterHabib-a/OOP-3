#include "Misere_TicTacToe.h"

int main() {
    auto ui = std::make_shared<MisereTicTacToeUI>();
    auto board = std::make_shared<MisereTicTacToeBoard>();
    bgf::GameEngine<char> game(board, ui->setup_players(), ui);
    game.run();
}
