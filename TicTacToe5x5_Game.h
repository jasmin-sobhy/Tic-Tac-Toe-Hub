#pragma once
#pragma once

#include "BoardGame_Framework.h"

#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

// 5x5 Tic-Tac-Toe
// 24 moves are played (12 for each player).
// The player who has more three-in-a-row sequences wins.

// ---------- Board ----------
class TicTacToe5x5Board : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    static constexpr int MAX_MOVES = 24;

public:
    TicTacToe5x5Board();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    // counts the three-in-a-row sequences of a symbol in any 5x5 matrix
    static int count_sequences(const std::vector<std::vector<char>>& matrix, char symbol);
};

// ---------- Smart AI ----------
class TicTacToe5x5MinimaxPlayer : public bgf::Player<char> {
private:
    char opponent_symbol() const;
    int evaluate(const bgf::Board<char>& sim_board) const;
    int minimax(bgf::Board<char>& sim_board, int depth, bool my_turn) const;

public:
    TicTacToe5x5MinimaxPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

// ---------- Console UI ----------
class TicTacToe5x5ConsoleUI : public bgf::ConsoleUI<char> {
public:
    TicTacToe5x5ConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};