#include "ConsoleUI.h"

#include <iostream>
#include <limits>
#include <sstream>
#include <string>

namespace {
bool readNumber(const char* prompt, int& value, int maximum, int minimum = 0) {
    std::string line;
    while (true) {
        std::cout << prompt;
        
        //Получили строку?
        if (!std::getline(std::cin, line)) {
            if (std::cin.eof()) {
                std::cout << "\nВвод завершён. Выход из игры.\n";
            } else {
                std::cerr << "\nОшибка чтения ввода. Игра будет закрыта.\n";
            }
            return false;
        }

        std::istringstream input(line); //sstream
        int number;
        char extra;
        //!("12ab" || (1 2))
        if ((input >> number) && !(input >> extra) && number >= minimum && number <= maximum) {
            value = number;
            return true;
        }
        std::cout << "Мой повелитель, соизволь дать мне распоряжение целым числом от "<< minimum <<" до "<< maximum << ".\n";
    }
}
}

StartAction readStartAction(bool hasSave) {
    int choice;
    if (hasSave) {
        if (!readNumber("\n1. Новая игра\n2. Загрузить игру\n3. Выход\nВаш выбор: ", choice, 3, 1)) {
            return StartAction::exit;
        }
        return static_cast<StartAction>(choice);
    }

    if (!readNumber("\n1. Новая игра\n2. Выход\nВаш выбор: ", choice, 2, 1)) {
        return StartAction::exit;
    }
    return choice == 1 ? StartAction::newGame : StartAction::exit;
}

TurnAction readTurnAction() {
    int choice;
    if (!readNumber("\n1. Продолжить\n2. Сохранить и выйти\n3. Выход без сохранения\nВаш выбор: ", choice, 3, 1)) {
        return TurnAction::exit;
    }
    return static_cast<TurnAction>(choice);
}

void showSaveResult(bool success) {
    std::cout << (success ? "Игра сохранена в hammurabi.save.\n" : "Не удалось сохранить игру. Игра остается открытой.\n");
}

void showLoadError() {
    std::cout << "Не удалось загрузить hammurabi.save: файл отсутствует или повреждён.\n";
}

void showWelcome() {
    std::cout << "Приветствую вас, великий Хаммурапи!\nВам предстоит управлять городом " << rules::totalYears << " лет.\n";
}

void showYearReport(const GameState& state) {
    const YearReport& report = state.report;
    std::cout << "\nМой повелитель, соизволь поведать тебе"
            << "\n\tсейчас проходит " << state.year << " год твоего высочайшего правления;";

    if (state.year > 1) {
        if (report.starved > 0) { std::cout << "\n\t" << report.starved << " человек умерли с голоду;";}
        if (report.arrived > 0) {std::cout << "\n\t" << report.arrived << " человек прибыли в наш великий город;";}
        if (report.plague) {std::cout << "\n\tЧума уничтожила половину населения;";}
    }

    std::cout << "\n\tНаселение города сейчас составляет " << state.city.population << " человек;";
    if (state.year > 1) {
        std::cout << "\n\tМы собрали " << static_cast<double>(report.newWeat) / rules::halfBushelsPerBushel << " бушелей пшеницы, по " << report.yieldPerAcre << " бушеля с акра;"
                << "\n\tКрысы истребили " << static_cast<double>(report.ratsLoss) / rules::halfBushelsPerBushel << " бушелей пшеницы, оставив " << static_cast<double>(state.city.wheat) / rules::halfBushelsPerBushel << " бушеля в амбарах;";
    } else { std::cout << "\n\tВ наших амбарах сейчас находится " << static_cast<double>(state.city.wheat) / rules::halfBushelsPerBushel << " бушелей пшеницы;"; }

    std::cout << "\n\tГород сейчас занимает " << state.city.land << " акров;" 
    << "\n\t1 акр земли стоит сейчас " << static_cast<double>(state.landPrice) / rules::halfBushelsPerBushel << " бушель.\n";
}

bool readDecision(PlayerDecision& decision, const GameState& state) {
    std::cout << "\nЧто пожелаешь, повелитель?\n";
    PlayerDecision input;
    const int maximum = std::numeric_limits<int>::max(); //верхняя граница

    auto readChecked = [&](const char* prompt, int& field, int scale = 1) {
        while (true) {
            int value;
            if (!readNumber(prompt, value, maximum / scale)) {
                return false;
            }
            field = value * scale;

            //Новая копия города для проверок
            GameState trial = state;
            const DecisionResult result = applyDecision(trial, input);

            if (result == DecisionResult::success || result == DecisionResult::storageOverflow) {
                return true;
            }
            showDecisionError(result, state, input);
            if (result == DecisionResult::invalidState) {
                return false;
            }
        }
    };

    if (!readChecked("Сколько акров земли повелеваешь купить? ", input.acresToBuy) ||
        !readChecked("Сколько акров земли повелеваешь продать? ", input.acresToSell) ||
        !readChecked("Сколько бушелей пшеницы повелеваешь съесть? ", input.weatForFood, rules::halfBushelsPerBushel) ||
        !readChecked("Сколько акров земли повелеваешь засеять? ", input.acresToSow)) 
        { return false; }

    decision = input;
    return true;
}

void showDecisionError(DecisionResult result, const GameState& state, const PlayerDecision& decision) {
    switch (result) {
    case DecisionResult::success: return;
    case DecisionResult::invalidState:
        std::cout << "\nПовелитель, если ты это видишь, то состояние города не позволяет выполнить распоряжения!";
        break;
    case DecisionResult::negativeValue:
        std::cout << "\nО, повелитель, мы не можем исполнить распоряжения с отрицательными количествами!";
        break;
    case DecisionResult::notEnoughLandToSell:
        std::cout << "\nО, повелитель, пощади нас! После покупки у нас только " << 1LL * state.city.land + decision.acresToBuy << " акров земли для продажи!";
        break;
    case DecisionResult::notEnoughWheatToBuy:
        std::cout << "\nО, повелитель, пощади нас! У нас только " << static_cast<double>(state.city.wheat) / rules::halfBushelsPerBushel << " бушелей пшеницы для покупки земли!";
        break;
    case DecisionResult::notEnoughWheatForFood: {
        const long long wheat = state.city.wheat - 1LL * decision.acresToBuy * state.landPrice + 1LL * decision.acresToSell * state.landPrice;
        std::cout << "\nО, повелитель, пощади нас! После сделок с землёй у нас только " << static_cast<double>(wheat) / rules::halfBushelsPerBushel << " бушелей пшеницы для еды!";
        break;
    }
    case DecisionResult::notEnoughLandToSow:
        std::cout << "\nО, повелитель, пощади нас! После сделок у нас только " << 1LL * state.city.land + decision.acresToBuy - decision.acresToSell << " акров земли для посева!";
        break;
    case DecisionResult::notEnoughWorkers:
        std::cout << "\nО, повелитель, пощади нас! У нас только " << state.city.population << " жителей. Они могут обработать не более " << 1LL * state.city.population * rules::citizen::maxLandPerCitizen << " акров земли!";
        break;
    case DecisionResult::notEnoughSeeds: {
        const long long wheat = state.city.wheat - 1LL * decision.acresToBuy * state.landPrice + 1LL * decision.acresToSell * state.landPrice - decision.weatForFood;
        std::cout << "\nО, повелитель, пощади нас! После сделок и выделения еды у нас только " << static_cast<double>(wheat) / rules::halfBushelsPerBushel << " бушелей пшеницы на семена!";
        break;
    }
    case DecisionResult::storageOverflow:
        std::cout << "\nО, повелитель, пощади нас! Такие огромные запасы и владения не вместятся в наши учётные книги!";
        break;
    }
    std::cout << "\nМой повелитель, прошу вас, измените ваше решение!\n";
}


void showDefeat(YearResult result) {
    switch (result) {
    case YearResult::starvationDefeat:
        std::cout << "\nИз-за вашей чрезмерной некомпетентности в управлении, народ устроил бунт. Ваше неумелое правление завершилось на эшафоте.\n";
        break;

    case YearResult::populationExtinct:
        std::cout << "\nИз-за вашей чрезмерной некомпетентности в управлении, в вашем городе не осталось ни одного жителя. Отныне вы правите только тишиной и пустыми амбарами.\nВаше неумелое правление войдёт в историю как урок бесславного конца.\n";
        break;

    case YearResult::survived:
        break;
    }
}

void showFinalRating(PlayerRating rating) {
    switch (rating) {
    case PlayerRating::bad: std::cout << "Из-за вашей некомпетентности в управлении, народ устроил бунт, и изгнал вас их города. Теперь вы вынуждены влачить жалкое существование в изгнании."; break;
    case PlayerRating::mid: std::cout << "Вы правили железной рукой, подобно Нерону и Ивану Грозному. Народ вздохнул с облегчением, и никто больше не желает видеть вас правителем."; break;
    case PlayerRating::good: std::cout << "Вы справились вполне неплохо, у вас, конечно, есть недоброжелатели, но многие хотели бы увидеть вас во главе города снова."; break;
    case PlayerRating::excellent: std::cout << "Фантастика! Карл Великий, Дизраэли и Джефферсон вместе не справились бы лучше."; break;
    }
    std::cout << '\n';
}
