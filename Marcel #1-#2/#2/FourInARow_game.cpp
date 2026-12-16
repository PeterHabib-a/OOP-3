#include "FourInARow_game.h"
#include <iomanip>
#include <iostream>
#include <limits>

using namespace std;

FourInARow_Board::FourInARow_Board() : bgf::Board<char>(6, 7, '.') {}

bool FourInARow_Board::update_board(const bgf::Move<char>& move) {
    int c = move.get_y();
    char sym = move.get_symbol();

    if (c < 0 || c >= columns) {
        return false;
    }

    for (int r = rows - 1; r >= 0; --r) {
        if (board[r][c] == blank_symbol) {
            board[r][c] = sym;
            ++n_moves;
            return true;
        }
    }

    return false;
}

bool FourInARow_Board::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();
    //----
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c <= columns - 4; ++c) {
            if (board[r][c] == s && board[r][c + 1] == s &&
                board[r][c + 2] == s && board[r][c + 3] == s) {
                return true;
            }
        }
    }

    // |||||||
    for (int r = 0; r <= rows - 4; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] == s && board[r + 1][c] == s &&
                board[r + 2][c] == s && board[r + 3][c] == s) {
                return true;
            }
        }
    }

    //
    for (int r = 0; r <= rows - 4; ++r) {
        for (int c = 0; c <= columns - 4; ++c) {
            if (board[r][c] == s && board[r + 1][c + 1] == s &&
                board[r + 2][c + 2] == s && board[r + 3][c + 3] == s) {
                return true;
            }
        }
    }

    // 
    for (int r = 0; r <= rows - 4; ++r) {
        for (int c = 3; c < columns; ++c) {
            if (board[r][c] == s && board[r + 1][c - 1] == s &&
                board[r + 2][c - 2] == s && board[r + 3][c - 3] == s) {
                return true;
            }
        }
    }

    return false;
}

bool FourInARow_Board::is_draw(const bgf::Player<char>& player) const {
    if (is_win(player)) return false;
    return (n_moves >= rows * columns);
}

bool FourInARow_Board::game_is_over(const bgf::Player<char>& player) const {
    return is_win(player) || is_lose(player) || is_draw(player);
}

vector<bgf::Move<char>> FourInARow_Board::get_valid_moves(char symbol) const {
    vector<bgf::Move<char>> moves;
    for (int c = 0; c < columns; ++c) {
        for (int r = rows - 1; r >= 0; --r) {
            if (board[r][c] == blank_symbol) {
                moves.emplace_back(r, c, symbol);
                break;
            }
        }
    }
    return moves;
}

FourInARow_UI::FourInARow_UI() : bgf::ConsoleUI<char>(3) {}

array<shared_ptr<bgf::Player<char>>, 2> FourInARow_UI::setup_players() {
    array<shared_ptr<bgf::Player<char>>, 2> players;
    char symbols[2] = { 'X', 'O' };
    string labels[2] = { "Player 1 (X)", "Player 2 (O)" };

    for (int i = 0; i < 2; ++i) {
        string name = prompt_player_name(labels[i]);
        bgf::PlayerType type = prompt_player_type(labels[i]);

        if (type == bgf::PlayerType::RANDOM) {
            players[i] = make_shared<bgf::RandomPlayer<char>>(name, symbols[i]);
        }
        else {
            players[i] = make_shared<bgf::Player<char>>(name, symbols[i], type);
        }
    }

    return players;
}

optional<bgf::Move<char>> FourInARow_UI::get_human_move(const bgf::Player<char>& player) {
    int c;
    cout << player.get_name() << " (" << player.get_symbol()
        << "), enter column (0-6): ";
    if (!(cin >> c)) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        return nullopt;
    }
    return bgf::Move<char>(0, c, player.get_symbol());
}

void FourInARow_UI::display_board_matrix(const vector<vector<char>>& matrix) const {
    if (matrix.empty() || matrix[0].empty()) return;

    int rows = static_cast<int>(matrix.size());
    int cols = static_cast<int>(matrix[0].size());

    cout << "\n   ";
    for (int j = 0; j < cols; ++j) {
        cout << "  " << j << "  ";
    }
    cout << "\n   " << string(cols * 5 + 1, '-') << "\n";

    for (int i = 0; i < rows; ++i) {
        cout << setw(2) << i << " |";
        for (int j = 0; j < cols; ++j) {
            cout << " " << matrix[i][j] << "  |";
        }
        cout << "\n   " << string(cols * 5 + 1, '-') << "\n";
    }
    cout << endl;
}