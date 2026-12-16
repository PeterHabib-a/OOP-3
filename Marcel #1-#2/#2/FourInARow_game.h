#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <vector>

class FourInARow_Board : public bgf::Board<char> {
private:
    char blank_symbol = '.';

public:
    FourInARow_Board();

    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    bool game_is_over(const bgf::Player<char>& player) const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class FourInARow_UI : public bgf::ConsoleUI<char> {
public:
    FourInARow_UI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
    void display_board_matrix(const std::vector<std::vector<char>>& matrix) const override;
};