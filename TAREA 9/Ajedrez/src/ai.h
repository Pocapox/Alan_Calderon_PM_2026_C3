#ifndef CHESS_AI_H
#define CHESS_AI_H

#include "chess.h"
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

bool chess_ai_choose_move(const ChessBoardState *state, int depth, ChessMove *out_move);

#ifdef __cplusplus
}
#endif

#endif /* CHESS_AI_H */
