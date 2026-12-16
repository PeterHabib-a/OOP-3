#include "Numerical_Game.h"

#include <limits>

NumericalBoard::NumericalBoard() : bgf::Board<int>(3, 3, BLANK) {}

bool NumericalBoard::used_numbers(int number) const {
    for (int row = 0; row < rows; row++) {
        for (int column = 0; column < columns; column++) {
            if (board[row][column] == number) return true;
        }
    }
    return false;
}

bool NumericalBoard::is_line_sum_15(int a, int b, int c) const {
    return a != BLANK && b != BLANK && c != BLANK && a + b + c == 15;
}

bool NumericalBoard::update_board(const bgf::Move<int>& move) {
    int row = move.get_x();
    int column = move.get_y();
    int number = move.get_symbol();

    if (!in_bounds(row, column) || board[row][column] != BLANK) return false;
    if (number < 1 || number > 9 || used_numbers(number)) return false;
    if ((n_moves + number) % 2 == 0) return false;

    board[row][column] = number;
    n_moves++;
    return true;
}

bool NumericalBoard::is_win(const bgf::Player<int>&) const {
    for (int i = 0; i < 3; i++) {
        if (is_line_sum_15(board[i][0], board[i][1], board[i][2]) ||
            is_line_sum_15(board[0][i], board[1][i], board[2][i]))
            return true;
    }

    return is_line_sum_15(board[0][0], board[1][1], board[2][2]) ||
           is_line_sum_15(board[0][2], board[1][1], board[2][0]);
}

bool NumericalBoard::is_draw(const bgf::Player<int>& player) const {
    return n_moves == 9 && !is_win(player);
}

bool NumericalBoard::undo_move(const bgf::Move<int>& move) {
    int row = move.get_x();
    int column = move.get_y();

    if (!in_bounds(row, column) || board[row][column] == BLANK) return false;

    board[row][column] = BLANK;
    n_moves--;
    return true;
}

std::vector<bgf::Move<int>> NumericalBoard::get_valid_moves(int symbol) const {
    std::vector<bgf::Move<int>> moves;

    for (int row = 0; row < rows; row++) {
        for (int column = 0; column < columns; column++) {
            if (board[row][column] != BLANK) continue;

            for (int number = 1; number <= 9; number++) {
                if (number % 2 == symbol % 2 && !used_numbers(number))
                    moves.emplace_back(row, column, number);
            }
        }
    }

    return moves;
}

NumericalUI::NumericalUI() : bgf::ConsoleUI<int>(3) {}

std::array<std::shared_ptr<bgf::Player<int>>, 2> NumericalUI::setup_players() {
    std::array<std::shared_ptr<bgf::Player<int>>, 2> players;

    for (int i = 0; i < 2; i++) {
        int first_number = (i == 0) ? 1 : 2;
        std::string label = (i == 0)
            ? "Player 1 (odd numbers)"
            : "Player 2 (even numbers)";

        std::string name = prompt_player_name(label);
        std::cout << "Choose player type:\n1. Human\n2. Random Computer\n> ";

        int choice;
        while (!(std::cin >> choice) || choice < 1 || choice > 2) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Enter 1 or 2: ";
        }

        if (choice == 2) {
            players[i] = std::make_shared<bgf::RandomPlayer<int>>(name, first_number);
        } else {
            players[i] = std::make_shared<bgf::Player<int>>(
                name, first_number, bgf::PlayerType::HUMAN);
        }
    }

    return players;
}

std::optional<bgf::Move<int>> NumericalUI::get_human_move(
    const bgf::Player<int>& player) {
    int row, column, number;

    std::cout << player.get_name() << "'s turn. Enter row, column, and ";
    if (player.get_symbol() % 2 != 0)
        std::cout << "odd number (1, 3, 5, 7, 9): ";
    else
        std::cout << "even number (2, 4, 6, 8): ";

    if (!(std::cin >> row >> column >> number)) {
        if (std::cin.eof()) return std::nullopt;
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return std::nullopt;
    }

    return bgf::Move<int>(row, column, number);
}
