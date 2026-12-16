#pragma once
#include"BoardGame_Framework.h"
#include<iostream>
#include<memory>
#include<array>
#include<vector>
#include<string>
#include<optional>
using namespace std;
using namespace bgf;

class MisereBoard :public bgf::Board<char> {
public:
    MisereBoard();

    virtual bool update_board(const Move <char>& move)override;
    virtual bool is_lose(const Player<char>& player) const override;
    virtual bool is_draw(const Player<char>& player)const override;
    virtual bool is_win(const Player<char>& player) const override;
    virtual bool undo_move(const Move<char>& move) override;
    virtual vector<Move<char>> get_valid_moves(char symbol) const override;
};

class MisereAIPlayer : public bgf::Player<char> {

public:

    MisereAIPlayer(string name, char symbol);

    optional<bgf::Move<char>> choose_move() override;

};

class MisereUI :public ConsoleUI<char> {
public:
    MisereUI();
    std::array<std::shared_ptr<Player<char>>, 2> setup_players() override;
    optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};