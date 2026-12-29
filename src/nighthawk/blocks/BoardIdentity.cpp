#include "nighthawk/blocks/BoardIdentity_block.h"
#include "Board.h"

bool nighthawk::BoardIdentity::Init(const Inputs&, const Outputs& out)
{
	nighthawk::Board::ReadUid(out.board.uid);
	return true;
}

void nighthawk::BoardIdentity::Run(const Inputs&, const Outputs&)
{

}
