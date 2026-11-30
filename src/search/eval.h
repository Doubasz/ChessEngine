#pragma once

#include "core/board.h"

namespace chess {

//  Material values in centipawns (a pawn is 100). The king has no material value, it is never captured.
int pieceValue(PieceType type);

//  Static evaluation of the position in centipawns, from the side to move's point of view:
//  positive means the side to move is better. Material plus a bonus or malus for where each
//  piece stands (piece-square tables), the king switches to its endgame table once the queens
//  or most of the pieces are gone. Then the pawn structure, the mobility and the king safety of
//  each side, see pawnStructure, mobility and kingSafety.
int evaluate(const Board& board);

//  The bonuses and penalties of c's pawns, in centipawns, part of evaluate:
//  - doubled pawns: each pawn more than one on a file is a penalty, they block each other
//  - isolated pawns: no pawn of the same color on the neighbor files to defend it, a penalty
//  - passed pawns: no enemy pawn in front of it on its file or the neighbor files to stop it,
//    a bonus that grows as it gets closer to promotion
int pawnStructure(const Board& board, Color c);

//  The mobility bonus of c's knights, bishops, rooks and queens, in centipawns, part of evaluate.
//  A piece that reaches many squares (Board::mobility) is more useful than a boxed-in one: each
//  piece gets a bonus or a penalty for each square above or below what it reaches on average.
int mobility(const Board& board, Color c);

//  How safe c's king is behind its pawn shield, in centipawns, part of evaluate. 0 in the endgame,
//  where the king becomes an active piece, and for a king that has left its first two ranks.
//  Otherwise, for each of the three files around the king: a bonus for a pawn right in front of
//  it, a smaller one for a pawn a step further, a penalty for no pawn there.
int kingSafety(const Board& board, Color c);

}  // namespace chess
