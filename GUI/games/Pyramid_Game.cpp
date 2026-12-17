#include "Pyramid_game.h"
#include <iostream>
#include <limits>

using namespace std;

Pyramid_Board::Pyramid_Board() : bgf::Board<char>(3, 5, ' ') {
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            board[i][j] = is_valid_cell(i, j) ? blank_symbol : invalid_symbol;
        }
    }
}

bool Pyramid_Board::is_valid_cell(int r, int c) const {
    if (!in_bounds(r, c)) {
        return false;
    }
    if (r == 0) return (c == 2);
    if (r == 1) return (c >= 1 && c <= 3);
    if (r == 2) return (c >= 0 && c <= 4);
    return false;
}

bool Pyramid_Board::update_board(const bgf::Move<char>& move) {
    int r = move.get_x();
    int c = move.get_y();
    char sym = move.get_symbol();

    if (!is_valid_cell(r, c)) {
        return false;
    }
    if (board[r][c] != blank_symbol) {
        return false;
    }

    board[r][c] = sym;
    ++n_moves;
    return true;
}

bool Pyramid_Board::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

    return (
        // أفقي
        (board[1][1] == s && board[1][2] == s && board[1][3] == s) ||
        (board[2][0] == s && board[2][1] == s && board[2][2] == s) ||
        (board[2][1] == s && board[2][2] == s && board[2][3] == s) ||
        (board[2][2] == s && board[2][3] == s && board[2][4] == s) ||
        // رأسي
        (board[0][2] == s && board[1][2] == s && board[2][2] == s) ||
        // قطري
        (board[0][2] == s && board[1][1] == s && board[2][0] == s) ||
        (board[0][2] == s && board[1][3] == s && board[2][4] == s)
        );
}

bool Pyramid_Board::is_draw(const bgf::Player<char>& player) const {
    if (is_win(player)) return false;
    return (n_moves >= 9);
}

bool Pyramid_Board::game_is_over(const bgf::Player<char>& player) const {
    return is_win(player) || is_lose(player) || is_draw(player);
}

vector<bgf::Move<char>> Pyramid_Board::get_valid_moves(char symbol) const {
    vector<bgf::Move<char>> moves;
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (is_valid_cell(i, j) && board[i][j] == blank_symbol) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

Pyramid_UI::Pyramid_UI() : bgf::ConsoleUI<char>(3) {}

void Pyramid_UI::display_board_matrix(const vector<vector<char>>& matrix) const {
    if (matrix.size() < 3 || matrix[0].size() < 5) return;

    cout << "\n";
    cout << "                +-----+\n";
    cout << "                |  " << matrix[0][2] << "  |\n";
    cout << "        +-----+-------+-----+\n";
    cout << "        |  " << matrix[1][1]
        << "  |   " << matrix[1][2]
        << "   |  " << matrix[1][3] << "  |\n";
    cout << "  +-----+-----+-------+-----+-----+\n";
    cout << "  |  " << matrix[2][0]
        << "  |  " << matrix[2][1]
        << "  |   " << matrix[2][2]
        << "   |  " << matrix[2][3]
        << "  |  " << matrix[2][4] << "  |\n";
    cout << "  +-----+-----+-------+-----+-----+\n\n";
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> Pyramid_UI::setup_players() {
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players;
    char symbols[2] = { 'X', 'O' };
    std::string labels[2] = { "Player 1 (X)", "Player 2 (O)" };

    for (int i = 0; i < 2; ++i) {
        std::string name = prompt_player_name(labels[i]);
        bgf::PlayerType type = prompt_player_type(labels[i]);

        if (type == bgf::PlayerType::RANDOM) {
            players[i] = std::make_shared<bgf::RandomPlayer<char>>(name, symbols[i]);
        }
        else {
            players[i] = std::make_shared<bgf::Player<char>>(name, symbols[i], type);
        }
    }

    return players;
}

optional<bgf::Move<char>> Pyramid_UI::get_human_move(const bgf::Player<char>& player) {
    int r, c;
    cout << player.get_name() << " (" << player.get_symbol()
        << "), enter row (0-2) and col (0-4): ";
    if (!(cin >> r >> c)) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        return nullopt;
    }
    return bgf::Move<char>(r, c, player.get_symbol());
}