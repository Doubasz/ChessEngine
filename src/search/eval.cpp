#include "search/eval.h"

#include <array>
#include <cstdint>

namespace chess {

namespace {

constexpr std::array<int, 7> PieceValues = {0, 100, 320, 330, 500, 900, 0};

// ---- Piece-square tables -------------------------------------------------------
//
//  From Tomasz Michniewski's "Simplified Evaluation Function". Written as white sees the board:
//  the first row is rank 8, the last row is rank 1. Black reads them upside down.

using Table = std::array<int, 64>;

constexpr Table PawnTable = {
     0,   0,   0,   0,   0,   0,   0,   0,
    50,  50,  50,  50,  50,  50,  50,  50,
    10,  10,  20,  30,  30,  20,  10,  10,
     5,   5,  10,  25,  25,  10,   5,   5,
     0,   0,   0,  20,  20,   0,   0,   0,
     5,  -5, -10,   0,   0, -10,  -5,   5,
     5,  10,  10, -20, -20,  10,  10,   5,
     0,   0,   0,   0,   0,   0,   0,   0,
};

constexpr Table KnightTable = {
   -50, -40, -30, -30, -30, -30, -40, -50,
   -40, -20,   0,   0,   0,   0, -20, -40,
   -30,   0,  10,  15,  15,  10,   0, -30,
   -30,   5,  15,  20,  20,  15,   5, -30,
   -30,   0,  15,  20,  20,  15,   0, -30,
   -30,   5,  10,  15,  15,  10,   5, -30,
   -40, -20,   0,   5,   5,   0, -20, -40,
   -50, -40, -30, -30, -30, -30, -40, -50,
};

constexpr Table BishopTable = {
   -20, -10, -10, -10, -10, -10, -10, -20,
   -10,   0,   0,   0,   0,   0,   0, -10,
   -10,   0,   5,  10,  10,   5,   0, -10,
   -10,   5,   5,  10,  10,   5,   5, -10,
   -10,   0,  10,  10,  10,  10,   0, -10,
   -10,  10,  10,  10,  10,  10,  10, -10,
   -10,   5,   0,   0,   0,   0,   5, -10,
   -20, -10, -10, -10, -10, -10, -10, -20,
};

constexpr Table RookTable = {
     0,   0,   0,   0,   0,   0,   0,   0,
     5,  10,  10,  10,  10,  10,  10,   5,
    -5,   0,   0,   0,   0,   0,   0,  -5,
    -5,   0,   0,   0,   0,   0,   0,  -5,
    -5,   0,   0,   0,   0,   0,   0,  -5,
    -5,   0,   0,   0,   0,   0,   0,  -5,
    -5,   0,   0,   0,   0,   0,   0,  -5,
     0,   0,   0,   5,   5,   0,   0,   0,
};

constexpr Table QueenTable = {
   -20, -10, -10,  -5,  -5, -10, -10, -20,
   -10,   0,   0,   0,   0,   0,   0, -10,
   -10,   0,   5,   5,   5,   5,   0, -10,
    -5,   0,   5,   5,   5,   5,   0,  -5,
     0,   0,   5,   5,   5,   5,   0,  -5,
   -10,   5,   5,   5,   5,   5,   0, -10,
   -10,   0,   5,   0,   0,   0,   0, -10,
   -20, -10, -10,  -5,  -5, -10, -10, -20,
};

//  Middlegame: stay castled behind the pawns
constexpr Table KingTable = {
   -30, -40, -40, -50, -50, -40, -40, -30,
   -30, -40, -40, -50, -50, -40, -40, -30,
   -30, -40, -40, -50, -50, -40, -40, -30,
   -30, -40, -40, -50, -50, -40, -40, -30,
   -20, -30, -30, -40, -40, -30, -30, -20,
   -10, -20, -20, -20, -20, -20, -20, -10,
    20,  20,   0,   0,   0,   0,  20,  20,
    20,  30,  10,   0,   0,  10,  30,  20,
};

//  Endgame: the king becomes a fighting piece and heads for the center
constexpr Table KingEndgameTable = {
   -50, -40, -30, -20, -20, -30, -40, -50,
   -30, -20, -10,   0,   0, -10, -20, -30,
   -30, -10,  20,  30,  30,  20, -10, -30,
   -30, -10,  30,  40,  40,  30, -10, -30,
   -30, -10,  30,  40,  40,  30, -10, -30,
   -30, -10,  20,  30,  30,  20, -10, -30,
   -30, -30,   0,   0,   0,   0, -30, -30,
   -50, -30, -30, -30, -30, -30, -30, -50,
};

constexpr std::array<const Table*, 7> Tables = {
    nullptr, &PawnTable, &KnightTable, &BishopTable, &RookTable, &QueenTable, &KingTable,
};

//  Index in a table for a piece of color c on s: white reads rank 8 first, black is mirrored
int tableIndex(Color c, Square s) {
    int rank = c == White ? 7 - rankOf(s) : rankOf(s);
    return rank * 8 + fileOf(s);
}


// ---- Mobility -------------------------------------------------------------------
//
//  Per square reached, more for the minor pieces: one more square matters more to a knight that
//  reaches 8 at most than to a queen that reaches 27. Counted from the average number of squares
//  each piece reaches in a game, so a piece on an ordinary square gets about 0 and the piece-square
//  tables keep their meaning.

constexpr std::array<int, 7> MobilityWeight = {0, 0, 4, 4, 2, 1, 0};
constexpr std::array<int, 7> AverageMobility = {0, 0, 4, 6, 6, 12, 0};

int pieceMobility(const Board& board, Square s, PieceType type) {
    return MobilityWeight[type] * (board.mobility(s) - AverageMobility[type]);
}

constexpr bool hasMobilityBonus(PieceType type) {
    return type == Knight || type == Bishop || type == Rook || type == Queen;
}


// ---- Pawn structure -------------------------------------------------------------

constexpr int DoubledPawnPenalty = 15;  // for each pawn more than one on a file
constexpr int IsolatedPawnPenalty = 15;

//  Indexed by how far the passed pawn has advanced, 1 on its starting rank, 6 one step from promotion
constexpr std::array<int, 8> PassedPawnBonus = {0, 10, 15, 25, 40, 65, 100, 0};

//  Where the pawns of each color are: bit r of pawns[c][f] is set if c has a pawn on file f, rank r.
//  Filled by the same pass over the board that counts the material.
struct PawnMap {
    std::array<std::array<uint8_t, 8>, 2> pawns{};

    void add(Color c, Square s) { pawns[c][fileOf(s)] |= uint8_t(1 << rankOf(s)); }

    //  The pawns of c on file f, 0 if f is off the board
    uint8_t onFile(Color c, int f) const { return f >= 0 && f < 8 ? pawns[c][f] : 0; }
};

int countBits(uint8_t bits) {
    int count = 0;
    for (; bits != 0; bits &= uint8_t(bits - 1)) count++;
    return count;
}

//  The ranks in front of a pawn of color c on rank r, as a mask of rank bits
uint8_t ranksInFront(Color c, int r) {
    return c == White ? uint8_t(0xFF << (r + 1)) : uint8_t((1 << r) - 1);
}

int pawnScore(const PawnMap& map, Color c) {
    int score = 0;

    for (int f = 0; f < 8; f++) {
        uint8_t own = map.onFile(c, f);
        if (own == 0) continue;

        int count = countBits(own);
        score -= DoubledPawnPenalty * (count - 1);

        bool isolated = map.onFile(c, f - 1) == 0 && map.onFile(c, f + 1) == 0;
        if (isolated) score -= IsolatedPawnPenalty * count;

        uint8_t enemies = map.onFile(~c, f - 1) | map.onFile(~c, f) | map.onFile(~c, f + 1);
        for (int r = 0; r < 8; r++) {
            if ((own & (1 << r)) == 0) continue;
            if ((enemies & ranksInFront(c, r)) != 0) continue;

            int advance = c == White ? r : 7 - r;
            score += PassedPawnBonus[advance];
        }
    }
    return score;
}

PawnMap pawnMapOf(const Board& board) {
    PawnMap map;
    for (int rank = 0; rank < 8; rank++) {
        for (int file = 0; file < 8; file++) {
            Square s = makeSquare(file, rank);
            Piece piece = board.pieceAt(s);
            if (typeOf(piece) == Pawn) map.add(colorOf(piece), s);
        }
    }
    return map;
}


// ---- Game phase -----------------------------------------------------------------

//  The queens, and the rooks and minor pieces next to them: what tells the middlegame from the endgame
struct Material {
    std::array<bool, 2> hasQueen{};
    std::array<int, 2> otherMaterial{};

    void add(Color c, PieceType type) {
        if (type == Queen) hasQueen[c] = true;
        else if (type != Pawn && type != King) otherMaterial[c] += PieceValues[type];
    }

    //  Endgame once each side has no queen, or a queen and at most one minor piece
    bool isEndgame() const {
        for (Color c : {White, Black}) {
            if (hasQueen[c] && otherMaterial[c] > PieceValues[Bishop]) return false;
        }
        return true;
    }
};

Material materialOf(const Board& board) {
    Material material;
    for (int rank = 0; rank < 8; rank++) {
        for (int file = 0; file < 8; file++) {
            Piece piece = board.pieceAt(makeSquare(file, rank));
            if (piece != NoPiece) material.add(colorOf(piece), typeOf(piece));
        }
    }
    return material;
}


// ---- King safety ----------------------------------------------------------------
//
//  Only before the endgame: once the queens and most pieces are gone the king is no longer in
//  danger, it becomes a fighting piece and the endgame king table sends it to the center.
//
//  Counting the enemy attacks on the squares around the king was tried too: it cost about a
//  fifth of the search speed and the engine played weaker than with the pawn shield alone.

//  For each of the three files around a king still on its first two ranks: the pawn right in
//  front of it shelters it best, one a step further still helps, no pawn opens a way in
constexpr int ShieldPawnBonus = 10;
constexpr int AdvancedShieldPawnBonus = 5;
constexpr int MissingShieldPawnPenalty = 15;

int kingSafetyScore(const Board& board, const PawnMap& pawns, const Material& material, Color c) {
    if (material.isEndgame()) return 0;

    Square king = board.kingSquare(c);
    int kingFile = fileOf(king), kingRank = rankOf(king);

    //  A king that has left its first two ranks has no pawns in front of it to shelter it
    int relativeRank = c == White ? kingRank : 7 - kingRank;
    if (relativeRank > 1) return 0;

    int forward = c == White ? 1 : -1;
    int nextRank = kingRank + forward;
    int rankAfter = nextRank + forward;

    int score = 0;
    for (int f = kingFile - 1; f <= kingFile + 1; f++) {
        if (f < 0 || f > 7) continue;
        uint8_t own = pawns.onFile(c, f);
        if (own & (1 << nextRank)) score += ShieldPawnBonus;
        else if (own & (1 << rankAfter)) score += AdvancedShieldPawnBonus;
        else score -= MissingShieldPawnPenalty;
    }
    return score;
}

}  // namespace


int pieceValue(PieceType type) {
    return PieceValues[type];
}

int pawnStructure(const Board& board, Color c) {
    return pawnScore(pawnMapOf(board), c);
}

int mobility(const Board& board, Color c) {
    int score = 0;
    for (int rank = 0; rank < 8; rank++) {
        for (int file = 0; file < 8; file++) {
            Square s = makeSquare(file, rank);
            Piece piece = board.pieceAt(s);
            if (piece != NoPiece && colorOf(piece) == c && hasMobilityBonus(typeOf(piece))) {
                score += pieceMobility(board, s, typeOf(piece));
            }
        }
    }
    return score;
}

int kingSafety(const Board& board, Color c) {
    return kingSafetyScore(board, pawnMapOf(board), materialOf(board), c);
}

int evaluate(const Board& board) {
    std::array<int, 2> score{};
    Material material;
    PawnMap pawns;

    for (int rank = 0; rank < 8; rank++) {
        for (int file = 0; file < 8; file++) {
            Square s = makeSquare(file, rank);
            Piece piece = board.pieceAt(s);
            if (piece == NoPiece || typeOf(piece) == King) continue;

            Color c = colorOf(piece);
            PieceType type = typeOf(piece);
            score[c] += PieceValues[type] + (*Tables[type])[tableIndex(c, s)];
            if (hasMobilityBonus(type)) score[c] += pieceMobility(board, s, type);

            material.add(c, type);
            if (type == Pawn) pawns.add(c, s);
        }
    }

    const Table& kingTable = material.isEndgame() ? KingEndgameTable : KingTable;
    for (Color c : {White, Black}) {
        score[c] += kingTable[tableIndex(c, board.kingSquare(c))];
        score[c] += pawnScore(pawns, c);
        score[c] += kingSafetyScore(board, pawns, material, c);
    }

    int whiteScore = score[White] - score[Black];
    return board.sideToMove() == White ? whiteScore : -whiteScore;
}

}  // namespace chess
