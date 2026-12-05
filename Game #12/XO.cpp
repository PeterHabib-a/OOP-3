#include "../BoardGame_Framework.h"

using std::string;

class XO : public bgf::Board<char>
{
private:
    inline static char empty = '-';
    int done = 0;

    bool ValidMove(int i, int j) const {
        if (i < 0 || i > 2 || j < 0 || j > 2) return false;
        return board[i][j] == empty;
    }

    bool IsWin(char c) const {
        return RowWin(c) || ColumnWin(c) || DiagonalWin(c);
    }

    bool RowWin(char c) const {
        for (int i = 0; i < 3; i++) {
            bool yes = true;
            for (int j = 0; j < 3; j++) {
                if (board[i][j] != c) {
                    yes = false;
                    break;
                }
            }
            if (yes) return true;
        }
        return false;
    }

    bool ColumnWin(char c) const {
        for (int j = 0; j < 3; j++) {
            bool yes = true;
            for (int i = 0; i < 3; i++) {
                if (board[i][j] != c) {
                    yes = false;
                    break;
                }
            }
            if (yes) return true;
        }
        return false;
    }

    bool DiagonalWin(char c) const {
        bool d1 = true, d2 = true;
        for (int i = 0; i < 3; i++) {
            if (board[i][i] != c) d1 = false;
            if (board[i][2 - i] != c) d2 = false;
        }
        return d1 || d2;
    }

public:
    bgf::GameStatus status = bgf::GameStatus::IN_PROGRESS;

    XO() : bgf::Board<char>(3, 3, empty) {}

    bool update_board(const bgf::Move<char>& move) override {
        int i = move.get_y();
        int j = move.get_x();
        if (!ValidMove(i, j)) return false;

        board[i][j] = move.get_symbol();
        ++done;
        ++n_moves;
        return true;
    }

    bool is_win(const bgf::Player<char>& player) const override {
        return IsWin(player.get_symbol());
    }

    bool is_draw(const bgf::Player<char>& player) const override {
        return done == 9 && !is_win(player);
    }

    std::unique_ptr<bgf::Board<char>> clone() const override {
        return std::make_unique<XO>(*this);
    }

    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override {
        std::vector<bgf::Move<char>> moves;
        for (int i = 0; i < 3; i++) {
            for (int j = 0; j < 3; j++) {
                if (board[i][j] == empty)
                    moves.emplace_back(j, i, symbol);
            }
        }
        return moves;
    }

    string GetBoardDrawing(int row) const {
        if (row < 0 || row > 2) return "";
        string s = "| ";
        for (int i = 0; i < 3; i++) {
            s += board[row][i];
            s += " | ";
        }
        s.pop_back();
        return s;
    }

    char GetCell(int row, int column) const {
        if (row < 0 || row > 2 || column < 0 || column > 2) return empty;
        return board[row][column];
    }
};
