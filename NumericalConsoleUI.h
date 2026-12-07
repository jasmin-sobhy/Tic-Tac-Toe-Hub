#pragma once
#include <iostream>
#include <string>
#include "BoardGame_Framework.h"

using namespace std;
using namespace bgf;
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
		auto player1 = std::make_shared<bgf::Player<int>>(
			name1,
			1,
			bgf::PlayerType::HUMAN);
		auto player2 = std::make_shared<bgf::Player<int>>(
			name2,
			2,
			bgf::PlayerType::HUMAN);
		return { player1,player2 };
	}

};