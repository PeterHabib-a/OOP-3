#include "Misere_TicTacToe.h"

#include <algorithm>
#include <iostream>
#include <limits>
#include <string>

namespace
{
    constexpr char EMPTY = ' ';

    bool all_three(char a, char b, char c, char symbol)
    {
        return a == symbol && b == symbol && c == symbol;
    }

    char other_symbol(char symbol)
    {
        return symbol == 'X' ? 'O' : 'X';
    }

    int solve_misere(const MisereTicTacToeBoard &board, char to_move, char ai_symbol,
                     int ply, int alpha, int beta)
    {
        const char last_mover = other_symbol(to_move);
        const bgf::Player<char> last_player("", last_mover, bgf::PlayerType::HUMAN);
        if (board.is_lose(last_player))
            return last_mover == ai_symbol ? -100 + ply : 100 - ply;
        if (board.is_draw(last_player))
            return 0;

        const bool maximizing = to_move == ai_symbol;
        int best = maximizing ? -1000 : 1000;
        for (const auto &move : board.get_valid_moves(to_move))
        {
            auto copy = board.clone();
            auto *next = dynamic_cast<MisereTicTacToeBoard *>(copy.get());
            if (!next || !next->update_board(move))
                continue;

            const int score = solve_misere(*next, other_symbol(to_move), ai_symbol,
                                           ply + 1, alpha, beta);
            if (maximizing)
            {
                best = std::max(best, score);
                alpha = std::max(alpha, best);
            }
            else
            {
                best = std::min(best, score);
                beta = std::min(beta, best);
            }
            if (beta <= alpha)
                break;
        }
        return best == -1000 || best == 1000 ? 0 : best;
    }

}

MisereTicTacToeBoard::MisereTicTacToeBoard() : bgf::Board<char>(3, 3, EMPTY) {}

bool MisereTicTacToeBoard::update_board(const bgf::Move<char> &move)
{
    int row = move.get_x(), column = move.get_y();
    char symbol = move.get_symbol();
    if (!in_bounds(row, column) || board[row][column] != EMPTY ||
        (symbol != 'X' && symbol != 'O'))
        return false;
    board[row][column] = symbol;
    ++n_moves;
    return true;
}

bool MisereTicTacToeBoard::has_line(char symbol) const
{
    for (int i = 0; i < 3; ++i)
    {
        if (all_three(board[i][0], board[i][1], board[i][2], symbol) ||
            all_three(board[0][i], board[1][i], board[2][i], symbol))
            return true;
    }
    return all_three(board[0][0], board[1][1], board[2][2], symbol) ||
           all_three(board[0][2], board[1][1], board[2][0], symbol);
}

bool MisereTicTacToeBoard::is_win(const bgf::Player<char> &player) const
{
    // The engine checks the player who just moved. In misere play, a line by
    // that player is a loss; the other player is therefore the winner.
    return n_moves > 0 && has_line(player.get_symbol() == 'X' ? 'O' : 'X');
}

bool MisereTicTacToeBoard::is_lose(const bgf::Player<char> &player) const
{
    return has_line(player.get_symbol());
}

bool MisereTicTacToeBoard::is_draw(const bgf::Player<char> &) const
{
    return n_moves == 9 && !has_line('X') && !has_line('O');
}

std::unique_ptr<bgf::Board<char>> MisereTicTacToeBoard::clone() const
{
    return std::make_unique<MisereTicTacToeBoard>(*this);
}

std::vector<bgf::Move<char>> MisereTicTacToeBoard::get_valid_moves(char symbol) const
{
    std::vector<bgf::Move<char>> moves;
    for (int r = 0; r < 3; ++r)
        for (int c = 0; c < 3; ++c)
            if (board[r][c] == EMPTY)
                moves.emplace_back(r, c, symbol);
    return moves;
}

MisereTicTacToeAIPlayer::MisereTicTacToeAIPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI)
{
}

std::optional<bgf::Move<char>> MisereTicTacToeAIPlayer::choose_move()
{
    const auto *board = dynamic_cast<const MisereTicTacToeBoard *>(this->get_board_ptr());
    if (!board)
        return std::nullopt;

    const auto moves = board->get_valid_moves(this->symbol);
    std::optional<bgf::Move<char>> best_move;
    int best_score = -1000;
    int alpha = -1000;
    for (const auto &move : moves)
    {
        auto copy = board->clone();
        auto *next = dynamic_cast<MisereTicTacToeBoard *>(copy.get());
        if (!next || !next->update_board(move))
            continue;

        const int score = solve_misere(*next, other_symbol(this->symbol), this->symbol,
                                       1, alpha, 1000);
        if (!best_move || score > best_score)
        {
            best_score = score;
            best_move = move;
        }
        alpha = std::max(alpha, best_score);
    }
    return best_move;
}

MisereTicTacToeUI::MisereTicTacToeUI() : bgf::ConsoleUI<char>(3) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2> MisereTicTacToeUI::setup_players()
{
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players;
    for (int i = 0; i < 2; ++i)
    {
        char symbol = i == 0 ? 'X' : 'O';
        std::string label = i == 0 ? "Player X" : "Player O";
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);
        if (type == bgf::PlayerType::RANDOM)
            players[i] = std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        else if (type == bgf::PlayerType::AI)
            players[i] = std::make_shared<MisereTicTacToeAIPlayer>(name, symbol);
        else
            players[i] = std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
    }
    return players;
}

std::optional<bgf::Move<char>> MisereTicTacToeUI::get_human_move(const bgf::Player<char> &player)
{
    int row, column;
    std::cout << player.get_name() << " (" << player.get_symbol()
              << "), enter row and column (0-2): ";
    if (!(std::cin >> row >> column))
    {
        if (std::cin.eof())
            return std::nullopt;
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return std::nullopt;
    }
    return bgf::Move<char>(row, column, player.get_symbol());
}
