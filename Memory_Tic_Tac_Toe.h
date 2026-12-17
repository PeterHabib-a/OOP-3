#pragma once
#include"BoardGame_Framework.h"

class Memory_Tic_Tac_Toe_Board :public bgf::Board<char>
{
private:
	inline static const int Board_Size = 3;
	inline static const char space = '-';
	inline static const char hidden = '#';
	inline static const int Max_Moves = 9;
public:
	Memory_Tic_Tac_Toe_Board();
	bool update_board(const bgf::Move<char>& move) override;
	bool is_win(const bgf::Player<char>& player) const override;
	bool is_draw(const bgf::Player<char>& player) const override;
	bool undo_move(const bgf::Move<char>& move) override;
	std::unique_ptr<bgf::Board<char>> clone() const override;
	std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
	std::vector<std::vector<char>> get_display_matrix() const override;
};

class Memory_Tic_Tac_Toe_AIPlayer : public bgf::Player<char>
{
private:
	bgf::Player<char> opponent;
	int minimax(Memory_Tic_Tac_Toe_Board& sim, int depth, int alpha, int beta, bool is_maximizing) const;
public:
	Memory_Tic_Tac_Toe_AIPlayer(std::string name, char symbol);
	std::optional<bgf::Move<char>> choose_move() override;
};

class Memory_Tic_Tac_Toe_UI :public bgf::ConsoleUI<char>
{
public:
	Memory_Tic_Tac_Toe_UI();
	void display_board_matrix(const std::vector<std::vector<char>>& matrix) const override;
	std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
	std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};

