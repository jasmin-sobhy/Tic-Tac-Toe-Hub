#pragma once

#include "BoardGame_Framework.h"
#include "NumuricalBoard.h"
#include "NumericalConsoleUI.h"

void play_numerical() {

    auto ui = std::make_shared<NumericalConsoleUI>();

    auto board = std::make_shared<NumericalBoard>();

    auto players = ui->setup_players();

    bgf::GameEngine<int> game(board, players, ui);

    game.run();
}