#pragma once

#include <iostream>
#include <string>
#include <array>
#include <memory>
#include <optional>
#include <vector>
#include "BoardGame_Framework.h"

using namespace std;
using namespace bgf;

class NumericalBoard : public bgf::Board<int> {
private:
    static constexpr int BLANK = 0; // Empty cell = 0

public:
    NumericalBoard() : bgf::Board<int>(3, 3, BLANK) {}

    bool update_board(const bgf::Move<int>& move) override {
        int x = move.get_x();
        int y = move.get_y();
        int number = move.get_symbol();

        if (n_moves % 2 == 0) {
            if (number % 2 == 0) {
                return false;
            }
        }
        else {
            if (number % 2 != 0) {
                return false;
            }
        }

        if (number < 1 || number > 9) {
            return false;
        }
        if (!in_bounds(x, y)) {
            return false;
        }
        if (get_cell(x, y) != BLANK) {
            return false;
        }

        for (int i = 0; i < 3; i++) {
            for (int j = 0; j < 3; j++) {
                if (get_cell(i, j) == number) {
                    return false;
                }
            }
        }

        board[x][y] = number;
        n_moves++;
        return true;
    }

    // Supplies every legal move so RandomPlayer can choose one.
    std::vector<bgf::Move<int>> get_valid_moves(int symbol) const override {
        std::vector<bgf::Move<int>> moves;

        for (int x = 0; x < 3; x++) {
            for (int y = 0; y < 3; y++) {
                if (get_cell(x, y) == BLANK) {
                    for (int number = 1; number <= 9; number++) {
                        bool correct_parity = false;

                        if (symbol == 1 && number % 2 != 0) {
                            correct_parity = true;
                        }
                        if (symbol == 2 && number % 2 == 0) {
                            correct_parity = true;
                        }

                        if (correct_parity) {
                            bool already_used = false;
                            for (int i = 0; i < 3; i++) {
                                for (int j = 0; j < 3; j++) {
                                    if (get_cell(i, j) == number) {
                                        already_used = true;
                                    }
                                }
                            }

                            if (!already_used) {
                                moves.push_back(bgf::Move<int>(x, y, number));
                            }
                        }
                    }
                }
            }
        }

        return moves;
    }

    bool is_win(const bgf::Player<int>& player) const override {
        if (get_cell(0, 0) != BLANK &&
            get_cell(0, 1) != BLANK &&
            get_cell(0, 2) != BLANK &&
            get_cell(0, 0) + get_cell(0, 1) + get_cell(0, 2) == 15) {
            return true;
        }
        if (get_cell(1, 0) != BLANK &&
            get_cell(1, 1) != BLANK &&
            get_cell(1, 2) != BLANK &&
            get_cell(1, 0) + get_cell(1, 1) + get_cell(1, 2) == 15) {
            return true;
        }
        if (get_cell(2, 0) != BLANK &&
            get_cell(2, 1) != BLANK &&
            get_cell(2, 2) != BLANK &&
            get_cell(2, 0) + get_cell(2, 1) + get_cell(2, 2) == 15) {
            return true;
        }
        if (get_cell(0, 0) != BLANK &&
            get_cell(1, 0) != BLANK &&
            get_cell(2, 0) != BLANK &&
            get_cell(0, 0) + get_cell(1, 0) + get_cell(2, 0) == 15) {
            return true;
        }
        if (get_cell(0, 1) != BLANK &&
            get_cell(1, 1) != BLANK &&
            get_cell(2, 1) != BLANK &&
            get_cell(0, 1) + get_cell(1, 1) + get_cell(2, 1) == 15) {
            return true;
        }
        if (get_cell(0, 2) != BLANK &&
            get_cell(1, 2) != BLANK &&
            get_cell(2, 2) != BLANK &&
            get_cell(0, 2) + get_cell(1, 2) + get_cell(2, 2) == 15) {
            return true;
        }
        if (get_cell(0, 0) != BLANK &&
            get_cell(1, 1) != BLANK &&
            get_cell(2, 2) != BLANK &&
            get_cell(0, 0) + get_cell(1, 1) + get_cell(2, 2) == 15) {
            return true;
        }
        if (get_cell(0, 2) != BLANK &&
            get_cell(1, 1) != BLANK &&
            get_cell(2, 0) != BLANK &&
            get_cell(0, 2) + get_cell(1, 1) + get_cell(2, 0) == 15) {
            return true;
        }
        return false;
    }

    bool is_draw(const bgf::Player<int>& player) const override {
        if (n_moves == 9) {
            return true;
        }
        return false;
    }
};

class NumericalConsoleUI : public bgf::ConsoleUI<int> {
public:
    std::optional<bgf::Move<int>> get_human_move(const bgf::Player<int>& player) override {
        cout << player.get_name() << ", enter row , column and number :\n";
        int x, y, number;
        cin >> x >> y >> number;
        return bgf::Move<int>(x, y, number);
    }

    std::array<std::shared_ptr<bgf::Player<int>>, 2> setup_players() override {
            string name1 = prompt_player_name("player 1");
            string name2 = prompt_player_name("player 2");

            int choice1, choice2;

            cout << "Choose player 1 type:\n";
            cout << "1. Human\n";
            cout << "2. Random Computer\n";
            cin >> choice1;

            while (choice1 != 1 && choice1 != 2) {
                cout << "Invalid choice. Enter 1 or 2:\n";
                cin >> choice1;
            }

            cout << "Choose player 2 type:\n";
            cout << "1. Human\n";
            cout << "2. Random Computer\n";
            cin >> choice2;

            while (choice2 != 1 && choice2 != 2) {
                cout << "Invalid choice. Enter 1 or 2:\n";
                cin >> choice2;
            }

            std::shared_ptr<bgf::Player<int>> player1;
            std::shared_ptr<bgf::Player<int>> player2;

            if (choice1 == 2) {
                player1 = std::make_shared<bgf::RandomPlayer<int>>(name1, 1);
            }
            else {
                player1 = std::make_shared<bgf::Player<int>>(
                    name1, 1, bgf::PlayerType::HUMAN);
            }

            if (choice2 == 2) {
                player2 = std::make_shared<bgf::RandomPlayer<int>>(name2, 2);
            }
            else {
                player2 = std::make_shared<bgf::Player<int>>(
                    name2, 2, bgf::PlayerType::HUMAN);
            }

            return { player1, player2 };
        }
};

inline void play_numerical() {
    auto ui = std::make_shared<NumericalConsoleUI>();
    auto board = std::make_shared<NumericalBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<int> game(board, players, ui);
    game.run();
}
