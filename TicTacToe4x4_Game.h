#pragma once

#include "BoardGame_Framework.h"
#include <vector>
#include <array>
#include <memory>
#include <optional>

using namespace std;
using namespace bgf;

class TicTacToe4x4Board : public Board<char> {
public:
    TicTacToe4x4Board();

    bool update_board(const Move<char>& move) override;
    bool is_win(const Player<char>& player) const override;
    bool is_draw(const Player<char>& player) const override;
    vector<Move<char>> get_valid_moves(char symbol) const override;
};

class TicTacToe4x4ConsoleUI : public ConsoleUI<char> {
public:
    TicTacToe4x4ConsoleUI();

    array<shared_ptr<Player<char>>, 2> setup_players() override;
    optional<Move<char>> get_human_move(const Player<char>& player) override;
};
