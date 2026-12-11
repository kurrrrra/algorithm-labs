#pragma once

#include "GameLogic.h"

enum class StartAction {newGame = 1, loadGame, exit};
enum class TurnAction {continueGame = 1, saveAndExit, exit};

StartAction readStartAction(bool hasSave);
TurnAction readTurnAction();
void showSaveResult(bool success);
void showLoadError();

void showWelcome();
//Ввод еды в бушелях, результат в половинах бушеля.
bool readDecision(PlayerDecision& decision, const GameState& state);
void showDecisionError(DecisionResult result, const GameState& state, const PlayerDecision& decision);
void showYearReport(const GameState& state);
void showDefeat(YearResult result);
void showFinalRating(PlayerRating rating);
