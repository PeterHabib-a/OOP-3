#pragma once
#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>
class TicTacToe5x5_Board:public bgf::Board<char>
{
private:
    //private Data Members
    inline static const int Board_Size = 5;
    inline static const char space = ' ';
    inline static const int Row_Sequence = 3;
    inline static const int Max_Moves = 24;

public:
    //constructor
    TicTacToe5x5_Board();

    //InterFace methods
    bool update_board(const bgf::Move<char>& move) override;
    int CountThree_inRow(char symbol) const; //count The Number of the most three-in-a-row sequence
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool undo_move(const bgf::Move<char>& move)override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class TicTacToe5x5_AIPlayer :public bgf::Player<char> {
private:
    inline static const int Max_Depth = 4;
    char opponent_symbol() const;
    int minimax(TicTacToe5x5_Board& sim, int depth, int alpha, int beta, bool is_maximizing) const;
public:
    TicTacToe5x5_AIPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

class TicTacToe5x5_UI :public bgf::ConsoleUI<char>
{
    //By This class the user can play this game
public:
    TicTacToe5x5_UI();
    void display_board_matrix(const std::vector<std::vector<char>>& matrix) const override;
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;

};


