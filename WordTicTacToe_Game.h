#pragma once

#include "BoardGame_Framework.h"

#include <array>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

// Word Tic-Tac-Toe
// Players put letters on a 3x3 board.
// The first player who makes a valid 3-letter word (from dic.txt) wins.
// A word can be read in both directions of any row, column or diagonal.

// ---------- Board ----------
class WordTicTacToeBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';

    std::set<std::string> dictionary;     // all valid 3-letter words

    void load_dictionary();
    bool line_is_word(int start_x, int start_y, int step_x, int step_y) const;

public:
    WordTicTacToeBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    bool has_word() const;                // is there a valid word on the board?
};

// ---------- Smart AI ----------
class WordTicTacToeMinimaxPlayer : public bgf::Player<char> {
private:
    int search(bgf::Board<char>& sim_board, int depth, bool my_turn) const;

public:
    WordTicTacToeMinimaxPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

// ---------- Console UI ----------
class WordTicTacToeConsoleUI : public bgf::ConsoleUI<char> {
public:
    WordTicTacToeConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};