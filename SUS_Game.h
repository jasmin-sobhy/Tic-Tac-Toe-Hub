#pragma once

#include "BoardGame_Framework.h"

#include <array>
#include <memory>
#include <optional>
#include <random>
#include <string>
#include <vector>

class SUSBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';

    std::array<int, 2> scores{ 0, 0 };
    std::vector<int> points_by_move;
    std::vector<bgf::Move<char>> move_history;

    int player_index(char player_symbol) const;
    int count_sus_lines() const;
    bool is_full() const;

public:
    SUSBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    int get_score(char player_symbol) const;
    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char mark) const override;
};

class SUSPlayer : public bgf::Player<char> {
protected:
    char mark;

public:
    SUSPlayer(std::string name, char player_symbol, char mark, bgf::PlayerType type);
    char get_mark() const;
};

class SUSRandomPlayer : public SUSPlayer {
private:
    std::mt19937 rng{ std::random_device{}() };

public:
    SUSRandomPlayer(std::string name, char player_symbol, char mark);
    std::optional<bgf::Move<char>> choose_move() override;
};

class SUSAIPlayer : public SUSPlayer {
private:
    char opponent_mark;

public:
    SUSAIPlayer(std::string name, char player_symbol, char mark, char opponent_mark);
    std::optional<bgf::Move<char>> choose_move() override;
};

class SUSConsoleUI : public bgf::ConsoleUI<char> {
private:
    char prompt_mark(const std::string& label, char required_mark = '\0');

public:
    SUSConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
