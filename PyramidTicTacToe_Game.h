#pragma once

#include "BoardGame_Framework.h"
#include <vector>
#include <array>
#include <memory>
#include <optional>

using namespace std;
using namespace bgf;

class PyramidBoard : public Board<char> {
private:
    bool is_valid_cell(int x, int y) const;

public:
    PyramidBoard();

    bool update_board(const Move<char>& move) override;
    bool is_win(const Player<char>& player) const override;
    bool is_draw(const Player<char>& player) const override;
    vector<Move<char>> get_valid_moves(char symbol) const override;
};

class PyramidConsoleUI : public ConsoleUI<char> {
public:
    PyramidConsoleUI();

    array<shared_ptr<Player<char>>, 2> setup_players() override;
    optional<Move<char>> get_human_move(const Player<char>& player) override;
};
