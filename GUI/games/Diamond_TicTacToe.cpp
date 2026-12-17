#include "Diamond_TicTacToe.h"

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

    constexpr int WIN_SCORE = 1000000;

    int solve_diamond(const DiamondTicTacToeBoard &board, char to_move, char ai_symbol,
                      int depth, int ply, int alpha, int beta)
    {
        const char last_mover = other_symbol(to_move);
        const bgf::Player<char> last_player("", last_mover, bgf::PlayerType::HUMAN);
        if (board.is_win(last_player))
            return last_mover == ai_symbol ? WIN_SCORE - ply : -WIN_SCORE + ply;
        if (board.is_draw(last_player))
            return 0;
        if (depth == 0)
            return board.heuristic(ai_symbol);

        const bool maximizing = to_move == ai_symbol;
        int best = maximizing ? -WIN_SCORE : WIN_SCORE;
        for (const auto &move : board.get_valid_moves(to_move))
        {
            auto copy = board.clone();
            auto *next = dynamic_cast<DiamondTicTacToeBoard *>(copy.get());
            if (!next || !next->update_board(move))
                continue;

            const int score = solve_diamond(*next, other_symbol(to_move), ai_symbol,
                                            depth - 1, ply + 1, alpha, beta);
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
        return best == -WIN_SCORE || best == WIN_SCORE ? board.heuristic(ai_symbol) : best;
    }

}

DiamondTicTacToeBoard::DiamondTicTacToeBoard() : bgf::Board<char>(5, 5, EMPTY)
{
    const int row_start[] = {2, 1, 0, 1, 2};
    const int row_width[] = {1, 3, 5, 3, 1};
    // Direction IDs: horizontal, vertical, diagonal down-right, diagonal down-left.
    const int dr[] = {0, 1, 1, 1};
    const int dc[] = {1, 0, 1, -1};
    for (int r = 0; r < 5; ++r)
    {
        for (int c = row_start[r]; c < row_start[r] + row_width[r]; ++c)
        {
            for (int d = 0; d < 4; ++d)
            {
                for (int length : {3, 4})
                {
                    std::vector<std::pair<int, int>> cells;
                    for (int k = 0; k < length; ++k)
                    {
                        int rr = r + k * dr[d], cc = c + k * dc[d];
                        if (!is_playable(rr, cc))
                        {
                            cells.clear();
                            break;
                        }
                        cells.emplace_back(rr, cc);
                    }
                    if (static_cast<int>(cells.size()) == length)
                        lines.push_back({std::move(cells), d});
                }
            }
        }
    }

    for (const Line &short_line : lines)
    {
        if (short_line.cells.size() != 3)
            continue;
        for (const Line &long_line : lines)
        {
            if (long_line.cells.size() != 4 || long_line.direction == short_line.direction)
                continue;
            int shared = 0;
            for (const auto &cell : short_line.cells)
                if (std::find(long_line.cells.begin(), long_line.cells.end(), cell) != long_line.cells.end())
                    ++shared;
            if (shared != 1)
                continue;

            std::vector<std::pair<int, int>> pattern = short_line.cells;
            for (const auto &cell : long_line.cells)
                if (std::find(pattern.begin(), pattern.end(), cell) == pattern.end())
                    pattern.push_back(cell);
            winning_patterns.push_back(std::move(pattern));
        }
    }
}

bool DiamondTicTacToeBoard::is_playable(int row, int column) const
{
    if (!in_bounds(row, column))
        return false;
    static const bool playable[5][5] = {
        {false, false, true, false, false},
        {false, true, true, true, false},
        {true, true, true, true, true},
        {false, true, true, true, false},
        {false, false, true, false, false}};
    return playable[row][column];
}

bool DiamondTicTacToeBoard::update_board(const bgf::Move<char> &move)
{
    int row = move.get_x(), column = move.get_y();
    char symbol = move.get_symbol();
    if (!is_playable(row, column) || board[row][column] != EMPTY ||
        (symbol != 'X' && symbol != 'O'))
        return false;
    board[row][column] = symbol;
    ++n_moves;
    return true;
}

bool DiamondTicTacToeBoard::has_required_pair(char symbol) const
{
    for (const Line &short_line : lines)
    {
        if (short_line.cells.size() != 3)
            continue;
        bool short_complete = true;
        for (auto [r, c] : short_line.cells)
            if (board[r][c] != symbol)
                short_complete = false;
        if (!short_complete)
            continue;

        for (const Line &long_line : lines)
        {
            if (long_line.cells.size() != 4 || long_line.direction == short_line.direction)
                continue;
            int shared = 0;
            bool long_complete = true;
            for (auto [r, c] : long_line.cells)
            {
                if (board[r][c] != symbol)
                    long_complete = false;
                for (auto [sr, sc] : short_line.cells)
                    if (r == sr && c == sc)
                        ++shared;
            }
            if (long_complete && shared == 1)
                return true;
        }
    }
    return false;
}

bool DiamondTicTacToeBoard::is_win(const bgf::Player<char> &player) const
{
    return has_required_pair(player.get_symbol());
}

bool DiamondTicTacToeBoard::is_draw(const bgf::Player<char> &) const
{
    return n_moves == 13 && !has_required_pair('X') && !has_required_pair('O');
}

std::unique_ptr<bgf::Board<char>> DiamondTicTacToeBoard::clone() const
{
    return std::make_unique<DiamondTicTacToeBoard>(*this);
}

int DiamondTicTacToeBoard::heuristic(char symbol) const
{
    static constexpr int pattern_scores[] = {1, 2, 5, 12, 35, 120, 100000};
    const char opponent = symbol == 'X' ? 'O' : 'X';
    int score = 0;
    for (const auto &pattern : winning_patterns)
    {
        int own = 0;
        bool blocked = false;
        for (const auto &[r, c] : pattern)
        {
            if (board[r][c] == opponent)
            {
                blocked = true;
                break;
            }
            if (board[r][c] == symbol)
                ++own;
        }
        if (!blocked)
            score += pattern_scores[own];
    }

    for (const auto &pattern : winning_patterns)
    {
        int opponent_count = 0;
        bool blocked = false;
        for (const auto &[r, c] : pattern)
        {
            if (board[r][c] == symbol)
            {
                blocked = true;
                break;
            }
            if (board[r][c] == opponent)
                ++opponent_count;
        }
        if (!blocked)
            score -= pattern_scores[opponent_count];
    }
    return score;
}

DiamondTicTacToeAIPlayer::DiamondTicTacToeAIPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI)
{
}

std::optional<bgf::Move<char>> DiamondTicTacToeAIPlayer::choose_move()
{
    const auto *board = dynamic_cast<const DiamondTicTacToeBoard *>(this->get_board_ptr());
    if (!board)
        return std::nullopt;

    const auto moves = board->get_valid_moves(this->symbol);
    std::optional<bgf::Move<char>> best_move;
    int best_score = -WIN_SCORE;
    int alpha = -WIN_SCORE;
    for (const auto &move : moves)
    {
        auto copy = board->clone();
        auto *next = dynamic_cast<DiamondTicTacToeBoard *>(copy.get());
        if (!next || !next->update_board(move))
            continue;

        const int score = solve_diamond(*next, other_symbol(this->symbol), this->symbol,
                                         3, 1, alpha, WIN_SCORE);
        if (!best_move || score > best_score)
        {
            best_score = score;
            best_move = move;
        }
        alpha = std::max(alpha, best_score);
    }
    return best_move;
}

std::vector<bgf::Move<char>> DiamondTicTacToeBoard::get_valid_moves(char symbol) const
{
    std::vector<bgf::Move<char>> moves;
    for (int r = 0; r < 5; ++r)
        for (int c = 0; c < 5; ++c)
            if (is_playable(r, c) && board[r][c] == EMPTY)
                moves.emplace_back(r, c, symbol);
    return moves;
}

std::vector<std::vector<char>> DiamondTicTacToeBoard::get_display_matrix() const
{
    auto display = board;
    for (int r = 0; r < 5; ++r)
        for (int c = 0; c < 5; ++c)
            if (!is_playable(r, c))
                display[r][c] = ' ';
    return display;
}

DiamondTicTacToeUI::DiamondTicTacToeUI() : bgf::ConsoleUI<char>(3) {}

void DiamondTicTacToeUI::display_board_matrix(const std::vector<std::vector<char>> &matrix) const
{
    std::cout << "\nDiamond board (row column, coordinates 0-4):\n";
    const int first[] = {2, 1, 0, 1, 2};
    const int count[] = {1, 3, 5, 3, 1};
    for (int r = 0; r < 5; ++r)
    {
        std::cout << std::string(static_cast<std::size_t>(first[r] * 4), ' ');
        for (int c = first[r]; c < first[r] + count[r]; ++c)
            std::cout << '[' << r << ',' << c << ':' << matrix[r][c] << "] ";
        std::cout << '\n';
    }
    std::cout << '\n';
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> DiamondTicTacToeUI::setup_players()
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
            players[i] = std::make_shared<DiamondTicTacToeAIPlayer>(name, symbol);
        else
            players[i] = std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
    }
    return players;
}

std::optional<bgf::Move<char>> DiamondTicTacToeUI::get_human_move(const bgf::Player<char> &player)
{
    int row, column;
    std::cout << player.get_name() << " (" << player.get_symbol()
              << "), enter playable row and column (0-4): ";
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
