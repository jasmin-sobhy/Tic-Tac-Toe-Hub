#pragma once
#include "BoardGame_Framework.h"
#include <iostream>
#include <vector>
#include <array>
#include <string>
#include <limits>
#include <memory>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <random>
#include <optional>
using namespace std;

class DiamondBoard : public bgf::Board<char>
{
private:

    static constexpr char BLANK = ' ';

public:

    DiamondBoard();

    bool update_board(const bgf::Move<char>& move) override;

    bool is_win(const bgf::Player<char>& player) const override;

    bool is_draw(const bgf::Player<char>& player) const override;

    vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class DiamondAIPlayer : public bgf::Player<char>
{
public:
    DiamondAIPlayer(string name, char symbol);

    optional<bgf::Move<char>> choose_move() override;
};

class DiamondUI : public bgf::ConsoleUI<char>
{
public:

    DiamondUI();

    array<shared_ptr<bgf::Player<char>>, 2> setup_players() override;

    optional<bgf::Move<char>> get_human_move(
        const bgf::Player<char>& player) override;
};