#include<iostream>
#include <string>
#include "BoardGame_Framework.h"
using namespace std;
class NumericalBoard : public bgf::Board <int> {
private:
	static  constexpr  int BLANK = 0;//الخانه الفاضيه =0 اللي هي BLANK
public:
	NumericalBoard() :
		bgf::Board<int>(3, 3, BLANK) {};//طريقه تهيئه ال parent class
	bool update_board(const bgf::Move<int>& move)override {
		int x = move.get_x();//الصف
		int y = move.get_y();//العمود
		int number = move.get_symbol();//القيمه
		if (number < 1 || number>9) {
			return false;
		}
		if (!in_bounds(x, y)) //هل المكان في الحدود ولا 
		{
			return false;
		};
		if (get_cell(x, y)!=BLANK)// هل المكان فاضي ولا لو فاضي هيساوي صفر يعني هيساوي قيمه الخانه الفاضيه
		{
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
	bool is_win(const bgf::Player<int>& player)const override {
		if (get_cell(0, 0) != BLANK &&
			get_cell(0, 1) != BLANK &&
			get_cell(0, 2) != BLANK &&
			get_cell(0, 0) + get_cell(0, 1) + get_cell(0, 2) == 15) {
			return true;
		}
		if (get_cell(1, 0) !=BLANK&&
			get_cell(1, 1) !=BLANK&&
			get_cell(1, 2) !=BLANK&&
			get_cell(1, 0)+ get_cell(1, 1)+get_cell(1, 2) ==15)
			{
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
		}return false;
	}
	bool is_draw(const bgf::Player<int>& player)const override {
		if (n_moves == 9) { return true; }
		return false;
	}
	};
