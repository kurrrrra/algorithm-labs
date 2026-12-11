#pragma once

#include "GameLogic.h"

#include <string>

//Сохранение
//Происходит только перед решениями очередного года, после определения цены
bool saveGame(const GameState& state, const std::string& filename);

//Загрузка
//При ошибке текущее состояние не меняется
bool loadGame(GameState& state, const std::string& filename);
