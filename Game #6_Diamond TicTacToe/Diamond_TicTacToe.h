#pragma once

#include "BoardGame_Framework.h"

#include <array>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

// The playable cells are the 13 positions of a 5x5 diamond: rows have widths
// 1, 3, 5, 3, 1. A win requires a 3-cell and a 4-cell line in different
// directions, and the two lines must share exactly one cell.
class DiamondTicTacToeBoard : public bgf::Board<char> {
public:
    DiamondTicTacToeBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
    std::vector<std::vector<char>> get_display_matrix() const override;
    bool is_playable(int row, int column) const;
    int heuristic(char symbol) const;

private:
    struct Line {
        std::vector<std::pair<int, int>> cells;
        int direction;
    };

    std::vector<Line> lines;
    std::vector<std::vector<std::pair<int, int>>> winning_patterns;
    bool has_required_pair(char symbol) const;
};

class DiamondTicTacToeAIPlayer : public bgf::Player<char> {
public:
    DiamondTicTacToeAIPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

class DiamondTicTacToeUI : public bgf::ConsoleUI<char> {
public:
    DiamondTicTacToeUI();
    void display_board_matrix(const std::vector<std::vector<char>>& matrix) const override;
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
