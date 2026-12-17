#include "BoardGame_Framework.h"
#include "SUS_game.h"
#include "FourInARow_game.h"
#include "TicTacToe5x5_Game.h"
#include "Word_Tic_Tac_Toe.h"
#include "Misere_TicTacToe.h"
#include "Diamond_TicTacToe.h"
#include "FourByFour_game.h"
#include "Numerical_Game.h"
#include "Pyramid_Game.h"
#include "Memory_Tic_Tac_Toe.h"

#include "imgui.h"
#include "imgui_impl_win32.h"
#include "imgui_impl_dx11.h"

#include <d3d11.h>
#include <tchar.h>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <string>
#include <vector>

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "d3dcompiler.lib")
#pragma comment(lib, "dxgi.lib")

// DirectX11 globals
static ID3D11Device* g_pd3dDevice = nullptr;
static ID3D11DeviceContext* g_pd3dDeviceContext = nullptr;
static IDXGISwapChain* g_pSwapChain = nullptr;
static bool                     g_SwapChainOccluded = false;
static UINT                     g_ResizeWidth = 0, g_ResizeHeight = 0;
static ID3D11RenderTargetView* g_mainRenderTargetView = nullptr;

bool CreateDeviceD3D(HWND hWnd);
void CleanupDeviceD3D();
void CreateRenderTarget();
void CleanupRenderTarget();
LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

enum class ScreenMode {
    GameHub,
    ActiveGame
};

enum class OutcomeType {
    None,
    Player1Win,
    Player2Win,
    Draw
};

struct GameEntry {
    int id;
    std::string title;
    std::string subtitle;
};

struct DemoTicTacToe {
    std::array<char, 9> grid{};
    char current_player = 'X';
    std::string p1_name = "Player X";
    std::string p2_name = "Player O";
    bool p1_is_ai = false;
    bool p2_is_ai = false;
    float ai_timer = 0.0f;
    std::string status;
    OutcomeType outcome = OutcomeType::None;
    int last_idx = -1;

    DemoTicTacToe() { reset(); }

    void set_players(const std::string& n1, bool ai1, const std::string& n2, bool ai2) {
        p1_name = n1.empty() ? (ai1 ? "Random Bot 1" : "Player X") : n1;
        p2_name = n2.empty() ? (ai2 ? "Random Bot 2" : "Player O") : n2;
        p1_is_ai = ai1;
        p2_is_ai = ai2;
        reset();
    }

    bool is_current_turn_ai() const {
        if (outcome != OutcomeType::None) return false;
        return (current_player == 'X') ? p1_is_ai : p2_is_ai;
    }

    void reset() {
        grid.fill('.');
        current_player = 'X';
        outcome = OutcomeType::None;
        last_idx = -1;
        ai_timer = 0.0f;
        status = p1_name + (p1_is_ai ? " [Random]" : "") + " (X) turn";
    }

    char check_winner() const {
        const int wins[8][3] = {
            {0,1,2}, {3,4,5}, {6,7,8},
            {0,3,6}, {1,4,7}, {2,5,8},
            {0,4,8}, {2,4,6}
        };
        for (auto& w : wins) {
            if (grid[w[0]] != '.' && grid[w[0]] == grid[w[1]] && grid[w[1]] == grid[w[2]]) {
                return grid[w[0]];
            }
        }
        bool full = true;
        for (char c : grid) if (c == '.') full = false;
        return full ? 'D' : ' ';
    }

    void play_cell(int idx) {
        if (outcome != OutcomeType::None) return;
        if (idx < 0 || idx >= 9 || grid[idx] != '.') return;

        grid[idx] = current_player;
        last_idx = idx;
        ai_timer = 0.0f;

        char res = check_winner();
        if (res == 'X') {
            outcome = OutcomeType::Player1Win;
            status = p1_name + " wins!";
        }
        else if (res == 'O') {
            outcome = OutcomeType::Player2Win;
            status = p2_name + " wins!";
        }
        else if (res == 'D') {
            outcome = OutcomeType::Draw;
            status = "Match Draw!";
        }
        else {
            current_player = (current_player == 'X') ? 'O' : 'X';
            bool next_ai = (current_player == 'X') ? p1_is_ai : p2_is_ai;
            std::string next_name = (current_player == 'X') ? p1_name : p2_name;
            status = next_name + (next_ai ? " [Random]" : "") + " (" + current_player + ") turn";
        }
    }

    void update_ai(float dt) {
        if (!is_current_turn_ai()) return;
        ai_timer += dt;
        if (ai_timer < 0.35f) return;

        std::vector<int> empty_cells;
        for (int i = 0; i < 9; ++i) {
            if (grid[i] == '.') empty_cells.push_back(i);
        }
        if (!empty_cells.empty()) {
            int chosen = empty_cells[std::rand() % empty_cells.size()];
            play_cell(chosen);
        }
    }
};

// =========================================================================
// Game #1: SUS Game GUI State
// =========================================================================
struct SUSGuiState {
    SUS_Board board;
    char current_symbol = 'S';
    std::string p1_name = "Player S";
    std::string p2_name = "Player U";
    bool p1_is_ai = false;
    bool p2_is_ai = false;
    float ai_timer = 0.0f;
    std::string status;
    OutcomeType outcome = OutcomeType::None;
    int last_r = -1;
    int last_c = -1;

    SUSGuiState() { reset(); }

    void set_players(const std::string& n1, bool ai1, const std::string& n2, bool ai2) {
        p1_name = n1.empty() ? (ai1 ? "Random Bot 1" : "Player S") : n1;
        p2_name = n2.empty() ? (ai2 ? "Random Bot 2" : "Player U") : n2;
        p1_is_ai = ai1;
        p2_is_ai = ai2;
        reset();
    }

    bool is_current_turn_ai() const {
        if (outcome != OutcomeType::None) return false;
        return (current_symbol == 'S') ? p1_is_ai : p2_is_ai;
    }

    void reset() {
        board = SUS_Board();
        current_symbol = 'S';
        outcome = OutcomeType::None;
        last_r = -1;
        last_c = -1;
        ai_timer = 0.0f;
        status = p1_name + (p1_is_ai ? " [Random]" : "") + " (S) turn";
    }

    void execute_move(int r, int c) {
        bgf::Move<char> mv(r, c, current_symbol);
        if (!board.update_board(mv)) {
            status = "Cell already occupied!";
            return;
        }

        last_r = r;
        last_c = c;
        ai_timer = 0.0f;

        bgf::Player<char> p1(p1_name, 'S', p1_is_ai ? bgf::PlayerType::RANDOM : bgf::PlayerType::HUMAN);
        bgf::Player<char> p2(p2_name, 'U', p2_is_ai ? bgf::PlayerType::RANDOM : bgf::PlayerType::HUMAN);

        if (board.game_is_over(p1)) {
            if (board.is_win(p1)) {
                outcome = OutcomeType::Player1Win;
                status = p1_name + " (S) WINS! [" + std::to_string(board.get_score('S')) + " - " + std::to_string(board.get_score('U')) + "]";
            }
            else if (board.is_win(p2)) {
                outcome = OutcomeType::Player2Win;
                status = p2_name + " (U) WINS! [" + std::to_string(board.get_score('U')) + " - " + std::to_string(board.get_score('S')) + "]";
            }
            else {
                outcome = OutcomeType::Draw;
                status = "DRAW MATCH! [" + std::to_string(board.get_score('S')) + " - " + std::to_string(board.get_score('U')) + "]";
            }
            return;
        }

        current_symbol = (current_symbol == 'S') ? 'U' : 'S';
        bool next_ai = (current_symbol == 'S') ? p1_is_ai : p2_is_ai;
        std::string next_name = (current_symbol == 'S') ? p1_name : p2_name;
        status = next_name + (next_ai ? " [Random]" : "") + " (" + current_symbol + ") turn";
    }

    void play_at(int r, int c) {
        if (outcome != OutcomeType::None || is_current_turn_ai()) return;
        execute_move(r, c);
    }

    void update_ai(float dt) {
        if (!is_current_turn_ai()) return;
        ai_timer += dt;
        if (ai_timer < 0.35f) return;

        auto moves = board.get_valid_moves(current_symbol);
        if (!moves.empty()) {
            const auto& chosen = moves[std::rand() % moves.size()];
            execute_move(chosen.get_x(), chosen.get_y());
        }
    }
};

// =========================================================================
// Game #2: Four-in-a-row (Connect 4) GUI State
// =========================================================================
struct FourInARowGuiState {
    FourInARow_Board board;
    char current_symbol = 'X';
    std::string p1_name = "Player 1";
    std::string p2_name = "Player 2";
    bool p1_is_ai = false;
    bool p2_is_ai = false;
    float ai_timer = 0.0f;
    std::string status;
    OutcomeType outcome = OutcomeType::None;
    int last_r = -1;
    int last_c = -1;

    FourInARowGuiState() { reset(); }

    void set_players(const std::string& n1, bool ai1, const std::string& n2, bool ai2) {
        p1_name = n1.empty() ? (ai1 ? "Random Bot 1" : "Player 1") : n1;
        p2_name = n2.empty() ? (ai2 ? "Random Bot 2" : "Player 2") : n2;
        p1_is_ai = ai1;
        p2_is_ai = ai2;
        reset();
    }

    bool is_current_turn_ai() const {
        if (outcome != OutcomeType::None) return false;
        return (current_symbol == 'X') ? p1_is_ai : p2_is_ai;
    }

    void reset() {
        board = FourInARow_Board();
        current_symbol = 'X';
        outcome = OutcomeType::None;
        last_r = -1;
        last_c = -1;
        ai_timer = 0.0f;
        status = p1_name + (p1_is_ai ? " [Random]" : "") + " (Cyan Disc) turn - Click any column";
    }

    void drop_in_column(int col) {
        auto before = board.get_board_matrix();
        int rows = static_cast<int>(before.size());
        int cols = (rows > 0) ? static_cast<int>(before[0].size()) : 7;
        if (col < 0 || col >= cols) return;

        bgf::Move<char> mv(0, col, current_symbol);
        if (!board.update_board(mv)) {
            status = "Column " + std::to_string(col + 1) + " is full!";
            return;
        }

        auto after = board.get_board_matrix();
        last_c = col;
        last_r = 0;
        for (int r = 0; r < rows; ++r) {
            if (before[r][col] == '.' && after[r][col] == current_symbol) {
                last_r = r;
                break;
            }
        }
        ai_timer = 0.0f;

        bool cur_ai = (current_symbol == 'X') ? p1_is_ai : p2_is_ai;
        bgf::Player<char> active_player(
            (current_symbol == 'X') ? p1_name : p2_name,
            current_symbol,
            cur_ai ? bgf::PlayerType::RANDOM : bgf::PlayerType::HUMAN
        );

        if (board.is_win(active_player)) {
            outcome = (current_symbol == 'X') ? OutcomeType::Player1Win : OutcomeType::Player2Win;
            status = active_player.get_name() + " CONNECTS 4 AND WINS!";
            return;
        }
        if (board.is_draw(active_player)) {
            outcome = OutcomeType::Draw;
            status = "DRAW MATCH! Board is full.";
            return;
        }

        current_symbol = (current_symbol == 'X') ? 'O' : 'X';
        bool next_ai = (current_symbol == 'X') ? p1_is_ai : p2_is_ai;
        std::string next_name = (current_symbol == 'X') ? p1_name : p2_name;
        std::string disc_lbl = (current_symbol == 'X') ? " (Cyan Disc)" : " (Pink Disc)";
        status = next_name + (next_ai ? " [Random]" : "") + disc_lbl + " turn";
    }

    void play_col(int col) {
        if (outcome != OutcomeType::None || is_current_turn_ai()) return;
        drop_in_column(col);
    }

    void update_ai(float dt) {
        if (!is_current_turn_ai()) return;
        ai_timer += dt;
        if (ai_timer < 0.35f) return;

        auto moves = board.get_valid_moves(current_symbol);
        if (!moves.empty()) {
            const auto& chosen = moves[std::rand() % moves.size()];
            drop_in_column(chosen.get_y());
        }
    }
};

// =========================================================================
// Game #3: 5x5 XO GUI State
// =========================================================================
struct FiveByFiveGuiState {
    TicTacToe5x5_Board board;
    char current_symbol = 'X';
    std::string p1_name = "Player X";
    std::string p2_name = "Player O";
    bool p1_is_ai = false;
    bool p2_is_ai = false;
    float ai_timer = 0.0f;
    std::string status;
    OutcomeType outcome = OutcomeType::None;
    int last_r = -1;
    int last_c = -1;

    FiveByFiveGuiState() { reset(); }

    void set_players(const std::string& n1, bool ai1, const std::string& n2, bool ai2) {
        p1_name = n1.empty() ? (ai1 ? "Random Bot 1" : "Player X") : n1;
        p2_name = n2.empty() ? (ai2 ? "Random Bot 2" : "Player O") : n2;
        p1_is_ai = ai1;
        p2_is_ai = ai2;
        reset();
    }

    bool is_current_turn_ai() const {
        if (outcome != OutcomeType::None) return false;
        return (current_symbol == 'X') ? p1_is_ai : p2_is_ai;
    }

    void reset() {
        board = TicTacToe5x5_Board();
        current_symbol = 'X';
        outcome = OutcomeType::None;
        last_r = -1;
        last_c = -1;
        ai_timer = 0.0f;
        status = p1_name + (p1_is_ai ? " [Random]" : "") + " (X) turn";
    }

    void execute_move(int r, int c) {
        bgf::Move<char> mv(r, c, current_symbol);
        if (!board.update_board(mv)) {
            status = "Cell already occupied or max moves reached!";
            return;
        }

        last_r = r;
        last_c = c;
        ai_timer = 0.0f;

        bgf::Player<char> p1(p1_name, 'X', p1_is_ai ? bgf::PlayerType::RANDOM : bgf::PlayerType::HUMAN);
        bgf::Player<char> p2(p2_name, 'O', p2_is_ai ? bgf::PlayerType::RANDOM : bgf::PlayerType::HUMAN);

        if (board.get_n_moves() >= 24 || board.get_valid_moves('X').size() <= 1) {
            int s1 = board.CountThree_inRow('X');
            int s2 = board.CountThree_inRow('O');
            if (board.is_win(p1)) {
                outcome = OutcomeType::Player1Win;
                status = p1_name + " (X) WINS! [" + std::to_string(s1) + " - " + std::to_string(s2) + "]";
            }
            else if (board.is_win(p2)) {
                outcome = OutcomeType::Player2Win;
                status = p2_name + " (O) WINS! [" + std::to_string(s2) + " - " + std::to_string(s1) + "]";
            }
            else {
                outcome = OutcomeType::Draw;
                status = "DRAW MATCH! [" + std::to_string(s1) + " - " + std::to_string(s2) + "]";
            }
            return;
        }

        current_symbol = (current_symbol == 'X') ? 'O' : 'X';
        bool next_ai = (current_symbol == 'X') ? p1_is_ai : p2_is_ai;
        std::string next_name = (current_symbol == 'X') ? p1_name : p2_name;
        status = next_name + (next_ai ? " [Random]" : "") + " (" + current_symbol + ") turn";
    }

    void play_at(int r, int c) {
        if (outcome != OutcomeType::None || is_current_turn_ai()) return;
        execute_move(r, c);
    }

    void update_ai(float dt) {
        if (!is_current_turn_ai()) return;
        ai_timer += dt;
        if (ai_timer < 0.30f) return;

        auto moves = board.get_valid_moves(current_symbol);
        if (!moves.empty()) {
            const auto& chosen = moves[std::rand() % moves.size()];
            execute_move(chosen.get_x(), chosen.get_y());
        }
    }
};

// =========================================================================
// Game #4: Word XO GUI State
// =========================================================================
struct WordXoGuiState {
    Word_Tic_Tac_Toe_Board board;
    int turn = 1; // 1 = Player 1, 2 = Player 2
    char selected_letter = 'A';
    std::string p1_name = "Player 1";
    std::string p2_name = "Player 2";
    bool p1_is_ai = false;
    bool p2_is_ai = false;
    float ai_timer = 0.0f;
    std::string status;
    OutcomeType outcome = OutcomeType::None;
    int last_r = -1;
    int last_c = -1;

    WordXoGuiState() { reset(); }

    void set_players(const std::string& n1, bool ai1, const std::string& n2, bool ai2) {
        p1_name = n1.empty() ? (ai1 ? "Random Bot 1" : "Player 1") : n1;
        p2_name = n2.empty() ? (ai2 ? "Random Bot 2" : "Player 2") : n2;
        p1_is_ai = ai1;
        p2_is_ai = ai2;
        reset();
    }

    bool is_current_turn_ai() const {
        if (outcome != OutcomeType::None) return false;
        return (turn == 1) ? p1_is_ai : p2_is_ai;
    }

    void reset() {
        board = Word_Tic_Tac_Toe_Board();
        turn = 1;
        selected_letter = 'A';
        outcome = OutcomeType::None;
        last_r = -1;
        last_c = -1;
        ai_timer = 0.0f;
        status = p1_name + (p1_is_ai ? " [Random]" : "") + " turn (Selected: A)";
    }

    void execute_move(int r, int c, char letter) {
        char up_letter = static_cast<char>(std::toupper(static_cast<unsigned char>(letter)));
        if (up_letter < 'A' || up_letter > 'Z') {
            status = "Pick a valid letter (A-Z)!";
            return;
        }

        bgf::Move<char> mv(r, c, up_letter);
        if (!board.update_board(mv)) {
            status = "Cell already occupied!";
            return;
        }

        last_r = r;
        last_c = c;
        ai_timer = 0.0f;

        bool cur_ai = (turn == 1) ? p1_is_ai : p2_is_ai;
        bgf::Player<char> active_player(
            (turn == 1) ? p1_name : p2_name,
            up_letter,
            cur_ai ? bgf::PlayerType::RANDOM : bgf::PlayerType::HUMAN
        );

        if (board.is_win(active_player)) {
            outcome = (turn == 1) ? OutcomeType::Player1Win : OutcomeType::Player2Win;
            status = active_player.get_name() + " FORMED A VALID WORD AND WINS!";
            return;
        }
        if (board.is_draw(active_player)) {
            outcome = OutcomeType::Draw;
            status = "DRAW MATCH! No valid 3-letter words formed.";
            return;
        }

        turn = (turn == 1) ? 2 : 1;
        bool next_ai = (turn == 1) ? p1_is_ai : p2_is_ai;
        std::string next_name = (turn == 1) ? p1_name : p2_name;
        status = next_name + (next_ai ? " [Random]" : "") + " turn (Selected: " + std::string(1, selected_letter) + ")";
    }

    void play_at(int r, int c) {
        if (outcome != OutcomeType::None || is_current_turn_ai()) return;
        execute_move(r, c, selected_letter);
    }

    void update_ai(float dt) {
        if (!is_current_turn_ai()) return;
        ai_timer += dt;
        if (ai_timer < 0.35f) return;

        auto moves = board.get_valid_moves('A');
        if (!moves.empty()) {
            const auto& chosen = moves[std::rand() % moves.size()];
            char ch = chosen.get_symbol();
            if (ch < 'A' || ch > 'Z') {
                ch = static_cast<char>('A' + (std::rand() % 26));
            }
            selected_letter = ch;
            execute_move(chosen.get_x(), chosen.get_y(), ch);
        }
    }
};

// =========================================================================
// Game #5: Misere XO GUI State (3-in-a-row LOSES!)
// =========================================================================
struct MisereGuiState {
    MisereTicTacToeBoard board;
    char current_symbol = 'X';
    std::string p1_name = "Player X";
    std::string p2_name = "Player O";
    bool p1_is_ai = false;
    bool p2_is_ai = false;
    float ai_timer = 0.0f;
    std::string status;
    OutcomeType outcome = OutcomeType::None;
    int last_r = -1;
    int last_c = -1;

    MisereGuiState() { reset(); }

    void set_players(const std::string& n1, bool ai1, const std::string& n2, bool ai2) {
        p1_name = n1.empty() ? (ai1 ? "Random Bot 1" : "Player X") : n1;
        p2_name = n2.empty() ? (ai2 ? "Random Bot 2" : "Player O") : n2;
        p1_is_ai = ai1;
        p2_is_ai = ai2;
        reset();
    }

    bool is_current_turn_ai() const {
        if (outcome != OutcomeType::None) return false;
        return (current_symbol == 'X') ? p1_is_ai : p2_is_ai;
    }

    void reset() {
        board = MisereTicTacToeBoard();
        current_symbol = 'X';
        outcome = OutcomeType::None;
        last_r = -1;
        last_c = -1;
        ai_timer = 0.0f;
        status = p1_name + (p1_is_ai ? " [Random]" : "") + " (X) turn - Avoid 3-in-a-row!";
    }

    void execute_move(int r, int c) {
        bgf::Move<char> mv(r, c, current_symbol);
        if (!board.update_board(mv)) {
            status = "Cell already occupied!";
            return;
        }

        last_r = r;
        last_c = c;
        ai_timer = 0.0f;

        bool cur_ai = (current_symbol == 'X') ? p1_is_ai : p2_is_ai;
        bgf::Player<char> active_player(
            (current_symbol == 'X') ? p1_name : p2_name,
            current_symbol,
            cur_ai ? bgf::PlayerType::RANDOM : bgf::PlayerType::HUMAN
        );

        if (board.is_lose(active_player)) {
            if (current_symbol == 'X') {
                outcome = OutcomeType::Player2Win;
                status = p1_name + " completed a line and LOST! " + p2_name + " WINS!";
            }
            else {
                outcome = OutcomeType::Player1Win;
                status = p2_name + " completed a line and LOST! " + p1_name + " WINS!";
            }
            return;
        }
        if (board.is_win(active_player)) {
            outcome = (current_symbol == 'X') ? OutcomeType::Player1Win : OutcomeType::Player2Win;
            status = active_player.get_name() + " WINS!";
            return;
        }
        if (board.is_draw(active_player)) {
            outcome = OutcomeType::Draw;
            status = "DRAW MATCH! No one completed 3-in-a-row.";
            return;
        }

        current_symbol = (current_symbol == 'X') ? 'O' : 'X';
        bool next_ai = (current_symbol == 'X') ? p1_is_ai : p2_is_ai;
        std::string next_name = (current_symbol == 'X') ? p1_name : p2_name;
        status = next_name + (next_ai ? " [Random]" : "") + " (" + current_symbol + ") turn - Avoid 3-in-a-row!";
    }

    void play_at(int r, int c) {
        if (outcome != OutcomeType::None || is_current_turn_ai()) return;
        execute_move(r, c);
    }

    void update_ai(float dt) {
        if (!is_current_turn_ai()) return;
        ai_timer += dt;
        if (ai_timer < 0.35f) return;

        auto moves = board.get_valid_moves(current_symbol);
        if (!moves.empty()) {
            const auto& chosen = moves[std::rand() % moves.size()];
            execute_move(chosen.get_x(), chosen.get_y());
        }
    }
};

// =========================================================================
// Game #6: Diamond XO GUI State (5x5 Diamond, 13 playable cells)
// =========================================================================
struct DiamondGuiState {
    DiamondTicTacToeBoard board;
    char current_symbol = 'X';
    std::string p1_name = "Player X";
    std::string p2_name = "Player O";
    bool p1_is_ai = false;
    bool p2_is_ai = false;
    float ai_timer = 0.0f;
    std::string status;
    OutcomeType outcome = OutcomeType::None;
    int last_r = -1;
    int last_c = -1;

    DiamondGuiState() { reset(); }

    void set_players(const std::string& n1, bool ai1, const std::string& n2, bool ai2) {
        p1_name = n1.empty() ? (ai1 ? "Random Bot 1" : "Player X") : n1;
        p2_name = n2.empty() ? (ai2 ? "Random Bot 2" : "Player O") : n2;
        p1_is_ai = ai1;
        p2_is_ai = ai2;
        reset();
    }

    bool is_current_turn_ai() const {
        if (outcome != OutcomeType::None) return false;
        return (current_symbol == 'X') ? p1_is_ai : p2_is_ai;
    }

    void reset() {
        board = DiamondTicTacToeBoard();
        current_symbol = 'X';
        outcome = OutcomeType::None;
        last_r = -1;
        last_c = -1;
        ai_timer = 0.0f;
        status = p1_name + (p1_is_ai ? " [Random]" : "") + " (X) turn";
    }

    void execute_move(int r, int c) {
        bgf::Move<char> mv(r, c, current_symbol);
        if (!board.update_board(mv)) {
            status = "Cell already occupied or not playable!";
            return;
        }

        last_r = r;
        last_c = c;
        ai_timer = 0.0f;

        bool cur_ai = (current_symbol == 'X') ? p1_is_ai : p2_is_ai;
        bgf::Player<char> active_player(
            (current_symbol == 'X') ? p1_name : p2_name,
            current_symbol,
            cur_ai ? bgf::PlayerType::RANDOM : bgf::PlayerType::HUMAN
        );

        if (board.is_win(active_player)) {
            outcome = (current_symbol == 'X') ? OutcomeType::Player1Win : OutcomeType::Player2Win;
            status = active_player.get_name() + " (" + current_symbol + ") WINS! (3-line + 4-line)";
            return;
        }
        if (board.is_draw(active_player)) {
            outcome = OutcomeType::Draw;
            status = "DRAW MATCH!";
            return;
        }

        current_symbol = (current_symbol == 'X') ? 'O' : 'X';
        bool next_ai = (current_symbol == 'X') ? p1_is_ai : p2_is_ai;
        std::string next_name = (current_symbol == 'X') ? p1_name : p2_name;
        status = next_name + (next_ai ? " [Random]" : "") + " (" + current_symbol + ") turn";
    }

    void play_at(int r, int c) {
        if (outcome != OutcomeType::None || is_current_turn_ai()) return;
        if (!board.is_playable(r, c)) return;
        execute_move(r, c);
    }

    void update_ai(float dt) {
        if (!is_current_turn_ai()) return;
        ai_timer += dt;
        if (ai_timer < 0.35f) return;

        auto moves = board.get_valid_moves(current_symbol);
        if (!moves.empty()) {
            const auto& chosen = moves[std::rand() % moves.size()];
            execute_move(chosen.get_x(), chosen.get_y());
        }
    }
};

// =========================================================================
// Game #7: 4x4 Moving Tic-Tac-Toe GUI State
// =========================================================================
struct FourByFourGuiState {
    FourByFour_Board board;
    char current_symbol = 'X';
    std::string p1_name = "Player X";
    std::string p2_name = "Player O";
    bool p1_is_ai = false;
    bool p2_is_ai = false;
    float ai_timer = 0.0f;
    std::string status;
    OutcomeType outcome = OutcomeType::None;
    int sel_r = -1;
    int sel_c = -1;
    int last_r = -1;
    int last_c = -1;

    FourByFourGuiState() { reset(); }

    void set_players(const std::string& n1, bool ai1, const std::string& n2, bool ai2) {
        p1_name = n1.empty() ? (ai1 ? "Random Bot 1" : "Player X") : n1;
        p2_name = n2.empty() ? (ai2 ? "Random Bot 2" : "Player O") : n2;
        p1_is_ai = ai1;
        p2_is_ai = ai2;
        reset();
    }

    bool is_current_turn_ai() const {
        if (outcome != OutcomeType::None) return false;
        return (current_symbol == 'X') ? p1_is_ai : p2_is_ai;
    }

    void reset() {
        board = FourByFour_Board();
        current_symbol = 'X';
        outcome = OutcomeType::None;
        sel_r = -1;
        sel_c = -1;
        last_r = -1;
        last_c = -1;
        ai_timer = 0.0f;
        status = p1_name + (p1_is_ai ? " [Random]" : "") + " (X): Select one of your pieces";
    }

    bool is_valid_destination(int r, int c, const std::vector<std::vector<char>>& mat) const {
        if (sel_r == -1 || sel_c == -1) return false;
        if (r < 0 || r >= 4 || c < 0 || c >= 4) return false;
        if (mat[r][c] != '.') return false;
        return (std::abs(sel_r - r) + std::abs(sel_c - c)) == 1;
    }

    void execute_move(int fx, int fy, int tx, int ty) {
        bgf::Move<char> mv(tx, ty, current_symbol, fx, fy);
        if (!board.update_board(mv)) {
            status = "Invalid move! Move 1 step orthogonally to an empty cell.";
            return;
        }

        sel_r = -1;
        sel_c = -1;
        last_r = tx;
        last_c = ty;
        ai_timer = 0.0f;

        bool cur_ai = (current_symbol == 'X') ? p1_is_ai : p2_is_ai;
        bgf::Player<char> active_player(
            (current_symbol == 'X') ? p1_name : p2_name,
            current_symbol,
            cur_ai ? bgf::PlayerType::RANDOM : bgf::PlayerType::HUMAN
        );

        if (board.is_win(active_player)) {
            outcome = (current_symbol == 'X') ? OutcomeType::Player1Win : OutcomeType::Player2Win;
            status = active_player.get_name() + " (" + current_symbol + ") WINS!";
            return;
        }

        if (board.get_valid_moves((current_symbol == 'X') ? 'O' : 'X').empty()) {
            outcome = OutcomeType::Draw;
            status = "DRAW MATCH (No valid moves)!";
            return;
        }

        current_symbol = (current_symbol == 'X') ? 'O' : 'X';
        bool next_ai = (current_symbol == 'X') ? p1_is_ai : p2_is_ai;
        std::string next_name = (current_symbol == 'X') ? p1_name : p2_name;
        status = next_name + (next_ai ? " [Random]" : "") + " (" + current_symbol + "): Select a piece to move";
    }

    void click_cell(int r, int c) {
        if (outcome != OutcomeType::None || is_current_turn_ai()) return;
        auto mat = board.get_board_matrix();
        char clicked = mat[r][c];

        if (clicked == current_symbol) {
            if (sel_r == r && sel_c == c) {
                sel_r = -1;
                sel_c = -1;
                std::string cur_name = (current_symbol == 'X') ? p1_name : p2_name;
                status = cur_name + " (" + current_symbol + "): Select a piece to move";
            }
            else {
                sel_r = r;
                sel_c = c;
                std::string cur_name = (current_symbol == 'X') ? p1_name : p2_name;
                status = cur_name + " (" + current_symbol + "): Now click an adjacent empty cell";
            }
            return;
        }

        if (clicked == '.' && sel_r != -1 && sel_c != -1) {
            execute_move(sel_r, sel_c, r, c);
            return;
        }

        if (sel_r == -1) {
            status = "First select one of your (" + std::string(1, current_symbol) + ") pieces!";
        }
        else {
            status = "You can only move to an adjacent empty cell (Up/Down/Left/Right)!";
        }
    }

    void update_ai(float dt) {
        if (!is_current_turn_ai()) return;
        ai_timer += dt;
        if (ai_timer < 0.40f) return;

        auto moves = board.get_valid_moves(current_symbol);
        if (!moves.empty()) {
            const auto& chosen = moves[std::rand() % moves.size()];
            auto orig = chosen.get_origin();
            if (orig.has_value()) {
                execute_move(orig->first, orig->second, chosen.get_x(), chosen.get_y());
            }
        }
    }
};

// =========================================================================
// Game #8: Pyramid XO GUI State
// =========================================================================
struct PyramidGuiState {
    Pyramid_Board board;
    char current_symbol = 'X';
    std::string p1_name = "Player X";
    std::string p2_name = "Player O";
    bool p1_is_ai = false;
    bool p2_is_ai = false;
    float ai_timer = 0.0f;
    std::string status;
    OutcomeType outcome = OutcomeType::None;
    int last_r = -1;
    int last_c = -1;

    PyramidGuiState() { reset(); }

    void set_players(const std::string& n1, bool ai1, const std::string& n2, bool ai2) {
        p1_name = n1.empty() ? (ai1 ? "Random Bot 1" : "Player X") : n1;
        p2_name = n2.empty() ? (ai2 ? "Random Bot 2" : "Player O") : n2;
        p1_is_ai = ai1;
        p2_is_ai = ai2;
        reset();
    }

    bool is_current_turn_ai() const {
        if (outcome != OutcomeType::None) return false;
        return (current_symbol == 'X') ? p1_is_ai : p2_is_ai;
    }

    void reset() {
        board = Pyramid_Board();
        current_symbol = 'X';
        outcome = OutcomeType::None;
        last_r = -1;
        last_c = -1;
        ai_timer = 0.0f;
        status = p1_name + (p1_is_ai ? " [Random]" : "") + " (X) turn";
    }

    void execute_move(int r, int c) {
        bgf::Move<char> mv(r, c, current_symbol);
        if (!board.update_board(mv)) {
            status = "Cell already occupied!";
            return;
        }

        last_r = r;
        last_c = c;
        ai_timer = 0.0f;

        bool cur_ai = (current_symbol == 'X') ? p1_is_ai : p2_is_ai;
        bgf::Player<char> active_player(
            (current_symbol == 'X') ? p1_name : p2_name,
            current_symbol,
            cur_ai ? bgf::PlayerType::RANDOM : bgf::PlayerType::HUMAN
        );

        if (board.is_win(active_player)) {
            outcome = (current_symbol == 'X') ? OutcomeType::Player1Win : OutcomeType::Player2Win;
            status = active_player.get_name() + " (" + current_symbol + ") WINS!";
            return;
        }
        if (board.is_draw(active_player)) {
            outcome = OutcomeType::Draw;
            status = "DRAW MATCH!";
            return;
        }

        current_symbol = (current_symbol == 'X') ? 'O' : 'X';
        bool next_ai = (current_symbol == 'X') ? p1_is_ai : p2_is_ai;
        std::string next_name = (current_symbol == 'X') ? p1_name : p2_name;
        status = next_name + (next_ai ? " [Random]" : "") + " (" + current_symbol + ") turn";
    }

    void play_at(int r, int c) {
        if (outcome != OutcomeType::None || is_current_turn_ai()) return;
        if (!board.is_valid_cell(r, c)) return;
        execute_move(r, c);
    }

    void update_ai(float dt) {
        if (!is_current_turn_ai()) return;
        ai_timer += dt;
        if (ai_timer < 0.35f) return;

        auto moves = board.get_valid_moves(current_symbol);
        if (!moves.empty()) {
            const auto& chosen = moves[std::rand() % moves.size()];
            execute_move(chosen.get_x(), chosen.get_y());
        }
    }
};

// =========================================================================
// Game #9: Numerical Game GUI State
// =========================================================================
struct NumericalGuiState {
    NumericalBoard board;
    std::string p1_name = "Player 1";
    std::string p2_name = "Player 2";
    bool p1_is_ai = false;
    bool p2_is_ai = false;
    float ai_timer = 0.0f;
    int turn = 1; // 1 = odd, 2 = even
    int selected_num = 1;
    std::array<bool, 10> used{}; // index 1..9
    OutcomeType outcome = OutcomeType::None;
    std::string status;
    int last_r = -1;
    int last_c = -1;

    NumericalGuiState() { reset(); }

    void set_players(const std::string& n1, bool ai1, const std::string& n2, bool ai2) {
        p1_name = n1.empty() ? (ai1 ? "Random Bot 1" : "Player 1") : n1;
        p2_name = n2.empty() ? (ai2 ? "Random Bot 2" : "Player 2") : n2;
        p1_is_ai = ai1;
        p2_is_ai = ai2;
        reset();
    }

    bool is_current_turn_ai() const {
        if (outcome != OutcomeType::None) return false;
        return (turn == 1) ? p1_is_ai : p2_is_ai;
    }

    void pick_default_for_turn() {
        if (turn == 1) {
            for (int n : {1, 3, 5, 7, 9}) {
                if (!used[n]) { selected_num = n; return; }
            }
        }
        else {
            for (int n : {2, 4, 6, 8}) {
                if (!used[n]) { selected_num = n; return; }
            }
        }
        selected_num = 0;
    }

    void reset() {
        board = NumericalBoard();
        turn = 1;
        used.fill(false);
        outcome = OutcomeType::None;
        last_r = -1;
        last_c = -1;
        ai_timer = 0.0f;
        pick_default_for_turn();
        status = p1_name + (p1_is_ai ? " [Random]" : "") + " (Odd: 1,3,5,7,9) turn";
    }

    bool is_valid_number_for_turn(int n) const {
        if (n < 1 || n > 9 || used[n]) return false;
        if (turn == 1) return (n % 2 == 1);
        return (n % 2 == 0);
    }

    void execute_move(int r, int c, int num) {
        bgf::Move<int> mv(r, c, num);
        if (!board.update_board(mv)) {
            status = "Cell already occupied or invalid!";
            return;
        }

        used[num] = true;
        last_r = r;
        last_c = c;
        ai_timer = 0.0f;

        bgf::Player<int> active_player(
            (turn == 1) ? p1_name : p2_name,
            turn,
            ((turn == 1) ? p1_is_ai : p2_is_ai) ? bgf::PlayerType::RANDOM : bgf::PlayerType::HUMAN
        );

        if (board.is_win(active_player)) {
            outcome = (turn == 1) ? OutcomeType::Player1Win : OutcomeType::Player2Win;
            status = active_player.get_name() + " WINS (SUM = 15)!";
            return;
        }
        if (board.is_draw(active_player)) {
            outcome = OutcomeType::Draw;
            status = "DRAW MATCH!";
            return;
        }

        turn = (turn == 1) ? 2 : 1;
        pick_default_for_turn();
        status = (turn == 1)
            ? (p1_name + (p1_is_ai ? " [Random]" : "") + " (Odd: 1,3,5,7,9) turn")
            : (p2_name + (p2_is_ai ? " [Random]" : "") + " (Even: 2,4,6,8) turn");
    }

    void play_at(int r, int c) {
        if (outcome != OutcomeType::None || is_current_turn_ai()) return;
        if (!is_valid_number_for_turn(selected_num)) {
            status = "Select a valid unused number for active player!";
            return;
        }
        execute_move(r, c, selected_num);
    }

    void update_ai(float dt) {
        if (!is_current_turn_ai()) return;
        ai_timer += dt;
        if (ai_timer < 0.35f) return;

        auto moves = board.get_valid_moves(turn);
        if (!moves.empty()) {
            const auto& chosen = moves[std::rand() % moves.size()];
            selected_num = chosen.get_symbol();
            execute_move(chosen.get_x(), chosen.get_y(), chosen.get_symbol());
        }
    }
};

// =========================================================================
// Game #10: Memory XO GUI State (Marks are hidden as '#' during play!)
// =========================================================================
struct MemoryGuiState {
    Memory_Tic_Tac_Toe_Board board;
    char current_symbol = 'X';
    std::string p1_name = "Player X";
    std::string p2_name = "Player O";
    bool p1_is_ai = false;
    bool p2_is_ai = false;
    float ai_timer = 0.0f;
    std::string status;
    OutcomeType outcome = OutcomeType::None;
    int last_r = -1;
    int last_c = -1;

    MemoryGuiState() { reset(); }

    void set_players(const std::string& n1, bool ai1, const std::string& n2, bool ai2) {
        p1_name = n1.empty() ? (ai1 ? "Random Bot 1" : "Player X") : n1;
        p2_name = n2.empty() ? (ai2 ? "Random Bot 2" : "Player O") : n2;
        p1_is_ai = ai1;
        p2_is_ai = ai2;
        reset();
    }

    bool is_current_turn_ai() const {
        if (outcome != OutcomeType::None) return false;
        return (current_symbol == 'X') ? p1_is_ai : p2_is_ai;
    }

    void reset() {
        board = Memory_Tic_Tac_Toe_Board();
        current_symbol = 'X';
        outcome = OutcomeType::None;
        last_r = -1;
        last_c = -1;
        ai_timer = 0.0f;
        status = p1_name + (p1_is_ai ? " [Random]" : "") + " (X) turn - Marks are hidden!";
    }

    void execute_move(int r, int c) {
        bgf::Move<char> mv(r, c, current_symbol);
        if (!board.update_board(mv)) {
            status = "Cell already occupied!";
            return;
        }

        last_r = r;
        last_c = c;
        ai_timer = 0.0f;

        bool cur_ai = (current_symbol == 'X') ? p1_is_ai : p2_is_ai;
        bgf::Player<char> active_player(
            (current_symbol == 'X') ? p1_name : p2_name,
            current_symbol,
            cur_ai ? bgf::PlayerType::RANDOM : bgf::PlayerType::HUMAN
        );

        if (board.is_win(active_player)) {
            outcome = (current_symbol == 'X') ? OutcomeType::Player1Win : OutcomeType::Player2Win;
            status = active_player.get_name() + " (" + current_symbol + ") WINS! Board revealed.";
            return;
        }
        if (board.is_draw(active_player)) {
            outcome = OutcomeType::Draw;
            status = "DRAW MATCH! Board revealed.";
            return;
        }

        current_symbol = (current_symbol == 'X') ? 'O' : 'X';
        bool next_ai = (current_symbol == 'X') ? p1_is_ai : p2_is_ai;
        std::string next_name = (current_symbol == 'X') ? p1_name : p2_name;
        status = next_name + (next_ai ? " [Random]" : "") + " (" + current_symbol + ") turn - Marks are hidden!";
    }

    void play_at(int r, int c) {
        if (outcome != OutcomeType::None || is_current_turn_ai()) return;
        execute_move(r, c);
    }

    void update_ai(float dt) {
        if (!is_current_turn_ai()) return;
        ai_timer += dt;
        if (ai_timer < 0.35f) return;

        auto moves = board.get_valid_moves(current_symbol);
        if (!moves.empty()) {
            const auto& chosen = moves[std::rand() % moves.size()];
            execute_move(chosen.get_x(), chosen.get_y());
        }
    }
};

// =========================================================================
// Vole Machine Deep Navy + Neon Theme
// =========================================================================
static void ApplyVoleNeonTheme() {
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding = 12.0f;
    style.ChildRounding = 10.0f;
    style.FrameRounding = 8.0f;
    style.PopupRounding = 12.0f;
    style.ScrollbarRounding = 8.0f;
    style.GrabRounding = 6.0f;
    style.WindowBorderSize = 1.0f;
    style.ChildBorderSize = 1.0f;
    style.FrameBorderSize = 1.0f;
    style.WindowPadding = ImVec2(18.0f, 16.0f);
    style.FramePadding = ImVec2(12.0f, 8.0f);
    style.ItemSpacing = ImVec2(10.0f, 10.0f);

    ImVec4* c = style.Colors;
    c[ImGuiCol_WindowBg] = ImVec4(0.055f, 0.067f, 0.133f, 1.00f);
    c[ImGuiCol_ChildBg] = ImVec4(0.075f, 0.090f, 0.175f, 0.98f);
    c[ImGuiCol_PopupBg] = ImVec4(0.082f, 0.098f, 0.190f, 1.00f);
    c[ImGuiCol_TitleBg] = ImVec4(0.075f, 0.090f, 0.175f, 1.00f);
    c[ImGuiCol_TitleBgActive] = ImVec4(0.110f, 0.135f, 0.255f, 1.00f);
    c[ImGuiCol_TitleBgCollapsed] = ImVec4(0.055f, 0.067f, 0.133f, 1.00f);
    c[ImGuiCol_Border] = ImVec4(0.180f, 0.220f, 0.400f, 0.85f);
    c[ImGuiCol_Text] = ImVec4(0.940f, 0.955f, 1.000f, 1.00f);
    c[ImGuiCol_TextDisabled] = ImVec4(0.450f, 0.500f, 0.680f, 1.00f);
    c[ImGuiCol_FrameBg] = ImVec4(0.105f, 0.125f, 0.235f, 1.00f);
    c[ImGuiCol_FrameBgHovered] = ImVec4(0.145f, 0.175f, 0.320f, 1.00f);
    c[ImGuiCol_FrameBgActive] = ImVec4(0.200f, 0.240f, 0.430f, 1.00f);
    c[ImGuiCol_Button] = ImVec4(0.110f, 0.133f, 0.245f, 1.00f);
    c[ImGuiCol_ButtonHovered] = ImVec4(0.165f, 0.200f, 0.365f, 1.00f);
    c[ImGuiCol_ButtonActive] = ImVec4(0.420f, 0.390f, 1.000f, 1.00f);
    c[ImGuiCol_CheckMark] = ImVec4(1.000f, 0.220f, 0.560f, 1.00f);
    c[ImGuiCol_Separator] = ImVec4(0.180f, 0.220f, 0.400f, 0.55f);
    c[ImGuiCol_ScrollbarBg] = ImVec4(0.055f, 0.067f, 0.133f, 0.75f);
    c[ImGuiCol_ScrollbarGrab] = ImVec4(0.220f, 0.265f, 0.470f, 1.00f);
    c[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.320f, 0.380f, 0.650f, 1.00f);
    c[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.450f, 0.420f, 1.000f, 1.00f);
    c[ImGuiCol_ModalWindowDimBg] = ImVec4(0.025f, 0.030f, 0.065f, 0.82f);
}

static void DrawNeonRing(const ImVec2& min_p, const ImVec2& max_p, ImU32 core_col, ImU32 glow_col, float rounding = 10.0f) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddRect(ImVec2(min_p.x - 3.5f, min_p.y - 3.5f), ImVec2(max_p.x + 3.5f, max_p.y + 3.5f),
        (glow_col & 0x00FFFFFF) | 0x35000000, rounding + 3.5f, 0, 5.0f);
    dl->AddRect(ImVec2(min_p.x - 1.5f, min_p.y - 1.5f), ImVec2(max_p.x + 1.5f, max_p.y + 1.5f),
        (glow_col & 0x00FFFFFF) | 0x85000000, rounding + 1.5f, 0, 3.0f);
    dl->AddRect(min_p, max_p, core_col, rounding, 0, 1.8f);
}

static void DrawNeonX(const ImVec2& min_p, const ImVec2& max_p) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    float w = max_p.x - min_p.x;
    float pad = w * 0.24f;

    ImVec2 a1(min_p.x + pad, min_p.y + pad);
    ImVec2 b1(max_p.x - pad, max_p.y - pad);
    ImVec2 a2(max_p.x - pad, min_p.y + pad);
    ImVec2 b2(min_p.x + pad, max_p.y - pad);

    dl->AddLine(a1, b1, IM_COL32(30, 120, 255, 45), 18.0f);
    dl->AddLine(a2, b2, IM_COL32(30, 120, 255, 45), 18.0f);
    dl->AddLine(a1, b1, IM_COL32(55, 165, 255, 120), 11.0f);
    dl->AddLine(a2, b2, IM_COL32(55, 165, 255, 120), 11.0f);
    dl->AddLine(a1, b1, IM_COL32(240, 250, 255, 255), 5.0f);
    dl->AddLine(a2, b2, IM_COL32(240, 250, 255, 255), 5.0f);
}

static void DrawNeonO(const ImVec2& min_p, const ImVec2& max_p) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 center((min_p.x + max_p.x) * 0.5f, (min_p.y + max_p.y) * 0.5f);
    float radius = (max_p.x - min_p.x) * 0.28f;

    dl->AddCircle(center, radius, IM_COL32(255, 35, 110, 48), 48, 18.0f);
    dl->AddCircle(center, radius, IM_COL32(255, 55, 130, 130), 48, 11.0f);
    dl->AddCircle(center, radius, IM_COL32(255, 242, 248, 255), 48, 5.0f);
}

static void DrawNeonDisc(const ImVec2& min_p, const ImVec2& max_p, bool is_cyan) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 center((min_p.x + max_p.x) * 0.5f, (min_p.y + max_p.y) * 0.5f);
    float radius = (max_p.x - min_p.x) * 0.34f;

    if (is_cyan) {
        dl->AddCircleFilled(center, radius + 5.0f, IM_COL32(35, 175, 255, 45), 48);
        dl->AddCircleFilled(center, radius + 2.0f, IM_COL32(55, 200, 255, 110), 48);
        dl->AddCircleFilled(center, radius, IM_COL32(65, 220, 255, 255), 48);
        dl->AddCircle(center, radius * 0.72f, IM_COL32(220, 248, 255, 190), 48, 2.0f);
    }
    else {
        dl->AddCircleFilled(center, radius + 5.0f, IM_COL32(255, 40, 125, 48), 48);
        dl->AddCircleFilled(center, radius + 2.0f, IM_COL32(255, 65, 145, 120), 48);
        dl->AddCircleFilled(center, radius, IM_COL32(255, 70, 150, 255), 48);
        dl->AddCircle(center, radius * 0.72f, IM_COL32(255, 225, 240, 190), 48, 2.0f);
    }
}

static bool OrnateMenuButton(const char* id_str, const char* label, const char* sublabel,
    ImVec2 size, bool is_selected, bool link_below) {
    bool pressed = ImGui::InvisibleButton(id_str, size);
    bool hovered = ImGui::IsItemHovered();
    bool held = ImGui::IsItemActive();

    ImVec2 min_p = ImGui::GetItemRectMin();
    ImVec2 max_p = ImGui::GetItemRectMax();
    ImDrawList* dl = ImGui::GetWindowDrawList();

    if (link_below) {
        float mid_x = (min_p.x + max_p.x) * 0.5f;
        float gap_top = max_p.y;
        float gap_bot = max_p.y + 12.0f;
        ImU32 strap_col = is_selected ? IM_COL32(255, 56, 142, 200) : IM_COL32(46, 56, 102, 150);
        dl->AddLine(ImVec2(mid_x - 38.0f, gap_top), ImVec2(mid_x - 38.0f, gap_bot), strap_col, 2.0f);
        dl->AddLine(ImVec2(mid_x + 38.0f, gap_top), ImVec2(mid_x + 38.0f, gap_bot), strap_col, 2.0f);
    }

    ImU32 bg_col = held ? IM_COL32(45, 52, 105, 255)
        : hovered ? IM_COL32(34, 41, 82, 255)
        : is_selected ? IM_COL32(30, 36, 74, 255)
        : IM_COL32(21, 25, 50, 255);

    ImU32 outer_accent = held ? IM_COL32(255, 75, 160, 255)
        : hovered ? IM_COL32(108, 99, 255, 255)
        : is_selected ? IM_COL32(255, 56, 142, 245)
        : IM_COL32(46, 56, 102, 200);

    ImU32 inner_accent = (hovered || held || is_selected)
        ? IM_COL32(108, 99, 255, 160)
        : IM_COL32(36, 44, 82, 130);

    dl->AddRectFilled(min_p, max_p, bg_col, 8.0f);
    dl->AddRect(min_p, max_p, outer_accent, 8.0f, 0, (hovered || is_selected) ? 2.0f : 1.2f);
    dl->AddRect(ImVec2(min_p.x + 5.0f, min_p.y + 5.0f), ImVec2(max_p.x - 5.0f, max_p.y - 5.0f), inner_accent, 6.0f, 0, 1.0f);

    ImU32 bar_col = is_selected ? IM_COL32(255, 56, 142, 255) : IM_COL32(64, 210, 255, 190);
    dl->AddRectFilled(ImVec2(min_p.x + 3.0f, min_p.y + 10.0f), ImVec2(min_p.x + 7.0f, max_p.y - 10.0f), bar_col, 2.0f);

    float mid_y = (min_p.y + max_p.y) * 0.5f;
    ImVec2 title_sz = ImGui::CalcTextSize(label);
    ImU32 title_col = (hovered || held || is_selected)
        ? IM_COL32(255, 255, 255, 255)
        : IM_COL32(220, 228, 255, 255);

    if (sublabel && sublabel[0] != '\0') {
        ImVec2 sub_sz = ImGui::CalcTextSize(sublabel);
        float total_h = title_sz.y + sub_sz.y + 3.0f;
        float start_y = mid_y - total_h * 0.5f;
        dl->AddText(ImVec2((min_p.x + max_p.x - title_sz.x) * 0.5f, start_y), title_col, label);
        dl->AddText(ImVec2((min_p.x + max_p.x - sub_sz.x) * 0.5f, start_y + title_sz.y + 3.0f),
            IM_COL32(130, 145, 195, 235), sublabel);
    }
    else {
        dl->AddText(ImVec2((min_p.x + max_p.x - title_sz.x) * 0.5f, mid_y - title_sz.y * 0.5f),
            title_col, label);
    }

    return pressed;
}

static void PushRunButtonStyle() {
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.39f, 0.36f, 0.96f, 1.00f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.47f, 0.44f, 1.00f, 1.00f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.32f, 0.29f, 0.85f, 1.00f));
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.00f, 1.00f, 1.00f, 1.00f));
}

static void PopRunButtonStyle() {
    ImGui::PopStyleColor(4);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int) {
    std::srand(static_cast<unsigned int>(std::time(nullptr)));

    WNDCLASSEXW wc = {
        sizeof(wc), CS_CLASSDC, WndProc, 0L, 0L,
        GetModuleHandle(nullptr), nullptr, nullptr, nullptr, nullptr,
        L"FCAI Board Games GUI", nullptr
    };
    ::RegisterClassExW(&wc);

    HWND hwnd = ::CreateWindowW(
        wc.lpszClassName, L"FCAI Board Games",
        WS_OVERLAPPEDWINDOW, 80, 60, 1260, 780,
        nullptr, nullptr, wc.hInstance, nullptr
    );

    if (!CreateDeviceD3D(hwnd)) {
        CleanupDeviceD3D();
        ::UnregisterClassW(wc.lpszClassName, wc.hInstance);
        return 1;
    }

    ::ShowWindow(hwnd, SW_SHOWDEFAULT);
    ::UpdateWindow(hwnd);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    ApplyVoleNeonTheme();

    ImGui_ImplWin32_Init(hwnd);
    ImGui_ImplDX11_Init(g_pd3dDevice, g_pd3dDeviceContext);

    const std::vector<GameEntry> games = {
        { 1, "Game #1: SUS",             "S-U-S sequence scoring"           },
        { 2, "Game #2: Four-in-a-row",   "Connect 4 column drop"            },
        { 3, "Game #3: 5x5 XO",          "5x5 grid 3-in-a-row scoring"      },
        { 4, "Game #4: Word XO",         "Form valid words on 3x3"          },
        { 5, "Game #5: Misere XO",       "Avoid making 3-in-a-row"          },
        { 6, "Game #6: Diamond XO",      "Diamond grid line scoring"        },
        { 7, "Game #7: 4x4 XO",          "Moving/sliding pieces on 4x4"     },
        { 8, "Game #8: Pyramid XO",      "3-row pyramid 3-in-a-row"         },
        { 9, "Game #9: Numerical Game",  "Odd/Even 1..9 with line sum = 15" },
        {10, "Game #10: Memory XO",      "Hidden marks on 3x3 memory grid"  },
        {11, "Game #11: Ultimate XO",    "9-board meta Tic-Tac-Toe"         }
    };

    ScreenMode screen = ScreenMode::GameHub;
    int selected_game = 9; // Index 9 -> Game #10: Memory XO
    DemoTicTacToe demo_game;
    SUSGuiState sus_game;
    FourInARowGuiState c4_game;
    FiveByFiveGuiState five_game;
    WordXoGuiState word_game;
    MisereGuiState misere_game;
    DiamondGuiState diamond_game;
    FourByFourGuiState four_game;
    PyramidGuiState pyramid_game;
    NumericalGuiState num_game;
    MemoryGuiState memory_game;

    bool trigger_open_players = false;
    char p1_buf[64] = "";
    char p2_buf[64] = "";
    int p1_type = 0; // 0 = Human, 1 = Random AI
    int p2_type = 0; // 0 = Human, 1 = Random AI

    auto is_default_name = [](const std::string& s) {
        return s.empty() || s == "Player 1" || s == "Player 2" ||
            s == "Player X" || s == "Player O" ||
            s == "Player S" || s == "Player U" ||
            s == "Random Bot 1" || s == "Random Bot 2";
        };

    auto prepare_player_buffers = [&]() {
        int game_id = games[selected_game].id;
        std::string cur_p1, cur_p2;

        if (game_id == 1) {
            cur_p1 = sus_game.p1_name;
            cur_p2 = sus_game.p2_name;
            p1_type = sus_game.p1_is_ai ? 1 : 0;
            p2_type = sus_game.p2_is_ai ? 1 : 0;
        }
        else if (game_id == 2) {
            cur_p1 = c4_game.p1_name;
            cur_p2 = c4_game.p2_name;
            p1_type = c4_game.p1_is_ai ? 1 : 0;
            p2_type = c4_game.p2_is_ai ? 1 : 0;
        }
        else if (game_id == 3) {
            cur_p1 = five_game.p1_name;
            cur_p2 = five_game.p2_name;
            p1_type = five_game.p1_is_ai ? 1 : 0;
            p2_type = five_game.p2_is_ai ? 1 : 0;
        }
        else if (game_id == 4) {
            cur_p1 = word_game.p1_name;
            cur_p2 = word_game.p2_name;
            p1_type = word_game.p1_is_ai ? 1 : 0;
            p2_type = word_game.p2_is_ai ? 1 : 0;
        }
        else if (game_id == 5) {
            cur_p1 = misere_game.p1_name;
            cur_p2 = misere_game.p2_name;
            p1_type = misere_game.p1_is_ai ? 1 : 0;
            p2_type = misere_game.p2_is_ai ? 1 : 0;
        }
        else if (game_id == 6) {
            cur_p1 = diamond_game.p1_name;
            cur_p2 = diamond_game.p2_name;
            p1_type = diamond_game.p1_is_ai ? 1 : 0;
            p2_type = diamond_game.p2_is_ai ? 1 : 0;
        }
        else if (game_id == 7) {
            cur_p1 = four_game.p1_name;
            cur_p2 = four_game.p2_name;
            p1_type = four_game.p1_is_ai ? 1 : 0;
            p2_type = four_game.p2_is_ai ? 1 : 0;
        }
        else if (game_id == 8) {
            cur_p1 = pyramid_game.p1_name;
            cur_p2 = pyramid_game.p2_name;
            p1_type = pyramid_game.p1_is_ai ? 1 : 0;
            p2_type = pyramid_game.p2_is_ai ? 1 : 0;
        }
        else if (game_id == 9) {
            cur_p1 = num_game.p1_name;
            cur_p2 = num_game.p2_name;
            p1_type = num_game.p1_is_ai ? 1 : 0;
            p2_type = num_game.p2_is_ai ? 1 : 0;
        }
        else if (game_id == 10) {
            cur_p1 = memory_game.p1_name;
            cur_p2 = memory_game.p2_name;
            p1_type = memory_game.p1_is_ai ? 1 : 0;
            p2_type = memory_game.p2_is_ai ? 1 : 0;
        }
        else {
            cur_p1 = demo_game.p1_name;
            cur_p2 = demo_game.p2_name;
            p1_type = demo_game.p1_is_ai ? 1 : 0;
            p2_type = demo_game.p2_is_ai ? 1 : 0;
        }

        snprintf(p1_buf, sizeof(p1_buf), "%s", is_default_name(cur_p1) ? "" : cur_p1.c_str());
        snprintf(p2_buf, sizeof(p2_buf), "%s", is_default_name(cur_p2) ? "" : cur_p2.c_str());
        trigger_open_players = true;
        };

    const ImVec4 cyan_accent = ImVec4(0.28f, 0.85f, 1.00f, 1.00f);
    const ImVec4 amber_accent = ImVec4(1.00f, 0.72f, 0.22f, 1.00f);
    const ImVec4 pink_accent = ImVec4(1.00f, 0.25f, 0.58f, 1.00f);
    const ImVec4 muted_col = ImVec4(0.55f, 0.60f, 0.78f, 1.00f);

    bool done = false;
    while (!done) {
        MSG msg;
        while (::PeekMessage(&msg, nullptr, 0U, 0U, PM_REMOVE)) {
            ::TranslateMessage(&msg);
            ::DispatchMessage(&msg);
            if (msg.message == WM_QUIT) done = true;
        }
        if (done) break;

        if (g_SwapChainOccluded && g_pSwapChain->Present(0, DXGI_PRESENT_TEST) == DXGI_STATUS_OCCLUDED) {
            ::Sleep(10);
            continue;
        }
        g_SwapChainOccluded = false;

        if (g_ResizeWidth != 0 && g_ResizeHeight != 0) {
            CleanupRenderTarget();
            g_pSwapChain->ResizeBuffers(0, g_ResizeWidth, g_ResizeHeight, DXGI_FORMAT_UNKNOWN, 0);
            g_ResizeWidth = g_ResizeHeight = 0;
            CreateRenderTarget();
        }

        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();

        int active_game_id = games[selected_game].id;

        // Allow physical keyboard typing (A-Z) to select letter in Word XO
        if (screen == ScreenMode::ActiveGame && active_game_id == 4 &&
            word_game.outcome == OutcomeType::None && !word_game.is_current_turn_ai() &&
            !ImGui::GetIO().WantTextInput) {
            for (int k = 0; k < 26; ++k) {
                ImGuiKey key = static_cast<ImGuiKey>(ImGuiKey_A + k);
                if (ImGui::IsKeyPressed(key)) {
                    word_game.selected_letter = static_cast<char>('A' + k);
                    std::string cur_name = (word_game.turn == 1) ? word_game.p1_name : word_game.p2_name;
                    word_game.status = cur_name + " turn (Selected: " + std::string(1, word_game.selected_letter) + ")";
                }
            }
        }

        if (screen == ScreenMode::ActiveGame) {
            if (active_game_id == 1) sus_game.update_ai(io.DeltaTime);
            else if (active_game_id == 2) c4_game.update_ai(io.DeltaTime);
            else if (active_game_id == 3) five_game.update_ai(io.DeltaTime);
            else if (active_game_id == 4) word_game.update_ai(io.DeltaTime);
            else if (active_game_id == 5) misere_game.update_ai(io.DeltaTime);
            else if (active_game_id == 6) diamond_game.update_ai(io.DeltaTime);
            else if (active_game_id == 7) four_game.update_ai(io.DeltaTime);
            else if (active_game_id == 8) pyramid_game.update_ai(io.DeltaTime);
            else if (active_game_id == 9) num_game.update_ai(io.DeltaTime);
            else if (active_game_id == 10) memory_game.update_ai(io.DeltaTime);
            else demo_game.update_ai(io.DeltaTime);
        }

        ImGuiViewport* vp = ImGui::GetMainViewport();
        ImGui::SetNextWindowPos(vp->Pos);
        ImGui::SetNextWindowSize(vp->Size);

        ImGuiWindowFlags root_flags =
            ImGuiWindowFlags_NoTitleBar |
            ImGuiWindowFlags_NoResize |
            ImGuiWindowFlags_NoMove |
            ImGuiWindowFlags_NoCollapse;

        ImGui::Begin("RootShell", nullptr, root_flags);

        if (screen == ScreenMode::GameHub) {
            float panel_w = (vp->Size.x > 640.0f) ? 540.0f : (vp->Size.x - 40.0f);
            float panel_h = (vp->Size.y > 620.0f) ? 600.0f : (vp->Size.y - 36.0f);
            ImGui::SetCursorPos(ImVec2((vp->Size.x - panel_w) * 0.5f, (vp->Size.y - panel_h) * 0.5f));

            ImGui::BeginChild("OrnateMenuShell", ImVec2(panel_w, panel_h), false, ImGuiWindowFlags_NoScrollbar);

            const char* main_hdr = "FCAI BOARD GAMES";
            const char* sub_hdr = "SELECT A GAME & ENTER PLAYERS";
            ImVec2 t2 = ImGui::CalcTextSize(sub_hdr);

            ImGui::SetWindowFontScale(1.40f);
            ImVec2 t1_big = ImGui::CalcTextSize(main_hdr);
            ImGui::SetCursorPosX((panel_w - t1_big.x) * 0.5f);
            ImGui::TextColored(cyan_accent, "%s", main_hdr);
            ImGui::SetWindowFontScale(1.0f);

            ImGui::SetCursorPosX((panel_w - t2.x) * 0.5f);
            ImGui::TextColored(muted_col, "%s", sub_hdr);
            ImGui::Spacing();

            float btn_w = panel_w - 48.0f;
            float btn_h = 56.0f;
            float stack_h = panel_h - 142.0f;
            if (stack_h < 220.0f) stack_h = 220.0f;

            ImGui::BeginChild("OrnateButtonsList", ImVec2(panel_w, stack_h), false);
            for (int i = 0; i < static_cast<int>(games.size()); ++i) {
                const auto& g = games[i];
                bool is_sel = (selected_game == i);
                bool has_link = (i < static_cast<int>(games.size()) - 1);

                ImGui::SetCursorPosX((panel_w - btn_w) * 0.5f);

                char id_buf[32];
                snprintf(id_buf, sizeof(id_buf), "##ornate_game_%d", i);

                if (OrnateMenuButton(id_buf, g.title.c_str(), g.subtitle.c_str(),
                    ImVec2(btn_w, btn_h), is_sel, has_link)) {
                    selected_game = i;
                    prepare_player_buffers();
                }

                if (has_link) {
                    ImGui::Dummy(ImVec2(1.0f, 2.0f));
                }
            }
            ImGui::EndChild();

            ImGui::Spacing();

            float play_w = btn_w;
            ImGui::SetCursorPosX((panel_w - play_w) * 0.5f);
            PushRunButtonStyle();
            char play_lbl[128];
            snprintf(play_lbl, sizeof(play_lbl), "ENTER PLAYERS & PLAY  |  %s", games[selected_game].title.c_str());
            if (ImGui::Button(play_lbl, ImVec2(play_w, 44.0f))) {
                prepare_player_buffers();
            }
            PopRunButtonStyle();

            ImGui::EndChild();
        }
        else {
            const auto& cur_game = games[selected_game];

            ImGui::BeginChild("TopBar", ImVec2(0.0f, 76.0f), true);

            if (ImGui::Button("<- Main Menu", ImVec2(135.0f, 38.0f))) {
                screen = ScreenMode::GameHub;
            }
            ImGui::SameLine();
            if (ImGui::Button("Players", ImVec2(105.0f, 38.0f))) {
                prepare_player_buffers();
            }
            ImGui::SameLine();
            PushRunButtonStyle();
            if (ImGui::Button("Reset Match", ImVec2(125.0f, 38.0f))) {
                demo_game.reset();
                sus_game.reset();
                c4_game.reset();
                five_game.reset();
                word_game.reset();
                misere_game.reset();
                diamond_game.reset();
                four_game.reset();
                pyramid_game.reset();
                num_game.reset();
                memory_game.reset();
            }
            PopRunButtonStyle();

            ImGui::SameLine();
            ImGui::TextColored(cyan_accent, "   %s", cur_game.title.c_str());
            ImGui::EndChild();

            ImGui::Spacing();

            float body_h = vp->Size.y - 135.0f;
            if (body_h < 300.0f) body_h = 300.0f;
            float left_w = (vp->Size.x > 820.0f) ? (vp->Size.x - 390.0f) : (vp->Size.x * 0.62f);

            ImGui::BeginChild("BoardPanel", ImVec2(left_w, body_h), true);

            // =====================================================
            // Game #1: SUS Game (3x3 S & U)
            // =====================================================
            if (active_game_id == 1) {
                ImGui::TextColored(amber_accent, "ACTIVE TURN / STATUS:");
                ImGui::SameLine();
                ImGui::TextColored(cyan_accent, "%s", sus_game.status.c_str());
                ImGui::Spacing();
                ImGui::Separator();
                ImGui::Spacing();

                auto mat = sus_game.board.get_board_matrix();
                float cell_sz = 104.0f;
                float grid_w = cell_sz * 3.0f + ImGui::GetStyle().ItemSpacing.x * 2.0f;
                float start_x = (ImGui::GetContentRegionAvail().x - grid_w) * 0.5f;
                if (start_x < 12.0f) start_x = 12.0f;

                for (int r = 0; r < 3; ++r) {
                    ImGui::SetCursorPosX(start_x);
                    for (int c = 0; c < 3; ++c) {
                        char sym = mat[r][c];
                        bool is_last = (r == sus_game.last_r && c == sus_game.last_c);
                        bool has_sym = (sym == 'S' || sym == 'U');

                        if (has_sym) {
                            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.14f, 0.17f, 0.32f, 1.00f));
                            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.18f, 0.22f, 0.40f, 1.00f));
                            ImGui::PushStyleColor(ImGuiCol_Text, (sym == 'S') ? cyan_accent : pink_accent);
                        }

                        char cell_txt[24];
                        if (!has_sym) snprintf(cell_txt, sizeof(cell_txt), "##sus_c_%d_%d", r, c);
                        else snprintf(cell_txt, sizeof(cell_txt), "%c##sus_c_%d_%d", sym, r, c);

                        ImGui::SetWindowFontScale(1.65f);
                        if (ImGui::Button(cell_txt, ImVec2(cell_sz, cell_sz))) {
                            sus_game.play_at(r, c);
                        }
                        ImGui::SetWindowFontScale(1.0f);

                        if (is_last) {
                            DrawNeonRing(ImGui::GetItemRectMin(), ImGui::GetItemRectMax(),
                                IM_COL32(255, 65, 150, 255), IM_COL32(255, 45, 130, 255), 8.0f);
                        }

                        if (has_sym) {
                            ImGui::PopStyleColor(3);
                        }
                        if (c < 2) ImGui::SameLine();
                    }
                }

                if (sus_game.outcome != OutcomeType::None) {
                    ImGui::Spacing();
                    ImGui::Spacing();
                    ImGui::BeginChild("SUSResultPostCard", ImVec2(ImGui::GetContentRegionAvail().x, 116.0f), true);
                    DrawNeonRing(ImGui::GetItemRectMin(), ImGui::GetItemRectMax(),
                        IM_COL32(108, 99, 255, 255), IM_COL32(70, 210, 255, 220), 10.0f);

                    int s1 = sus_game.board.get_score('S');
                    int s2 = sus_game.board.get_score('U');
                    std::string headline;
                    if (sus_game.outcome == OutcomeType::Player1Win) {
                        headline = "VICTORY: " + sus_game.p1_name + " (S) WINS! (" + std::to_string(s1) + " - " + std::to_string(s2) + ")";
                    }
                    else if (sus_game.outcome == OutcomeType::Player2Win) {
                        headline = "VICTORY: " + sus_game.p2_name + " (U) WINS! (" + std::to_string(s2) + " - " + std::to_string(s1) + ")";
                    }
                    else {
                        headline = "MATCH RESULT: DRAW! (" + std::to_string(s1) + " - " + std::to_string(s2) + ")";
                    }

                    ImGui::SetWindowFontScale(1.20f);
                    ImGui::TextColored(amber_accent, "%s", headline.c_str());
                    ImGui::SetWindowFontScale(1.0f);

                    ImGui::Spacing();
                    PushRunButtonStyle();
                    if (ImGui::Button("Play Again", ImVec2(140.0f, 36.0f))) {
                        sus_game.reset();
                    }
                    PopRunButtonStyle();
                    ImGui::SameLine();
                    if (ImGui::Button("Edit Players", ImVec2(130.0f, 36.0f))) {
                        prepare_player_buffers();
                    }
                    ImGui::EndChild();
                }
            }
            // =====================================================
            // Game #2: Four-in-a-row (6x7 Connect 4 Board)
            // =====================================================
            else if (active_game_id == 2) {
                ImGui::TextColored(amber_accent, "ACTIVE TURN / STATUS:");
                ImGui::SameLine();
                ImGui::TextColored(cyan_accent, "%s", c4_game.status.c_str());
                ImGui::Spacing();
                ImGui::Separator();
                ImGui::Spacing();

                auto mat = c4_game.board.get_board_matrix();
                int rows = static_cast<int>(mat.size());
                int cols = (rows > 0) ? static_cast<int>(mat[0].size()) : 7;

                float cell_sz = 64.0f;
                float spacing_x = ImGui::GetStyle().ItemSpacing.x;
                float grid_w = cols * cell_sz + (cols - 1) * spacing_x;
                float start_x = (ImGui::GetContentRegionAvail().x - grid_w) * 0.5f;
                if (start_x < 12.0f) start_x = 12.0f;

                ImGui::SetCursorPosX(start_x);
                for (int c = 0; c < cols; ++c) {
                    bool col_full = (rows > 0 && mat[0][c] != '.');
                    if (col_full || c4_game.outcome != OutcomeType::None || c4_game.is_current_turn_ai()) {
                        ImGui::BeginDisabled();
                    }

                    char drop_lbl[24];
                    snprintf(drop_lbl, sizeof(drop_lbl), "v %d##c4_drop_%d", c + 1, c);
                    if (ImGui::Button(drop_lbl, ImVec2(cell_sz, 30.0f))) {
                        c4_game.play_col(c);
                    }

                    if (col_full || c4_game.outcome != OutcomeType::None || c4_game.is_current_turn_ai()) {
                        ImGui::EndDisabled();
                    }
                    if (c < cols - 1) ImGui::SameLine();
                }

                ImGui::Spacing();

                for (int r = 0; r < rows; ++r) {
                    ImGui::SetCursorPosX(start_x);
                    for (int c = 0; c < cols; ++c) {
                        char sym = mat[r][c];
                        bool is_last = (r == c4_game.last_r && c == c4_game.last_c);
                        bool has_sym = (sym == 'X' || sym == 'O');

                        if (has_sym) {
                            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.11f, 0.10f, 0.24f, 1.00f));
                            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.15f, 0.14f, 0.32f, 1.00f));
                        }

                        char cell_txt[24];
                        snprintf(cell_txt, sizeof(cell_txt), "##c4_cell_%d_%d", r, c);

                        if (ImGui::Button(cell_txt, ImVec2(cell_sz, cell_sz))) {
                            c4_game.play_col(c);
                        }

                        ImVec2 c_min = ImGui::GetItemRectMin();
                        ImVec2 c_max = ImGui::GetItemRectMax();

                        if (sym == 'X') DrawNeonDisc(c_min, c_max, true);
                        else if (sym == 'O') DrawNeonDisc(c_min, c_max, false);

                        if (is_last) {
                            DrawNeonRing(c_min, c_max, IM_COL32(255, 65, 150, 255), IM_COL32(255, 45, 130, 255), 8.0f);
                        }

                        if (has_sym) {
                            ImGui::PopStyleColor(2);
                        }

                        if (c < cols - 1) ImGui::SameLine();
                    }
                }

                if (c4_game.outcome != OutcomeType::None) {
                    ImGui::Spacing();
                    ImGui::BeginChild("C4ResultPostCard", ImVec2(ImGui::GetContentRegionAvail().x, 108.0f), true);
                    DrawNeonRing(ImGui::GetItemRectMin(), ImGui::GetItemRectMax(),
                        IM_COL32(108, 99, 255, 255), IM_COL32(70, 210, 255, 220), 10.0f);

                    std::string headline;
                    if (c4_game.outcome == OutcomeType::Player1Win) {
                        headline = "VICTORY: " + c4_game.p1_name + " (Cyan) CONNECTS 4!";
                    }
                    else if (c4_game.outcome == OutcomeType::Player2Win) {
                        headline = "VICTORY: " + c4_game.p2_name + " (Pink) CONNECTS 4!";
                    }
                    else {
                        headline = "MATCH RESULT: DRAW!";
                    }

                    ImGui::SetWindowFontScale(1.20f);
                    ImGui::TextColored(amber_accent, "%s", headline.c_str());
                    ImGui::SetWindowFontScale(1.0f);

                    ImGui::Spacing();
                    PushRunButtonStyle();
                    if (ImGui::Button("Play Again", ImVec2(140.0f, 34.0f))) {
                        c4_game.reset();
                    }
                    PopRunButtonStyle();
                    ImGui::SameLine();
                    if (ImGui::Button("Edit Players", ImVec2(130.0f, 34.0f))) {
                        prepare_player_buffers();
                    }
                    ImGui::EndChild();
                }
            }
            // =====================================================
            // Game #3: 5x5 XO with Neon X & O
            // =====================================================
            else if (active_game_id == 3) {
                ImGui::TextColored(amber_accent, "ACTIVE TURN / STATUS:");
                ImGui::SameLine();
                ImGui::TextColored(cyan_accent, "%s", five_game.status.c_str());
                ImGui::Spacing();
                ImGui::Separator();
                ImGui::Spacing();

                auto mat = five_game.board.get_board_matrix();
                float cell_sz = 72.0f;
                float spacing_x = ImGui::GetStyle().ItemSpacing.x;
                float grid_w = 5.0f * cell_sz + 4.0f * spacing_x;
                float start_x = (ImGui::GetContentRegionAvail().x - grid_w) * 0.5f;
                if (start_x < 12.0f) start_x = 12.0f;

                for (int r = 0; r < 5; ++r) {
                    ImGui::SetCursorPosX(start_x);
                    for (int c = 0; c < 5; ++c) {
                        char sym = mat[r][c];
                        bool is_last = (r == five_game.last_r && c == five_game.last_c);
                        bool has_sym = (sym == 'X' || sym == 'O');

                        if (has_sym) {
                            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.11f, 0.10f, 0.24f, 1.00f));
                            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.15f, 0.14f, 0.32f, 1.00f));
                        }

                        char cell_txt[24];
                        snprintf(cell_txt, sizeof(cell_txt), "##five_c_%d_%d", r, c);

                        if (ImGui::Button(cell_txt, ImVec2(cell_sz, cell_sz))) {
                            five_game.play_at(r, c);
                        }

                        ImVec2 c_min = ImGui::GetItemRectMin();
                        ImVec2 c_max = ImGui::GetItemRectMax();

                        if (sym == 'X') DrawNeonX(c_min, c_max);
                        else if (sym == 'O') DrawNeonO(c_min, c_max);

                        if (is_last) {
                            DrawNeonRing(c_min, c_max, IM_COL32(255, 65, 150, 255), IM_COL32(255, 45, 130, 255), 8.0f);
                        }

                        if (has_sym) {
                            ImGui::PopStyleColor(2);
                        }
                        if (c < 4) ImGui::SameLine();
                    }
                }

                if (five_game.outcome != OutcomeType::None) {
                    ImGui::Spacing();
                    ImGui::BeginChild("FiveResultPostCard", ImVec2(ImGui::GetContentRegionAvail().x, 108.0f), true);
                    DrawNeonRing(ImGui::GetItemRectMin(), ImGui::GetItemRectMax(),
                        IM_COL32(108, 99, 255, 255), IM_COL32(70, 210, 255, 220), 10.0f);

                    int s1 = five_game.board.CountThree_inRow('X');
                    int s2 = five_game.board.CountThree_inRow('O');
                    std::string headline;
                    if (five_game.outcome == OutcomeType::Player1Win) {
                        headline = "VICTORY: " + five_game.p1_name + " (X) WINS! (" + std::to_string(s1) + " - " + std::to_string(s2) + ")";
                    }
                    else if (five_game.outcome == OutcomeType::Player2Win) {
                        headline = "VICTORY: " + five_game.p2_name + " (O) WINS! (" + std::to_string(s2) + " - " + std::to_string(s1) + ")";
                    }
                    else {
                        headline = "MATCH RESULT: DRAW! (" + std::to_string(s1) + " - " + std::to_string(s2) + ")";
                    }

                    ImGui::SetWindowFontScale(1.20f);
                    ImGui::TextColored(amber_accent, "%s", headline.c_str());
                    ImGui::SetWindowFontScale(1.0f);

                    ImGui::Spacing();
                    PushRunButtonStyle();
                    if (ImGui::Button("Play Again", ImVec2(140.0f, 34.0f))) {
                        five_game.reset();
                    }
                    PopRunButtonStyle();
                    ImGui::SameLine();
                    if (ImGui::Button("Edit Players", ImVec2(130.0f, 34.0f))) {
                        prepare_player_buffers();
                    }
                    ImGui::EndChild();
                }
            }
            // =====================================================
            // Game #4: Word XO (3x3 Letters A-Z)
            // =====================================================
            else if (active_game_id == 4) {
                ImGui::TextColored(amber_accent, "ACTIVE TURN / STATUS:");
                ImGui::SameLine();
                ImGui::TextColored(cyan_accent, "%s", word_game.status.c_str());
                ImGui::Spacing();
                ImGui::Separator();
                ImGui::Spacing();

                auto mat = word_game.board.get_board_matrix();
                float cell_sz = 104.0f;
                float grid_w = cell_sz * 3.0f + ImGui::GetStyle().ItemSpacing.x * 2.0f;
                float start_x = (ImGui::GetContentRegionAvail().x - grid_w) * 0.5f;
                if (start_x < 12.0f) start_x = 12.0f;

                for (int r = 0; r < 3; ++r) {
                    ImGui::SetCursorPosX(start_x);
                    for (int c = 0; c < 3; ++c) {
                        char sym = mat[r][c];
                        bool is_last = (r == word_game.last_r && c == word_game.last_c);
                        bool has_letter = (sym >= 'A' && sym <= 'Z');

                        if (has_letter) {
                            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.14f, 0.17f, 0.32f, 1.00f));
                            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.18f, 0.22f, 0.40f, 1.00f));
                            ImGui::PushStyleColor(ImGuiCol_Text, cyan_accent);
                        }

                        char cell_txt[24];
                        if (!has_letter) snprintf(cell_txt, sizeof(cell_txt), "##word_c_%d_%d", r, c);
                        else snprintf(cell_txt, sizeof(cell_txt), "%c##word_c_%d_%d", sym, r, c);

                        ImGui::SetWindowFontScale(1.65f);
                        if (ImGui::Button(cell_txt, ImVec2(cell_sz, cell_sz))) {
                            word_game.play_at(r, c);
                        }
                        ImGui::SetWindowFontScale(1.0f);

                        if (is_last) {
                            DrawNeonRing(ImGui::GetItemRectMin(), ImGui::GetItemRectMax(),
                                IM_COL32(255, 65, 150, 255), IM_COL32(255, 45, 130, 255), 8.0f);
                        }

                        if (has_letter) {
                            ImGui::PopStyleColor(3);
                        }
                        if (c < 2) ImGui::SameLine();
                    }
                }

                if (word_game.outcome != OutcomeType::None) {
                    ImGui::Spacing();
                    ImGui::Spacing();
                    ImGui::BeginChild("WordResultPostCard", ImVec2(ImGui::GetContentRegionAvail().x, 116.0f), true);
                    DrawNeonRing(ImGui::GetItemRectMin(), ImGui::GetItemRectMax(),
                        IM_COL32(108, 99, 255, 255), IM_COL32(70, 210, 255, 220), 10.0f);

                    std::string headline;
                    if (word_game.outcome == OutcomeType::Player1Win) {
                        headline = "VICTORY: " + word_game.p1_name + " FORMED A VALID WORD!";
                    }
                    else if (word_game.outcome == OutcomeType::Player2Win) {
                        headline = "VICTORY: " + word_game.p2_name + " FORMED A VALID WORD!";
                    }
                    else {
                        headline = "MATCH RESULT: DRAW!";
                    }

                    ImGui::SetWindowFontScale(1.20f);
                    ImGui::TextColored(amber_accent, "%s", headline.c_str());
                    ImGui::SetWindowFontScale(1.0f);

                    ImGui::Spacing();
                    PushRunButtonStyle();
                    if (ImGui::Button("Play Again", ImVec2(140.0f, 36.0f))) {
                        word_game.reset();
                    }
                    PopRunButtonStyle();
                    ImGui::SameLine();
                    if (ImGui::Button("Edit Players", ImVec2(130.0f, 36.0f))) {
                        prepare_player_buffers();
                    }
                    ImGui::EndChild();
                }
            }
            // =====================================================
            // Game #5: Misere XO (3-in-a-row LOSES!)
            // =====================================================
            else if (active_game_id == 5) {
                ImGui::TextColored(amber_accent, "ACTIVE TURN / STATUS:");
                ImGui::SameLine();
                ImGui::TextColored(cyan_accent, "%s", misere_game.status.c_str());
                ImGui::Spacing();
                ImGui::Separator();
                ImGui::Spacing();

                auto mat = misere_game.board.get_board_matrix();
                float cell_sz = 104.0f;
                float grid_w = cell_sz * 3.0f + ImGui::GetStyle().ItemSpacing.x * 2.0f;
                float start_x = (ImGui::GetContentRegionAvail().x - grid_w) * 0.5f;
                if (start_x < 12.0f) start_x = 12.0f;

                for (int r = 0; r < 3; ++r) {
                    ImGui::SetCursorPosX(start_x);
                    for (int c = 0; c < 3; ++c) {
                        char sym = mat[r][c];
                        bool is_last = (r == misere_game.last_r && c == misere_game.last_c);
                        bool has_sym = (sym == 'X' || sym == 'O');

                        if (has_sym) {
                            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.11f, 0.10f, 0.24f, 1.00f));
                            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.15f, 0.14f, 0.32f, 1.00f));
                        }

                        char cell_txt[24];
                        snprintf(cell_txt, sizeof(cell_txt), "##misere_c_%d_%d", r, c);

                        if (ImGui::Button(cell_txt, ImVec2(cell_sz, cell_sz))) {
                            misere_game.play_at(r, c);
                        }

                        ImVec2 c_min = ImGui::GetItemRectMin();
                        ImVec2 c_max = ImGui::GetItemRectMax();

                        if (sym == 'X') DrawNeonX(c_min, c_max);
                        else if (sym == 'O') DrawNeonO(c_min, c_max);

                        if (is_last) {
                            DrawNeonRing(c_min, c_max, IM_COL32(255, 65, 150, 255), IM_COL32(255, 45, 130, 255), 8.0f);
                        }

                        if (has_sym) {
                            ImGui::PopStyleColor(2);
                        }
                        if (c < 2) ImGui::SameLine();
                    }
                }

                if (misere_game.outcome != OutcomeType::None) {
                    ImGui::Spacing();
                    ImGui::Spacing();
                    ImGui::BeginChild("MisereResultPostCard", ImVec2(ImGui::GetContentRegionAvail().x, 116.0f), true);
                    DrawNeonRing(ImGui::GetItemRectMin(), ImGui::GetItemRectMax(),
                        IM_COL32(108, 99, 255, 255), IM_COL32(70, 210, 255, 220), 10.0f);

                    std::string headline;
                    if (misere_game.outcome == OutcomeType::Player1Win) {
                        headline = "VICTORY: " + misere_game.p1_name + " (X) WINS!";
                    }
                    else if (misere_game.outcome == OutcomeType::Player2Win) {
                        headline = "VICTORY: " + misere_game.p2_name + " (O) WINS!";
                    }
                    else {
                        headline = "MATCH RESULT: DRAW!";
                    }

                    ImGui::SetWindowFontScale(1.25f);
                    ImGui::TextColored(amber_accent, "%s", headline.c_str());
                    ImGui::SetWindowFontScale(1.0f);

                    ImGui::Spacing();
                    PushRunButtonStyle();
                    if (ImGui::Button("Play Again", ImVec2(140.0f, 36.0f))) {
                        misere_game.reset();
                    }
                    PopRunButtonStyle();
                    ImGui::SameLine();
                    if (ImGui::Button("Edit Players", ImVec2(130.0f, 36.0f))) {
                        prepare_player_buffers();
                    }
                    ImGui::EndChild();
                }
            }
            // =====================================================
            // Game #6: Diamond XO (5x5 Diamond, 13 cells)
            // =====================================================
            else if (active_game_id == 6) {
                ImGui::TextColored(amber_accent, "ACTIVE TURN / STATUS:");
                ImGui::SameLine();
                ImGui::TextColored(cyan_accent, "%s", diamond_game.status.c_str());
                ImGui::Spacing();
                ImGui::Separator();
                ImGui::Spacing();

                auto mat = diamond_game.board.get_board_matrix();
                float cell_sz = 72.0f;
                float spacing_x = ImGui::GetStyle().ItemSpacing.x;
                float grid_w = 5.0f * cell_sz + 4.0f * spacing_x;
                float start_x = (ImGui::GetContentRegionAvail().x - grid_w) * 0.5f;
                if (start_x < 12.0f) start_x = 12.0f;

                for (int r = 0; r < 5; ++r) {
                    ImGui::SetCursorPosX(start_x);
                    for (int c = 0; c < 5; ++c) {
                        if (!diamond_game.board.is_playable(r, c)) {
                            ImGui::Dummy(ImVec2(cell_sz, cell_sz));
                        }
                        else {
                            char sym = mat[r][c];
                            bool is_last = (r == diamond_game.last_r && c == diamond_game.last_c);
                            bool has_sym = (sym == 'X' || sym == 'O');

                            if (has_sym) {
                                ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.11f, 0.10f, 0.24f, 1.00f));
                                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.15f, 0.14f, 0.32f, 1.00f));
                            }

                            char cell_txt[24];
                            snprintf(cell_txt, sizeof(cell_txt), "##dia_c_%d_%d", r, c);

                            if (ImGui::Button(cell_txt, ImVec2(cell_sz, cell_sz))) {
                                diamond_game.play_at(r, c);
                            }

                            ImVec2 c_min = ImGui::GetItemRectMin();
                            ImVec2 c_max = ImGui::GetItemRectMax();

                            if (sym == 'X') DrawNeonX(c_min, c_max);
                            else if (sym == 'O') DrawNeonO(c_min, c_max);

                            if (is_last) {
                                DrawNeonRing(c_min, c_max, IM_COL32(255, 65, 150, 255), IM_COL32(255, 45, 130, 255), 8.0f);
                            }

                            if (has_sym) {
                                ImGui::PopStyleColor(2);
                            }
                        }
                        if (c < 4) ImGui::SameLine();
                    }
                }

                if (diamond_game.outcome != OutcomeType::None) {
                    ImGui::Spacing();
                    ImGui::BeginChild("DiamondResultPostCard", ImVec2(ImGui::GetContentRegionAvail().x, 108.0f), true);
                    DrawNeonRing(ImGui::GetItemRectMin(), ImGui::GetItemRectMax(),
                        IM_COL32(108, 99, 255, 255), IM_COL32(70, 210, 255, 220), 10.0f);

                    std::string headline;
                    if (diamond_game.outcome == OutcomeType::Player1Win) {
                        headline = "VICTORY: " + diamond_game.p1_name + " (X) WINS!";
                    }
                    else if (diamond_game.outcome == OutcomeType::Player2Win) {
                        headline = "VICTORY: " + diamond_game.p2_name + " (O) WINS!";
                    }
                    else {
                        headline = "MATCH RESULT: DRAW!";
                    }

                    ImGui::SetWindowFontScale(1.20f);
                    ImGui::TextColored(amber_accent, "%s", headline.c_str());
                    ImGui::SetWindowFontScale(1.0f);

                    ImGui::Spacing();
                    PushRunButtonStyle();
                    if (ImGui::Button("Play Again", ImVec2(140.0f, 34.0f))) {
                        diamond_game.reset();
                    }
                    PopRunButtonStyle();
                    ImGui::SameLine();
                    if (ImGui::Button("Edit Players", ImVec2(130.0f, 34.0f))) {
                        prepare_player_buffers();
                    }
                    ImGui::EndChild();
                }
            }
            // =====================================================
            // Game #7: 4x4 Moving XO with Neon X & O
            // =====================================================
            else if (active_game_id == 7) {
                ImGui::TextColored(amber_accent, "ACTIVE TURN / STATUS:");
                ImGui::SameLine();
                ImGui::TextColored(cyan_accent, "%s", four_game.status.c_str());
                ImGui::Spacing();
                ImGui::Separator();
                ImGui::Spacing();

                auto mat = four_game.board.get_board_matrix();
                float cell_sz = 86.0f;
                float spacing_x = ImGui::GetStyle().ItemSpacing.x;
                float grid_w = 4.0f * cell_sz + 3.0f * spacing_x;
                float start_x = (ImGui::GetContentRegionAvail().x - grid_w) * 0.5f;
                if (start_x < 12.0f) start_x = 12.0f;

                for (int r = 0; r < 4; ++r) {
                    ImGui::SetCursorPosX(start_x);
                    for (int c = 0; c < 4; ++c) {
                        char sym = mat[r][c];
                        bool is_selected = (r == four_game.sel_r && c == four_game.sel_c);
                        bool is_valid_dest = four_game.is_valid_destination(r, c, mat);
                        bool is_last = (r == four_game.last_r && c == four_game.last_c);
                        bool has_sym = (sym == 'X' || sym == 'O');

                        int pushed_cols = 0;
                        if (has_sym) {
                            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.11f, 0.10f, 0.24f, 1.00f));
                            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.15f, 0.14f, 0.32f, 1.00f));
                            pushed_cols = 2;
                        }
                        else if (is_valid_dest) {
                            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.12f, 0.22f, 0.36f, 1.00f));
                            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.16f, 0.30f, 0.48f, 1.00f));
                            pushed_cols = 2;
                        }

                        char cell_txt[24];
                        snprintf(cell_txt, sizeof(cell_txt), "##four_c_%d_%d", r, c);

                        if (ImGui::Button(cell_txt, ImVec2(cell_sz, cell_sz))) {
                            four_game.click_cell(r, c);
                        }

                        ImVec2 c_min = ImGui::GetItemRectMin();
                        ImVec2 c_max = ImGui::GetItemRectMax();

                        if (sym == 'X') DrawNeonX(c_min, c_max);
                        else if (sym == 'O') DrawNeonO(c_min, c_max);

                        if (is_selected) {
                            DrawNeonRing(c_min, c_max, IM_COL32(255, 195, 55, 255), IM_COL32(255, 175, 30, 255), 8.0f);
                        }
                        else if (is_valid_dest) {
                            DrawNeonRing(c_min, c_max, IM_COL32(65, 215, 255, 220), IM_COL32(45, 170, 255, 180), 8.0f);
                        }
                        else if (is_last) {
                            DrawNeonRing(c_min, c_max, IM_COL32(255, 65, 150, 255), IM_COL32(255, 45, 130, 255), 8.0f);
                        }

                        if (pushed_cols > 0) {
                            ImGui::PopStyleColor(pushed_cols);
                        }

                        if (c < 3) ImGui::SameLine();
                    }
                }

                if (four_game.outcome != OutcomeType::None) {
                    ImGui::Spacing();
                    ImGui::Spacing();
                    ImGui::BeginChild("FourResultPostCard", ImVec2(ImGui::GetContentRegionAvail().x, 116.0f), true);
                    DrawNeonRing(ImGui::GetItemRectMin(), ImGui::GetItemRectMax(),
                        IM_COL32(108, 99, 255, 255), IM_COL32(70, 210, 255, 220), 10.0f);

                    std::string headline;
                    if (four_game.outcome == OutcomeType::Player1Win) {
                        headline = "VICTORY: " + four_game.p1_name + " (X) WINS!";
                    }
                    else if (four_game.outcome == OutcomeType::Player2Win) {
                        headline = "VICTORY: " + four_game.p2_name + " (O) WINS!";
                    }
                    else {
                        headline = "MATCH RESULT: DRAW!";
                    }

                    ImGui::SetWindowFontScale(1.25f);
                    ImGui::TextColored(amber_accent, "%s", headline.c_str());
                    ImGui::SetWindowFontScale(1.0f);

                    ImGui::Spacing();
                    PushRunButtonStyle();
                    if (ImGui::Button("Play Again", ImVec2(140.0f, 36.0f))) {
                        four_game.reset();
                    }
                    PopRunButtonStyle();
                    ImGui::SameLine();
                    if (ImGui::Button("Edit Players", ImVec2(130.0f, 36.0f))) {
                        prepare_player_buffers();
                    }
                    ImGui::EndChild();
                }
            }
            // =====================================================
            // Game #8: Pyramid XO with Neon X & O
            // =====================================================
            else if (active_game_id == 8) {
                ImGui::TextColored(amber_accent, "ACTIVE TURN / STATUS:");
                ImGui::SameLine();
                ImGui::TextColored(cyan_accent, "%s", pyramid_game.status.c_str());
                ImGui::Spacing();
                ImGui::Separator();
                ImGui::Spacing();

                auto mat = pyramid_game.board.get_board_matrix();
                int rows = static_cast<int>(mat.size());
                int cols = (rows > 0) ? static_cast<int>(mat[0].size()) : 5;

                float cell_sz = 96.0f;
                float spacing_x = ImGui::GetStyle().ItemSpacing.x;
                float grid_w = cols * cell_sz + (cols - 1) * spacing_x;
                float start_x = (ImGui::GetContentRegionAvail().x - grid_w) * 0.5f;
                if (start_x < 12.0f) start_x = 12.0f;

                ImGui::Spacing();
                for (int r = 0; r < rows; ++r) {
                    ImGui::SetCursorPosX(start_x);
                    for (int c = 0; c < cols; ++c) {
                        bool valid = pyramid_game.board.is_valid_cell(r, c);
                        if (!valid) {
                            ImGui::Dummy(ImVec2(cell_sz, cell_sz));
                        }
                        else {
                            char sym = mat[r][c];
                            bool is_last = (r == pyramid_game.last_r && c == pyramid_game.last_c);
                            bool has_sym = (sym == 'X' || sym == 'O');

                            if (has_sym) {
                                ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.11f, 0.10f, 0.24f, 1.00f));
                                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.14f, 0.13f, 0.30f, 1.00f));
                            }

                            char cell_txt[24];
                            snprintf(cell_txt, sizeof(cell_txt), "##pyr_c_%d_%d", r, c);

                            if (ImGui::Button(cell_txt, ImVec2(cell_sz, cell_sz))) {
                                pyramid_game.play_at(r, c);
                            }

                            ImVec2 c_min = ImGui::GetItemRectMin();
                            ImVec2 c_max = ImGui::GetItemRectMax();

                            if (sym == 'X') DrawNeonX(c_min, c_max);
                            else if (sym == 'O') DrawNeonO(c_min, c_max);

                            if (is_last) {
                                DrawNeonRing(c_min, c_max, IM_COL32(255, 65, 150, 255), IM_COL32(255, 45, 130, 255), 8.0f);
                            }

                            if (has_sym) {
                                ImGui::PopStyleColor(2);
                            }
                        }
                        if (c < cols - 1) ImGui::SameLine();
                    }
                }

                if (pyramid_game.outcome != OutcomeType::None) {
                    ImGui::Spacing();
                    ImGui::Spacing();
                    ImGui::BeginChild("PyrResultPostCard", ImVec2(ImGui::GetContentRegionAvail().x, 116.0f), true);
                    DrawNeonRing(ImGui::GetItemRectMin(), ImGui::GetItemRectMax(),
                        IM_COL32(108, 99, 255, 255), IM_COL32(70, 210, 255, 220), 10.0f);

                    std::string headline;
                    if (pyramid_game.outcome == OutcomeType::Player1Win) {
                        headline = "VICTORY: " + pyramid_game.p1_name + " (X) WINS!";
                    }
                    else if (pyramid_game.outcome == OutcomeType::Player2Win) {
                        headline = "VICTORY: " + pyramid_game.p2_name + " (O) WINS!";
                    }
                    else {
                        headline = "MATCH RESULT: DRAW!";
                    }

                    ImGui::SetWindowFontScale(1.25f);
                    ImGui::TextColored(amber_accent, "%s", headline.c_str());
                    ImGui::SetWindowFontScale(1.0f);

                    ImGui::Spacing();
                    PushRunButtonStyle();
                    if (ImGui::Button("Play Again", ImVec2(140.0f, 36.0f))) {
                        pyramid_game.reset();
                    }
                    PopRunButtonStyle();
                    ImGui::SameLine();
                    if (ImGui::Button("Edit Players", ImVec2(130.0f, 36.0f))) {
                        prepare_player_buffers();
                    }
                    ImGui::EndChild();
                }
            }
            // =====================================================
            // Game #9: Numerical Game
            // =====================================================
            else if (active_game_id == 9) {
                ImGui::TextColored(amber_accent, "ACTIVE TURN / STATUS:");
                ImGui::SameLine();
                ImGui::TextColored(cyan_accent, "%s", num_game.status.c_str());
                ImGui::Spacing();
                ImGui::Separator();
                ImGui::Spacing();

                auto mat = num_game.board.get_board_matrix();
                float cell_sz = 104.0f;
                float grid_w = cell_sz * 3.0f + ImGui::GetStyle().ItemSpacing.x * 2.0f;
                float start_x = (ImGui::GetContentRegionAvail().x - grid_w) * 0.5f;
                if (start_x < 12.0f) start_x = 12.0f;

                for (int r = 0; r < 3; ++r) {
                    ImGui::SetCursorPosX(start_x);
                    for (int c = 0; c < 3; ++c) {
                        int val = (r < static_cast<int>(mat.size()) && c < static_cast<int>(mat[r].size()))
                            ? mat[r][c] : 0;

                        bool is_last = (r == num_game.last_r && c == num_game.last_c);
                        bool has_val = (val != 0);

                        if (has_val) {
                            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.14f, 0.17f, 0.32f, 1.00f));
                            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.18f, 0.22f, 0.40f, 1.00f));
                            ImGui::PushStyleColor(ImGuiCol_Text, (val % 2 == 1) ? cyan_accent : pink_accent);
                        }

                        char cell_txt[24];
                        if (!has_val) snprintf(cell_txt, sizeof(cell_txt), "##num_c_%d_%d", r, c);
                        else snprintf(cell_txt, sizeof(cell_txt), "%d##num_c_%d_%d", val, r, c);

                        ImGui::SetWindowFontScale(1.45f);
                        if (ImGui::Button(cell_txt, ImVec2(cell_sz, cell_sz))) {
                            num_game.play_at(r, c);
                        }
                        ImGui::SetWindowFontScale(1.0f);

                        if (is_last) {
                            DrawNeonRing(ImGui::GetItemRectMin(), ImGui::GetItemRectMax(),
                                IM_COL32(255, 65, 150, 255), IM_COL32(255, 45, 130, 255), 8.0f);
                        }

                        if (has_val) {
                            ImGui::PopStyleColor(3);
                        }
                        if (c < 2) ImGui::SameLine();
                    }
                }

                if (num_game.outcome != OutcomeType::None) {
                    ImGui::Spacing();
                    ImGui::Spacing();
                    ImGui::BeginChild("ResultPostCard", ImVec2(ImGui::GetContentRegionAvail().x, 116.0f), true);
                    DrawNeonRing(ImGui::GetItemRectMin(), ImGui::GetItemRectMax(),
                        IM_COL32(108, 99, 255, 255), IM_COL32(70, 210, 255, 220), 10.0f);

                    std::string headline;
                    if (num_game.outcome == OutcomeType::Player1Win) {
                        headline = "VICTORY: " + num_game.p1_name + " WINS! (SUM = 15)";
                    }
                    else if (num_game.outcome == OutcomeType::Player2Win) {
                        headline = "VICTORY: " + num_game.p2_name + " WINS! (SUM = 15)";
                    }
                    else {
                        headline = "MATCH RESULT: DRAW!";
                    }

                    ImGui::SetWindowFontScale(1.25f);
                    ImGui::TextColored(amber_accent, "%s", headline.c_str());
                    ImGui::SetWindowFontScale(1.0f);

                    ImGui::Spacing();
                    PushRunButtonStyle();
                    if (ImGui::Button("Play Again", ImVec2(140.0f, 36.0f))) {
                        num_game.reset();
                    }
                    PopRunButtonStyle();
                    ImGui::SameLine();
                    if (ImGui::Button("Edit Players", ImVec2(130.0f, 36.0f))) {
                        prepare_player_buffers();
                    }
                    ImGui::EndChild();
                }
            }
            // =====================================================
            // Game #10: Memory XO (Hidden '#' during play, revealed at end!)
            // =====================================================
            else if (active_game_id == 10) {
                ImGui::TextColored(amber_accent, "ACTIVE TURN / STATUS:");
                ImGui::SameLine();
                ImGui::TextColored(cyan_accent, "%s", memory_game.status.c_str());
                ImGui::Spacing();
                ImGui::Separator();
                ImGui::Spacing();

                bool reveal = (memory_game.outcome != OutcomeType::None);
                auto mat = reveal ? memory_game.board.get_board_matrix()
                    : memory_game.board.get_display_matrix();

                float cell_sz = 104.0f;
                float grid_w = cell_sz * 3.0f + ImGui::GetStyle().ItemSpacing.x * 2.0f;
                float start_x = (ImGui::GetContentRegionAvail().x - grid_w) * 0.5f;
                if (start_x < 12.0f) start_x = 12.0f;

                for (int r = 0; r < 3; ++r) {
                    ImGui::SetCursorPosX(start_x);
                    for (int c = 0; c < 3; ++c) {
                        char sym = mat[r][c];
                        bool is_last = (r == memory_game.last_r && c == memory_game.last_c);
                        bool is_hidden = (sym == '#');
                        bool has_mark = (sym == 'X' || sym == 'O');

                        if (is_hidden || has_mark) {
                            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.11f, 0.10f, 0.24f, 1.00f));
                            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.15f, 0.14f, 0.32f, 1.00f));
                            ImGui::PushStyleColor(ImGuiCol_Text, is_hidden ? amber_accent : cyan_accent);
                        }

                        char cell_txt[24];
                        if (is_hidden) snprintf(cell_txt, sizeof(cell_txt), "#%s##mem_c_%d_%d", "", r, c);
                        else snprintf(cell_txt, sizeof(cell_txt), "##mem_c_%d_%d", r, c);

                        ImGui::SetWindowFontScale(is_hidden ? 1.65f : 1.0f);
                        if (ImGui::Button(cell_txt, ImVec2(cell_sz, cell_sz))) {
                            memory_game.play_at(r, c);
                        }
                        ImGui::SetWindowFontScale(1.0f);

                        ImVec2 c_min = ImGui::GetItemRectMin();
                        ImVec2 c_max = ImGui::GetItemRectMax();

                        if (sym == 'X') DrawNeonX(c_min, c_max);
                        else if (sym == 'O') DrawNeonO(c_min, c_max);

                        if (is_last) {
                            DrawNeonRing(c_min, c_max, IM_COL32(255, 65, 150, 255), IM_COL32(255, 45, 130, 255), 8.0f);
                        }

                        if (is_hidden || has_mark) {
                            ImGui::PopStyleColor(3);
                        }
                        if (c < 2) ImGui::SameLine();
                    }
                }

                if (memory_game.outcome != OutcomeType::None) {
                    ImGui::Spacing();
                    ImGui::Spacing();
                    ImGui::BeginChild("MemoryResultPostCard", ImVec2(ImGui::GetContentRegionAvail().x, 116.0f), true);
                    DrawNeonRing(ImGui::GetItemRectMin(), ImGui::GetItemRectMax(),
                        IM_COL32(108, 99, 255, 255), IM_COL32(70, 210, 255, 220), 10.0f);

                    std::string headline;
                    if (memory_game.outcome == OutcomeType::Player1Win) {
                        headline = "VICTORY: " + memory_game.p1_name + " (X) WINS!";
                    }
                    else if (memory_game.outcome == OutcomeType::Player2Win) {
                        headline = "VICTORY: " + memory_game.p2_name + " (O) WINS!";
                    }
                    else {
                        headline = "MATCH RESULT: DRAW!";
                    }

                    ImGui::SetWindowFontScale(1.25f);
                    ImGui::TextColored(amber_accent, "%s", headline.c_str());
                    ImGui::SetWindowFontScale(1.0f);

                    ImGui::Spacing();
                    PushRunButtonStyle();
                    if (ImGui::Button("Play Again", ImVec2(140.0f, 36.0f))) {
                        memory_game.reset();
                    }
                    PopRunButtonStyle();
                    ImGui::SameLine();
                    if (ImGui::Button("Edit Players", ImVec2(130.0f, 36.0f))) {
                        prepare_player_buffers();
                    }
                    ImGui::EndChild();
                }
            }
            // =====================================================
            // Fallback Demo 3x3 Board (Game #11: Ultimate XO)
            // =====================================================
            else {
                ImGui::TextColored(amber_accent, "ACTIVE TURN / STATUS:");
                ImGui::SameLine();
                ImGui::TextColored(cyan_accent, "%s", demo_game.status.c_str());
                ImGui::Spacing();
                ImGui::Separator();
                ImGui::Spacing();

                float cell_sz = 104.0f;
                float grid_w = cell_sz * 3.0f + ImGui::GetStyle().ItemSpacing.x * 2.0f;
                float start_x = (ImGui::GetContentRegionAvail().x - grid_w) * 0.5f;
                if (start_x < 12.0f) start_x = 12.0f;

                for (int r = 0; r < 3; ++r) {
                    ImGui::SetCursorPosX(start_x);
                    for (int c = 0; c < 3; ++c) {
                        int idx = r * 3 + c;
                        char sym = demo_game.grid[idx];
                        bool has_sym = (sym == 'X' || sym == 'O');

                        if (has_sym) {
                            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.11f, 0.10f, 0.24f, 1.00f));
                        }

                        char label[24];
                        snprintf(label, sizeof(label), "##demo_c_%d", idx);

                        if (ImGui::Button(label, ImVec2(cell_sz, cell_sz))) {
                            if (!demo_game.is_current_turn_ai()) {
                                demo_game.play_cell(idx);
                            }
                        }

                        ImVec2 c_min = ImGui::GetItemRectMin();
                        ImVec2 c_max = ImGui::GetItemRectMax();

                        if (sym == 'X') DrawNeonX(c_min, c_max);
                        else if (sym == 'O') DrawNeonO(c_min, c_max);

                        if (idx == demo_game.last_idx) {
                            DrawNeonRing(c_min, c_max, IM_COL32(255, 65, 150, 255), IM_COL32(255, 45, 130, 255), 8.0f);
                        }
                        if (has_sym) {
                            ImGui::PopStyleColor(1);
                        }
                        if (c < 2) ImGui::SameLine();
                    }
                }

                if (demo_game.outcome != OutcomeType::None) {
                    ImGui::Spacing();
                    ImGui::Spacing();
                    ImGui::BeginChild("DemoResultPostCard", ImVec2(ImGui::GetContentRegionAvail().x, 116.0f), true);
                    DrawNeonRing(ImGui::GetItemRectMin(), ImGui::GetItemRectMax(),
                        IM_COL32(108, 99, 255, 255), IM_COL32(70, 210, 255, 220), 10.0f);

                    std::string headline;
                    if (demo_game.outcome == OutcomeType::Player1Win) headline = "VICTORY: " + demo_game.p1_name + " (X) WINS!";
                    else if (demo_game.outcome == OutcomeType::Player2Win) headline = "VICTORY: " + demo_game.p2_name + " (O) WINS!";
                    else headline = "MATCH RESULT: DRAW!";

                    ImGui::SetWindowFontScale(1.25f);
                    ImGui::TextColored(amber_accent, "%s", headline.c_str());
                    ImGui::SetWindowFontScale(1.0f);

                    ImGui::Spacing();
                    PushRunButtonStyle();
                    if (ImGui::Button("Play Again", ImVec2(140.0f, 36.0f))) {
                        demo_game.reset();
                    }
                    PopRunButtonStyle();
                    ImGui::EndChild();
                }
            }

            ImGui::EndChild();

            ImGui::SameLine();

            ImGui::BeginChild("SideInspector", ImVec2(0.0f, body_h), true);

            ImGui::TextColored(cyan_accent, "MATCH REGISTERS");
            ImGui::Separator();
            ImGui::Spacing();

            if (active_game_id == 1) {
                ImGui::TextColored(cyan_accent, "Player 1 (S): %s %s", sus_game.p1_name.c_str(), sus_game.p1_is_ai ? "[AI]" : "");
                ImGui::TextColored(pink_accent, "Player 2 (U): %s %s", sus_game.p2_name.c_str(), sus_game.p2_is_ai ? "[AI]" : "");
                ImGui::Spacing();
                ImGui::Separator();
                ImGui::Spacing();

                ImGui::SetWindowFontScale(1.20f);
                ImGui::TextColored(cyan_accent, "Score [S]: %d", sus_game.board.get_score('S'));
                ImGui::TextColored(pink_accent, "Score [U]: %d", sus_game.board.get_score('U'));
                ImGui::SetWindowFontScale(1.0f);

                ImGui::Spacing();
                ImGui::Separator();
                ImGui::Spacing();
                ImGui::TextWrapped("How to Play:");
                ImGui::BulletText("Player 1 places 'S', Player 2 places 'U'.");
                ImGui::BulletText("Every new 'S-U-S' line formed scores +1 point for the player who completed it.");
                ImGui::BulletText("Highest score when the 3x3 board fills wins!");
                ImGui::Spacing();
                ImGui::TextColored(pink_accent, "A pink ring marks the cell that changed in the last action.");
            }
            else if (active_game_id == 2) {
                ImGui::TextColored(cyan_accent, "Player 1 (Cyan): %s %s", c4_game.p1_name.c_str(), c4_game.p1_is_ai ? "[AI]" : "");
                ImGui::TextColored(pink_accent, "Player 2 (Pink): %s %s", c4_game.p2_name.c_str(), c4_game.p2_is_ai ? "[AI]" : "");
                ImGui::Spacing();
                ImGui::Separator();
                ImGui::Spacing();
                ImGui::TextWrapped("How to Play:");
                ImGui::BulletText("Click any column (1-7) or cell to drop your neon disc.");
                ImGui::BulletText("Discs stack from the bottom up.");
                ImGui::BulletText("First to connect 4 discs horizontally, vertically, or diagonally wins!");
                ImGui::Spacing();
                ImGui::TextColored(pink_accent, "A pink ring marks the disc dropped in the last action.");
            }
            else if (active_game_id == 3) {
                ImGui::TextColored(cyan_accent, "Player 1 (Neon X): %s %s", five_game.p1_name.c_str(), five_game.p1_is_ai ? "[AI]" : "");
                ImGui::TextColored(pink_accent, "Player 2 (Neon O): %s %s", five_game.p2_name.c_str(), five_game.p2_is_ai ? "[AI]" : "");
                ImGui::Spacing();
                ImGui::Separator();
                ImGui::Spacing();

                ImGui::SetWindowFontScale(1.18f);
                ImGui::TextColored(cyan_accent, "3-in-a-row [X]: %d", five_game.board.CountThree_inRow('X'));
                ImGui::TextColored(pink_accent, "3-in-a-row [O]: %d", five_game.board.CountThree_inRow('O'));
                ImGui::TextColored(amber_accent, "Moves Played: %d / 24", five_game.board.get_n_moves());
                ImGui::SetWindowFontScale(1.0f);

                ImGui::Spacing();
                ImGui::Separator();
                ImGui::Spacing();
                ImGui::TextWrapped("How to Play:");
                ImGui::BulletText("Players alternate placing X and O until 24 cells are filled (1 empty cell remains).");
                ImGui::BulletText("Each 3-in-a-row sequence (horizontal, vertical, or diagonal) scores 1 point.");
                ImGui::BulletText("Player with the most 3-in-a-row sequences wins!");
                ImGui::Spacing();
                ImGui::TextColored(pink_accent, "A pink ring marks the cell that changed in the last action.");
            }
            else if (active_game_id == 4) {
                ImGui::TextColored(cyan_accent, "Player 1: %s %s", word_game.p1_name.c_str(), word_game.p1_is_ai ? "[AI]" : "");
                ImGui::TextColored(pink_accent, "Player 2: %s %s", word_game.p2_name.c_str(), word_game.p2_is_ai ? "[AI]" : "");
                ImGui::TextColored(amber_accent, "Selected Letter: %c", word_game.selected_letter);
                ImGui::Spacing();

                ImGui::TextColored(muted_col, "Pick Letter (or type A-Z):");
                bool disabled = (word_game.outcome != OutcomeType::None) || word_game.is_current_turn_ai();
                if (disabled) ImGui::BeginDisabled();

                for (int i = 0; i < 26; ++i) {
                    char ch = static_cast<char>('A' + i);
                    bool picked = (word_game.selected_letter == ch);
                    if (picked) PushRunButtonStyle();

                    char lbl[16];
                    snprintf(lbl, sizeof(lbl), "%c##wlet_%c", ch, ch);
                    if (ImGui::Button(lbl, ImVec2(36.0f, 34.0f))) {
                        word_game.selected_letter = ch;
                        std::string cur_name = (word_game.turn == 1) ? word_game.p1_name : word_game.p2_name;
                        word_game.status = cur_name + " turn (Selected: " + std::string(1, ch) + ")";
                    }
                    if (picked) PopRunButtonStyle();

                    if ((i % 7) != 6 && i < 25) ImGui::SameLine();
                }

                if (disabled) ImGui::EndDisabled();

                ImGui::Spacing();
                ImGui::Separator();
                ImGui::Spacing();
                ImGui::TextWrapped("Objective: First to complete a valid 3-letter word (row, column, or diagonal) wins!");
                ImGui::TextColored(pink_accent, "A pink ring marks the cell that changed in the last action.");
            }
            else if (active_game_id == 5) {
                ImGui::TextColored(cyan_accent, "Player 1 (Neon X): %s %s", misere_game.p1_name.c_str(), misere_game.p1_is_ai ? "[AI]" : "");
                ImGui::TextColored(pink_accent, "Player 2 (Neon O): %s %s", misere_game.p2_name.c_str(), misere_game.p2_is_ai ? "[AI]" : "");
                ImGui::Spacing();
                ImGui::Separator();
                ImGui::Spacing();
                ImGui::TextWrapped("How to Play (Misere Rules):");
                ImGui::BulletText("Standard 3x3 grid, reversed win condition!");
                ImGui::BulletText("Completing 3-in-a-row LOSES immediately.");
                ImGui::BulletText("Force your opponent into making a line of 3 to win.");
                ImGui::Spacing();
                ImGui::TextColored(pink_accent, "A pink ring marks the cell that changed in the last action.");
            }
            else if (active_game_id == 6) {
                ImGui::TextColored(cyan_accent, "Player 1 (Neon X): %s %s", diamond_game.p1_name.c_str(), diamond_game.p1_is_ai ? "[AI]" : "");
                ImGui::TextColored(pink_accent, "Player 2 (Neon O): %s %s", diamond_game.p2_name.c_str(), diamond_game.p2_is_ai ? "[AI]" : "");
                ImGui::Spacing();
                ImGui::Separator();
                ImGui::Spacing();
                ImGui::TextWrapped("How to Play (Diamond XO):");
                ImGui::BulletText("13 playable cells in a 5x5 diamond (rows 1, 3, 5, 3, 1).");
                ImGui::BulletText("Win requires a 3-cell line AND a 4-cell line in different directions.");
                ImGui::BulletText("The two lines must share exactly ONE cell.");
                ImGui::Spacing();
                ImGui::TextColored(pink_accent, "A pink ring marks the cell that changed in the last action.");
            }
            else if (active_game_id == 7) {
                ImGui::TextColored(cyan_accent, "Player 1 (Neon X): %s %s", four_game.p1_name.c_str(), four_game.p1_is_ai ? "[AI]" : "");
                ImGui::TextColored(pink_accent, "Player 2 (Neon O): %s %s", four_game.p2_name.c_str(), four_game.p2_is_ai ? "[AI]" : "");
                ImGui::Spacing();
                ImGui::Separator();
                ImGui::Spacing();
                ImGui::TextWrapped("How to Play:");
                ImGui::BulletText("Click one of your pieces (amber ring).");
                ImGui::BulletText("Click an adjacent empty cell (cyan ring) to slide it.");
                ImGui::BulletText("Align 3 pieces in a row, column, or diagonal to win!");
                ImGui::Spacing();
                ImGui::TextColored(pink_accent, "A pink ring marks the cell that changed in the last action.");
            }
            else if (active_game_id == 8) {
                ImGui::TextColored(cyan_accent, "Player 1 (Neon X): %s %s", pyramid_game.p1_name.c_str(), pyramid_game.p1_is_ai ? "[AI]" : "");
                ImGui::TextColored(pink_accent, "Player 2 (Neon O): %s %s", pyramid_game.p2_name.c_str(), pyramid_game.p2_is_ai ? "[AI]" : "");
                ImGui::Spacing();
                ImGui::Separator();
                ImGui::Spacing();
                ImGui::TextWrapped("Objective: First to align 3 marks horizontally, vertically, or diagonally inside the pyramid wins.");
                ImGui::Spacing();
                ImGui::TextColored(pink_accent, "A pink ring marks the cell that changed in the last action.");
            }
            else if (active_game_id == 9) {
                ImGui::TextColored(cyan_accent, "Player 1 (Odd):  %s %s", num_game.p1_name.c_str(), num_game.p1_is_ai ? "[AI]" : "");
                ImGui::TextColored(pink_accent, "Player 2 (Even): %s %s", num_game.p2_name.c_str(), num_game.p2_is_ai ? "[AI]" : "");
                ImGui::TextColored(amber_accent, "Picked Number: %d", num_game.selected_num);
                ImGui::Spacing();

                ImGui::TextColored(muted_col, "Odd Numbers (1, 3, 5, 7, 9):");
                for (int idx = 0; idx < 5; ++idx) {
                    int n = 1 + idx * 2;
                    bool disabled = num_game.used[n] || (num_game.outcome != OutcomeType::None)
                        || (num_game.turn != 1) || num_game.p1_is_ai;
                    if (disabled) ImGui::BeginDisabled();

                    bool picked = (num_game.selected_num == n && num_game.turn == 1);
                    if (picked) PushRunButtonStyle();

                    char lbl[24];
                    snprintf(lbl, sizeof(lbl), "%d##odd_%d", n, n);
                    if (ImGui::Button(lbl, ImVec2(46.0f, 40.0f))) {
                        num_game.selected_num = n;
                    }
                    if (picked) PopRunButtonStyle();
                    if (disabled) ImGui::EndDisabled();
                    if (idx < 4) ImGui::SameLine();
                }

                ImGui::Spacing();
                ImGui::TextColored(muted_col, "Even Numbers (2, 4, 6, 8):");
                for (int idx = 0; idx < 4; ++idx) {
                    int n = 2 + idx * 2;
                    bool disabled = num_game.used[n] || (num_game.outcome != OutcomeType::None)
                        || (num_game.turn != 2) || num_game.p2_is_ai;
                    if (disabled) ImGui::BeginDisabled();

                    bool picked = (num_game.selected_num == n && num_game.turn == 2);
                    if (picked) PushRunButtonStyle();

                    char lbl[24];
                    snprintf(lbl, sizeof(lbl), "%d##even_%d", n, n);
                    if (ImGui::Button(lbl, ImVec2(46.0f, 40.0f))) {
                        num_game.selected_num = n;
                    }
                    if (picked) PopRunButtonStyle();
                    if (disabled) ImGui::EndDisabled();
                    if (idx < 3) ImGui::SameLine();
                }

                ImGui::Spacing();
                ImGui::Separator();
                ImGui::Spacing();
                ImGui::TextWrapped("Objective: First to complete any row, column, or diagonal with sum = 15 wins.");
                ImGui::TextColored(pink_accent, "A pink ring marks the cell that changed in the last action.");
            }
            else if (active_game_id == 10) {
                ImGui::TextColored(cyan_accent, "Player 1 (Neon X): %s %s", memory_game.p1_name.c_str(), memory_game.p1_is_ai ? "[AI]" : "");
                ImGui::TextColored(pink_accent, "Player 2 (Neon O): %s %s", memory_game.p2_name.c_str(), memory_game.p2_is_ai ? "[AI]" : "");
                ImGui::Spacing();
                ImGui::Separator();
                ImGui::Spacing();
                ImGui::TextWrapped("How to Play (Memory XO):");
                ImGui::BulletText("Placed marks are hidden as '#' during play.");
                ImGui::BulletText("Remember where both players' marks are!");
                ImGui::BulletText("First to align 3 marks wins — board reveals when the match ends.");
                ImGui::Spacing();
                ImGui::TextColored(pink_accent, "A pink ring marks the cell that changed in the last action.");
            }
            else {
                ImGui::TextColored(cyan_accent, "Player 1 (Neon X): %s %s", demo_game.p1_name.c_str(), demo_game.p1_is_ai ? "[AI]" : "");
                ImGui::TextColored(pink_accent, "Player 2 (Neon O): %s %s", demo_game.p2_name.c_str(), demo_game.p2_is_ai ? "[AI]" : "");
                ImGui::Spacing();
                ImGui::TextColored(pink_accent, "A pink ring marks the cell that changed in the last action.");
            }

            ImGui::EndChild();
        }

        if (trigger_open_players) {
            ImGui::OpenPopup("Enter Players");
            trigger_open_players = false;
        }

        ImGui::SetNextWindowPos(ImVec2(vp->Pos.x + vp->Size.x * 0.5f, vp->Pos.y + vp->Size.y * 0.5f),
            ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
        ImGui::SetNextWindowSize(ImVec2(480.0f, 365.0f), ImGuiCond_Appearing);

        if (ImGui::BeginPopupModal("Enter Players", nullptr,
            ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollbar)) {
            int popup_game_id = games[selected_game].id;
            ImGui::TextColored(cyan_accent, "GAME: %s", games[selected_game].title.c_str());
            ImGui::Separator();
            ImGui::Spacing();

            ImGui::TextColored(cyan_accent, "Player 1 (S / Cyan / Odd / Neon X):");
            ImGui::RadioButton("Human##p1_h", &p1_type, 0);
            ImGui::SameLine();
            ImGui::RadioButton("Random Computer##p1_ai", &p1_type, 1);
            ImGui::SetNextItemWidth(-1.0f);
            ImGui::InputTextWithHint("##p1_input",
                p1_type == 1 ? "Random Bot 1 (or enter custom name)..." : "Enter name of Player 1...",
                p1_buf, sizeof(p1_buf));

            ImGui::Spacing();
            ImGui::TextColored(pink_accent, "Player 2 (U / Pink / Even / Neon O):");
            ImGui::RadioButton("Human##p2_h", &p2_type, 0);
            ImGui::SameLine();
            ImGui::RadioButton("Random Computer##p2_ai", &p2_type, 1);
            ImGui::SetNextItemWidth(-1.0f);
            ImGui::InputTextWithHint("##p2_input",
                p2_type == 1 ? "Random Bot 2 (or enter custom name)..." : "Enter name of Player 2...",
                p2_buf, sizeof(p2_buf));

            ImGui::Spacing();
            ImGui::Spacing();

            if (ImGui::Button("Cancel", ImVec2(120.0f, 38.0f))) {
                ImGui::CloseCurrentPopup();
            }
            ImGui::SameLine();
            float start_w = 190.0f;
            ImGui::SetCursorPosX(ImGui::GetWindowWidth() - start_w - 20.0f);
            PushRunButtonStyle();
            if (ImGui::Button("Run Match", ImVec2(start_w, 38.0f))) {
                if (popup_game_id == 1) {
                    sus_game.set_players(p1_buf, p1_type == 1, p2_buf, p2_type == 1);
                }
                else if (popup_game_id == 2) {
                    c4_game.set_players(p1_buf, p1_type == 1, p2_buf, p2_type == 1);
                }
                else if (popup_game_id == 3) {
                    five_game.set_players(p1_buf, p1_type == 1, p2_buf, p2_type == 1);
                }
                else if (popup_game_id == 4) {
                    word_game.set_players(p1_buf, p1_type == 1, p2_buf, p2_type == 1);
                }
                else if (popup_game_id == 5) {
                    misere_game.set_players(p1_buf, p1_type == 1, p2_buf, p2_type == 1);
                }
                else if (popup_game_id == 6) {
                    diamond_game.set_players(p1_buf, p1_type == 1, p2_buf, p2_type == 1);
                }
                else if (popup_game_id == 7) {
                    four_game.set_players(p1_buf, p1_type == 1, p2_buf, p2_type == 1);
                }
                else if (popup_game_id == 8) {
                    pyramid_game.set_players(p1_buf, p1_type == 1, p2_buf, p2_type == 1);
                }
                else if (popup_game_id == 9) {
                    num_game.set_players(p1_buf, p1_type == 1, p2_buf, p2_type == 1);
                }
                else if (popup_game_id == 10) {
                    memory_game.set_players(p1_buf, p1_type == 1, p2_buf, p2_type == 1);
                }
                else {
                    demo_game.set_players(p1_buf, p1_type == 1, p2_buf, p2_type == 1);
                }
                screen = ScreenMode::ActiveGame;
                ImGui::CloseCurrentPopup();
            }
            PopRunButtonStyle();

            ImGui::EndPopup();
        }

        ImGui::End();

        ImGui::Render();
        const float clear_color[4] = { 0.055f, 0.067f, 0.133f, 1.00f };
        g_pd3dDeviceContext->OMSetRenderTargets(1, &g_mainRenderTargetView, nullptr);
        g_pd3dDeviceContext->ClearRenderTargetView(g_mainRenderTargetView, clear_color);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

        HRESULT hr = g_pSwapChain->Present(1, 0);
        g_SwapChainOccluded = (hr == DXGI_STATUS_OCCLUDED);
    }

    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();

    CleanupDeviceD3D();
    ::DestroyWindow(hwnd);
    ::UnregisterClassW(wc.lpszClassName, wc.hInstance);

    return 0;
}

bool CreateDeviceD3D(HWND hWnd) {
    DXGI_SWAP_CHAIN_DESC sd;
    ZeroMemory(&sd, sizeof(sd));
    sd.BufferCount = 2;
    sd.BufferDesc.Width = 0;
    sd.BufferDesc.Height = 0;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferDesc.RefreshRate.Numerator = 60;
    sd.BufferDesc.RefreshRate.Denominator = 1;
    sd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = hWnd;
    sd.SampleDesc.Count = 1;
    sd.SampleDesc.Quality = 0;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    UINT createDeviceFlags = 0;
    D3D_FEATURE_LEVEL featureLevel;
    const D3D_FEATURE_LEVEL featureLevelArray[2] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0 };
    HRESULT res = D3D11CreateDeviceAndSwapChain(
        nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, createDeviceFlags,
        featureLevelArray, 2, D3D11_SDK_VERSION, &sd,
        &g_pSwapChain, &g_pd3dDevice, &featureLevel, &g_pd3dDeviceContext
    );
    if (res == DXGI_ERROR_UNSUPPORTED) {
        res = D3D11CreateDeviceAndSwapChain(
            nullptr, D3D_DRIVER_TYPE_WARP, nullptr, createDeviceFlags,
            featureLevelArray, 2, D3D11_SDK_VERSION, &sd,
            &g_pSwapChain, &g_pd3dDevice, &featureLevel, &g_pd3dDeviceContext
        );
    }
    if (res != S_OK) return false;

    CreateRenderTarget();
    return true;
}

void CleanupDeviceD3D() {
    CleanupRenderTarget();
    if (g_pSwapChain) { g_pSwapChain->Release(); g_pSwapChain = nullptr; }
    if (g_pd3dDeviceContext) { g_pd3dDeviceContext->Release(); g_pd3dDeviceContext = nullptr; }
    if (g_pd3dDevice) { g_pd3dDevice->Release(); g_pd3dDevice = nullptr; }
}

void CreateRenderTarget() {
    ID3D11Texture2D* pBackBuffer;
    g_pSwapChain->GetBuffer(0, IID_PPV_ARGS(&pBackBuffer));
    g_pd3dDevice->CreateRenderTargetView(pBackBuffer, nullptr, &g_mainRenderTargetView);
    pBackBuffer->Release();
}

void CleanupRenderTarget() {
    if (g_mainRenderTargetView) { g_mainRenderTargetView->Release(); g_mainRenderTargetView = nullptr; }
}

LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam))
        return true;

    switch (msg) {
    case WM_SIZE:
        if (wParam == SIZE_MINIMIZED) return 0;
        g_ResizeWidth = (UINT)LOWORD(lParam);
        g_ResizeHeight = (UINT)HIWORD(lParam);
        return 0;
    case WM_SYSCOMMAND:
        if ((wParam & 0xfff0) == SC_KEYMENU) return 0;
        break;
    case WM_DESTROY:
        ::PostQuitMessage(0);
        return 0;
    }
    return ::DefWindowProcW(hWnd, msg, wParam, lParam);
}
