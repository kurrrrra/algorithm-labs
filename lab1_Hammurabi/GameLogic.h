#pragma once

#include "GameRules.h"

//Отчет за ход
struct YearReport {
    int starved = 0;
    int arrived = 0;
    bool plague = false;

    //Сколько пшеницы было собрано
    int newWeat = 0; //Половина бушеля

    //Сколько пшеницы получили с акра
    int yieldPerAcre = 0;

    int ratsLoss = 0; //Половина бушеля
};

enum class YearResult {
    survived,
    starvationDefeat,
    populationExtinct
};

//Город
struct City {
    int population = rules::city::initialPopulation;
    int wheat = rules::city::initialWheat;
    int land = rules::city::initialLand;
};

//Текущее состояние игры
struct GameState {
    City city;
    YearReport report;
    
    //Текущий ход
    int year = 1;
    
    //Цена за землю
    int landPrice = 0; //Цена акра в половине бушеля | храню хдесь т.к. формируется в начале хода

    //Среднегодовой процент умерших от голода P
    double starvationSum = 0.0;
    
};

//Решения игрока за ход
struct PlayerDecision {
    //Количество акров земли, которые игрок хочет купить
    int acresToBuy = 0;
    //Количество акров земли, которые игрок хочет продать
    int acresToSell = 0;
    //Количество бушелей пшеницы, которые будут использованы в качестве еды
    int weatForFood = 0;
    //Количество акров земли, которые необходимо засеять пшеницей
    int acresToSow = 0;
};

enum class DecisionResult {
    success,
    invalidState,
    negativeValue,
    notEnoughLandToSell,
    notEnoughWheatToBuy,
    notEnoughWheatForFood,
    notEnoughLandToSow,
    notEnoughWorkers,
    notEnoughSeeds,
    storageOverflow
};

//Проверка и принятие решений игрока
DecisionResult applyDecision(GameState& state, const PlayerDecision& decision);

//Рейтинг игрунчика
enum class PlayerRating { bad, mid, good, excellent };

//Шоб в мейне чисто было
void play();

//Цена за акр
int getCurrentLandPrice();

//Собираем пшеницу
int collectWheat(City& city, int sownAcres);

//Счмтаем статы
rules::rating::Stats getRatingStats(const GameState& state, int completedYears);

//Считаем рейтинг игрока
PlayerRating calculateRating(const rules::rating::Stats& stats);

//Потери от крыс
int applyRatsLoss(City& city);

//Применяем голодание (звучит смешно)
int applyStarvation(City& city, int food);

//Проиграли ли мы по голоду?
bool isStarvationDefeat(int starved, int populationBefore);

//Новые жители
int addNewCitizens(City& city, int starved, int yieldPerAcre);

//Применяем чуму (звучит еще смешнее)
bool applyPlague(City& city);

//Следующий год
YearResult advanceYear(GameState& state, int food, int sownAcres);
