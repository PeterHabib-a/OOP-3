#include "SUS_game.h"
#include <iostream>
#include <limits>

using namespace std;

SUS_Board::SUS_Board() : bgf::Board<char>(3, 3, '.') {}

int SUS_Board::count_sus_lines() const {
    int count = 0;

    const int lines[8][3][2] = {
        {{0, 0}, {0, 1}, {0, 2}},
        {{1, 0}, {1, 1}, {1, 2}},
        {{2, 0}, {2, 1}, {2, 2}},
        {{0, 0}, {1, 0}, {2, 0}},
        {{0, 1}, {1, 1}, {2, 1}},
        {{0, 2}, {1, 2}, {2, 2}},
        {{0, 0}, {1, 1}, {2, 2}},
        {{0, 2}, {1, 1}, {2, 0}}
    };

    for (int i = 0; i < 8; ++i) {
        char a = board[lines[i][0][0]][lines[i][0][1]];
        char b = board[lines[i][1][0]][lines[i][1][1]];
        char c = board[lines[i][2][0]][lines[i][2][1]];

        if (a == 'S' && b == 'U' && c == 'S') {
            ++count;
        }
    }

    return count;
}

bool SUS_Board::update_board(const bgf::Move<char>& move) {
    int r = move.get_x();
    int c = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(r, c)) {
        return false;
    }
    if (board[r][c] != blank_symbol) {
        return false;
    }
    if (sym != sym_p1 && sym != sym_p2) {
        return false;
    }

    int before = count_sus_lines();
    board[r][c] = sym;
    ++n_moves;
    int after = count_sus_lines();

    int gained = after - before;
    if (gained > 0) {
        if (sym == sym_p1) score_p1 += gained;
        else if (sym == sym_p2) score_p2 += gained;
    }

    return true;
}

int SUS_Board::get_score(char symbol) const {
    if (symbol == sym_p1) return score_p1;
    if (symbol == sym_p2) return score_p2;
    return 0;
}

bool SUS_Board::is_win(const bgf::Player<char>& player) const {
    if (n_moves < 9) return false;

    char s = player.get_symbol();
    if (s == sym_p1) return score_p1 > score_p2;
    if (s == sym_p2) return score_p2 > score_p1;
    return false;
}

bool SUS_Board::is_draw(const bgf::Player<char>& player) const {
    if (n_moves < 9) return false;
    if (is_win(player)) return false;
    return score_p1 == score_p2;
}

bool SUS_Board::game_is_over(const bgf::Player<char>& player) const {
    return (n_moves >= 9) || is_win(player) || is_lose(player) || is_draw(player);
}

vector<bgf::Move<char>> SUS_Board::get_valid_moves(char symbol) const {
    vector<bgf::Move<char>> moves;
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == blank_symbol) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

SUS_UI::SUS_UI() : bgf::ConsoleUI<char>(3) {}

void SUS_UI::display_board_matrix(const vector<vector<char>>& matrix) const {
    bgf::ConsoleUI<char>::display_board_matrix(matrix);
}

array<shared_ptr<bgf::Player<char>>, 2> SUS_UI::setup_players() {
    array<shared_ptr<bgf::Player<char>>, 2> players;
    char symbols[2] = { 'S', 'U' };
    string labels[2] = { "Player 1 (S)", "Player 2 (U)" };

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

optional<bgf::Move<char>> SUS_UI::get_human_move(const bgf::Player<char>& player) {
    int r, c;
    cout << player.get_name() << " (" << player.get_symbol()
        << "), enter row (0-2) and col (0-2): ";
    if (!(cin >> r >> c)) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        return nullopt;
    }
    return bgf::Move<char>(r, c, player.get_symbol());
}