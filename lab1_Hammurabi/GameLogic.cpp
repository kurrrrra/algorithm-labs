#include "GameLogic.h"
#include "ConsoleUI.h"
#include "SaveLoad.h"

#include <algorithm>
#include <filesystem>
#include <limits>
#include <random>

namespace {
std::mt19937 generator{std::random_device{}()};

DecisionResult buyLand(long long& wheat, long long& land, int acres, int price) {\
    //Количество акров земли, которые он хочет купить

    const long long cost = 1LL * acres * price;
    if (cost > wheat) {
        return DecisionResult::notEnoughWheatToBuy;
    }
    wheat -= cost;
    land += acres;
    return DecisionResult::success;
}

DecisionResult sellLand(long long& wheat, long long& land, int acres, int price) {
    //Количество акров земли, которые он хочет продать

    if (acres > land) {
        return DecisionResult::notEnoughLandToSell;
    }
    land -= acres;
    wheat += 1LL * acres * price;
    return DecisionResult::success;
}

DecisionResult weatForFood(long long& wheat, int food) {
    //Количество бушелей пшеницы, которые будут использованы в качестве еды

    if (food > wheat) {
        return DecisionResult::notEnoughWheatForFood;
    }
    wheat -= food;
    return DecisionResult::success;
}

DecisionResult sowLand(long long& wheat, long long land, int population, int acres) {
    //Количество акров земли, которые необходимо засеять пшеницей
    
    if (acres > land) {
        return DecisionResult::notEnoughLandToSow;
    }
    if (acres > 1LL * population * rules::citizen::maxLandPerCitizen) {
        return DecisionResult::notEnoughWorkers;
    }
    const long long seeds = 1LL * acres * rules::land::seedsPerAcre;
    if (seeds > wheat) {
        return DecisionResult::notEnoughSeeds;
    }
    wheat -= seeds;
    return DecisionResult::success;
}
}

void play() {
    GameState state;
    showWelcome();
    const std::string saveFilename = "hammurabi.save";
    
    //Менюшка
    while (true) {
        std::error_code error;
        const bool hasSave = std::filesystem::is_regular_file(saveFilename, error);
        const StartAction action = readStartAction(hasSave);
        if (action == StartAction::exit) {
            return;
        }
        if (action == StartAction::newGame) {
            state.landPrice = getCurrentLandPrice();
            break;
        }
        if (loadGame(state, saveFilename)) {
            break;
        }
        showLoadError();
    }

    //Игровой цикл
    while (state.year <= rules::totalYears) {
        showYearReport(state);
        while (true) {
            const TurnAction action = readTurnAction();
            if (action == TurnAction::exit) {
                return;
            }
            if (action == TurnAction::continueGame) {
                break;
            }
            const bool saved = saveGame(state, saveFilename);
            showSaveResult(saved);
            if (saved) {
                return;
            }
        }

        PlayerDecision decision;
        while (true) {
            if (!readDecision(decision, state)) {
                return; //Конец ввода
            }
            const DecisionResult result = applyDecision(state, decision);
            if (result == DecisionResult::success) {
                break;
            }
            showDecisionError(result, state, decision);
        }

        const YearResult result = advanceYear(state, decision.weatForFood, decision.acresToSow);
        if (result != YearResult::survived) {
            showDefeat(result);
            return;
        }
        ++state.year;
        if (state.year <= rules::totalYears) {
            state.landPrice = getCurrentLandPrice();
        }
    }

    const auto stats = getRatingStats(state, rules::totalYears);
    showFinalRating(calculateRating(stats));
}

DecisionResult applyDecision(GameState& state, const PlayerDecision& decision) {
    //Проверки
    if (state.city.population <= 0 || state.city.land < 0 || state.city.wheat < 0 || state.landPrice <= 0 || state.year < 1 || state.year > rules::totalYears) {
        return DecisionResult::invalidState;
    }
    if (decision.acresToBuy < 0 || decision.acresToSell < 0 || decision.weatForFood < 0 || decision.acresToSow < 0) {
        return DecisionResult::negativeValue;
    }

    //проверяем не на городе
    long long wheat = state.city.wheat;
    long long land = state.city.land;
    DecisionResult result = buyLand(wheat, land, decision.acresToBuy, state.landPrice);
    if (result != DecisionResult::success) {
        return result;
    }
    result = sellLand(wheat, land, decision.acresToSell, state.landPrice);
    if (result != DecisionResult::success) {
        return result;
    }
    result = weatForFood(wheat, decision.weatForFood);
    if (result != DecisionResult::success) {
        return result;
    }
    result = sowLand(wheat, land, state.city.population, decision.acresToSow);
    if (result != DecisionResult::success) {
        return result;
    }

    //Проверки на переполнение
    const long long maxHarvest = 1LL * decision.acresToSow * rules::land::maxYieldPerAcre * rules::halfBushelsPerBushel;
    const int limit = std::numeric_limits<int>::max();
    if (land > limit || wheat + maxHarvest > limit || state.city.population > limit - rules::newCitizens::maxNewCitizens) {
        return DecisionResult::storageOverflow;
    }

    //Применяем решения
    state.city.land = static_cast<int>(land);
    state.city.wheat = static_cast<int>(wheat);
    return DecisionResult::success;
}

int getCurrentLandPrice() {
    //Цена акра определяется случайно в начале каждого раунда из диапазона от 17 до 26

    std::uniform_int_distribution<int> distribution(rules::land::minLandPrice, rules::land::maxLandPrice);
    return distribution(generator) * rules::halfBushelsPerBushel;
}

int collectWheat(City& city, int acresInUse) {
    //Количество пшеницы, собранного с акра определяется случайно из диапазона от 1 до 6

    std::uniform_int_distribution<int> distribution(rules::land::minYieldPerAcre, rules::land::maxYieldPerAcre);
    const int yieldPerAcre = distribution(generator);
    city.wheat += acresInUse * yieldPerAcre * rules::halfBushelsPerBushel;
    return yieldPerAcre;
}

rules::rating::Stats getRatingStats(const GameState& state, int completedYears) {
    return {
        completedYears > 0 ? state.starvationSum / completedYears : 0.0,
        state.city.population > 0 ? static_cast<double>(state.city.land) / state.city.population : 0.0
    };
}

PlayerRating calculateRating(const rules::rating::Stats& stats) {
    if (stats.starvationPercentage > rules::rating::bad.starvationPercentage && stats.landPerCitizen < rules::rating::bad.landPerCitizen)
        return PlayerRating::bad;
    if (stats.starvationPercentage > rules::rating::mid.starvationPercentage && stats.landPerCitizen < rules::rating::mid.landPerCitizen)
        return PlayerRating::mid;
    if (stats.starvationPercentage > rules::rating::good.starvationPercentage && stats.landPerCitizen < rules::rating::good.landPerCitizen)
        return PlayerRating::good;
    return PlayerRating::excellent;
}

int applyRatsLoss(City& city) {
    //Крысы съедают случайное количество пшеницы из диапазона от 0 до 0.07*имеющееся количество бушелей с учетом сборов

    const int maxLoss = static_cast<int>(city.wheat * rules::rats::maxRatsWeatLoss);
    const int loss = std::uniform_int_distribution<int>(0, maxLoss)(generator);
    city.wheat -= loss;
    return loss;
}

int applyStarvation(City& city, int food) {
    //Каждый житель потребляет 20 бушелей пшеницы в раунд, те, кому не хватает еды, умирают от голода

    const int fed = std::min(city.population, food / rules::citizen::foodPerCitizen);
    const int starved = city.population - fed;
    city.population = fed;
    return starved;
}

bool isStarvationDefeat(int starved, int populationBefore) {
    //Если за раунд умерли от голода более 45% населения, игрок сразу же проигрывает

    return populationBefore <= 0 || static_cast<double>(starved) / populationBefore > rules::starvationLossThreshold;
}

int addNewCitizens(City& city, int starved, int yieldPerAcre) {
    //Количество вновь прибывших определяется по формуле: умерших_от_голода /2 + (5 – сбор_с_акра) * бушелей_пшеницы / 600 + 1

    const long long migration = starved / 2 + (5LL - yieldPerAcre) * city.wheat / (600 * rules::halfBushelsPerBushel) + 1;  //переводим в целые бушели по формуле + ???я так понимаю, чем больше тебе повезло с урожаем в этом году, тем меньше тебе повезет с новыми жителями???
    const int arrived = static_cast<int>(std::clamp(migration,
        static_cast<long long>(rules::newCitizens::minNewCitizens),
        static_cast<long long>(rules::newCitizens::maxNewCitizens)));
    city.population += arrived;
    return arrived;
}

bool applyPlague(City& city) {
    //Чума возникает с вероятностью 15%, если это происходит, то население уменьшается наполовину с округлением вниз

    const bool plague = std::bernoulli_distribution(rules::plague::plagueProbability)(generator);
    if (plague) {
        city.population /= rules::plague::populationDivisor;
    }
    return plague;
}

YearResult advanceYear(GameState& state, int food, int acresInUse) {
    state.report = {}; //Сбрасываем прошлые итоги года
    YearReport& report = state.report;

    const int populationBefore = state.city.population;
    if (populationBefore <= 0) {
        return YearResult::populationExtinct;
    }

    const int wheatBefore = state.city.wheat;
    report.yieldPerAcre = collectWheat(state.city, acresInUse); 
    report.newWeat = state.city.wheat - wheatBefore;
    report.ratsLoss = applyRatsLoss(state.city);
    report.starved = applyStarvation(state.city, food);
    state.starvationSum += static_cast<double>(report.starved) / populationBefore; //Без целочисленного деления

    if (isStarvationDefeat(report.starved, populationBefore)) {return YearResult::starvationDefeat;}

    report.arrived = addNewCitizens(state.city, report.starved, report.yieldPerAcre);
    report.plague = applyPlague(state.city);

    if (state.city.population <= 0) { return YearResult::populationExtinct;} //Ну вдруг чума

    return YearResult::survived; //Все норм, все круто
}

