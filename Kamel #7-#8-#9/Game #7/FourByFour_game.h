#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class FourByFour_Board : public bgf::Board<char> {
private:
    char blank_symbol = '.';

    bool is_adjacent_orthogonal(int fx, int fy, int tx, int ty) const;
    bool has_three_in_a_row(char sym) const;

public:
    FourByFour_Board();

    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class FourByFour_UI : public bgf::ConsoleUI<char> {
public:
    explicit FourByFour_UI(int width = 3);

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};