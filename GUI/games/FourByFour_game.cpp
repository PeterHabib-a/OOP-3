#include "FourByFour_Game.h"
#include <cmath>
#include <iostream>
#include <limits>

using namespace std;

FourByFour_Board::FourByFour_Board() : bgf::Board<char>(4, 4, '.') {
    char initial_row0[4] = { 'O', 'X', 'O', 'X' };
    char initial_row3[4] = { 'X', 'O', 'X', 'O' };

    for (int j = 0; j < columns; ++j) {
        board[0][j] = initial_row0[j];
        board[1][j] = blank_symbol;
        board[2][j] = blank_symbol;
        board[3][j] = initial_row3[j];
    }
}

bool FourByFour_Board::is_adjacent_orthogonal(int fx, int fy, int tx, int ty) const {
    return (abs(fx - tx) + abs(fy - ty)) == 1;
}

bool FourByFour_Board::update_board(const bgf::Move<char>& move) {
    auto origin = move.get_origin();
    if (!origin.has_value()) {
        return false;
    }

    int fx = origin->first;
    int fy = origin->second;
    int tx = move.get_x();
    int ty = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(fx, fy) || !in_bounds(tx, ty)) {
        return false;
    }

    if (board[fx][fy] != sym) {
        return false;
    }

    if (board[tx][ty] != blank_symbol) {
        return false;
    }

    if (!is_adjacent_orthogonal(fx, fy, tx, ty)) {
        return false;
    }

    board[tx][ty] = sym;
    board[fx][fy] = blank_symbol;
    ++n_moves;
    return true;
}

bool FourByFour_Board::has_three_in_a_row(char sym) const {
	// Check rows and columns for three in a row
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c <= 1; ++c) {
            if (board[r][c] == sym && board[r][c + 1] == sym && board[r][c + 2] == sym) {
                return true;
            }
        }
    }

	// Check columns for three in a row
     for (int c = 0; c < 4; ++c) {
        for (int r = 0; r <= 1; ++r) {
            if (board[r][c] == sym && board[r + 1][c] == sym && board[r + 2][c] == sym) {
                return true;
            }
        }
    }

	 //main diagonals of length 4
    for (int i = 0; i <= 1; ++i) {
        if (board[i][i] == sym && board[i + 1][i + 1] == sym && board[i + 2][i + 2] == sym) {
            return true;
        }
        if (board[i][3 - i] == sym && board[i + 1][2 - i] == sym && board[i + 2][1 - i] == sym) {
            return true;
        }
    }

    // check diagonals of length 3
    if ((board[1][0] == sym && board[2][1] == sym && board[3][2] == sym) ||
        (board[0][1] == sym && board[1][2] == sym && board[2][3] == sym) ||
        (board[0][2] == sym && board[1][1] == sym && board[2][0] == sym) ||
        (board[1][3] == sym && board[2][2] == sym && board[3][1] == sym)) {
        return true;
    }

    return false;
}

bool FourByFour_Board::is_win(const bgf::Player<char>& player) const {
    return has_three_in_a_row(player.get_symbol());
}

bool FourByFour_Board::is_lose(const bgf::Player<char>& player) const {
    char opp = (player.get_symbol() == 'X') ? 'O' : 'X';
    return has_three_in_a_row(opp);
}

bool FourByFour_Board::is_draw(const bgf::Player<char>&) const {
    return false;
}

std::vector<bgf::Move<char>> FourByFour_Board::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> valid;
    const int dx[4] = { -1, 1, 0, 0 };
    const int dy[4] = { 0, 0, -1, 1 };

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] == symbol) {
                for (int k = 0; k < 4; ++k) {
                    int nr = r + dx[k];
                    int nc = c + dy[k];
                    if (in_bounds(nr, nc) && board[nr][nc] == blank_symbol) {
                        valid.emplace_back(nr, nc, symbol, r, c);
                    }
                }
            }
        }
    }
    return valid;
}
// FourByFour_UI implementation
FourByFour_UI::FourByFour_UI(int width) : bgf::ConsoleUI<char>(width) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FourByFour_UI::setup_players() {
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

std::optional<bgf::Move<char>> FourByFour_UI::get_human_move(const bgf::Player<char>& player) {
    int fx, fy, tx, ty;
    cout << player.get_name() << " (" << player.get_symbol()
        << ") enter move [from_row from_col to_row to_col]: ";

    if (!(cin >> fx >> fy >> tx >> ty)) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        return nullopt;
    }

    return bgf::Move<char>(tx, ty, player.get_symbol(), fx, fy);
}