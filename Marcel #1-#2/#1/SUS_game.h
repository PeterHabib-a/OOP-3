#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <vector>

class SUS_Board : public bgf::Board<char> {
private:
    char blank_symbol = '.';
    char sym_p1 = 'S';
    char sym_p2 = 'U';
    int score_p1 = 0;
    int score_p2 = 0;

    int count_sus_lines() const;

public:
    SUS_Board();

    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    bool game_is_over(const bgf::Player<char>& player) const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    int get_score(char symbol) const;
};

class SUS_UI : public bgf::ConsoleUI<char> {
public:
    SUS_UI();

    void display_board_matrix(const std::vector<std::vector<char>>& matrix) const override;
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
