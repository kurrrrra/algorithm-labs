#pragma once

namespace rules {
    //Главные правила
    //Столько ходов длится игра
    constexpr int totalYears = 10;
    constexpr int halfBushelsPerBushel = 2;
    
    //Поражение: от голода умерло >45% населения
    constexpr double starvationLossThreshold = 0.45;

    //Город (стартовые значения)
    namespace city {
        constexpr int initialPopulation = 100;
        constexpr int initialWheat = 2800 * halfBushelsPerBushel; //Половина бушеля пшеницы
        constexpr int initialLand = 1000; //Акры
    }
    
    //Жители
    namespace citizen {
    constexpr int foodPerCitizen = 20 * halfBushelsPerBushel; //Еда на человека в половину бушеля пшеницы
    constexpr int maxLandPerCitizen = 10; //Акры
    }

    //Земля
    namespace land {

    constexpr int seedsPerAcre = 1;

    //Цена акра

    constexpr int minLandPrice = 17;
    constexpr int maxLandPrice = 26;

    //Пшеница с акра (целый бушель)
    //
    constexpr int minYieldPerAcre = 1;
    constexpr int maxYieldPerAcre = 6;
    }

    //Чума
    namespace plague {
    constexpr double plagueProbability = 0.15;
    constexpr int populationDivisor = 2;
    }

    //Новые жители
    namespace newCitizens {
    constexpr int minNewCitizens = 0;
    constexpr int maxNewCitizens = 50;
    }

    //Пшеница съеденная крысами
    namespace rats {
    constexpr double maxRatsWeatLoss = 0.07;
    }

    //Правила оценки игрока
    namespace rating {
    struct Stats {
        double starvationPercentage;
        double landPerCitizen;
    };

    constexpr Stats bad{0.33, 7.0};
    constexpr Stats mid{0.10, 9.0};
    constexpr Stats good{0.03, 10.0};
    }
}
