#include "SaveLoad.h"

#include <cmath>
#include <fstream>
#include <limits>

namespace {
bool isValidSave(const GameState& state) {
    if (state.year < 1 || state.year > rules::totalYears || state.city.population <= 0 || state.city.wheat < 0 || state.city.land < 0 || state.landPrice < rules::land::minLandPrice * rules::halfBushelsPerBushel || state.landPrice > rules::land::maxLandPrice * rules::halfBushelsPerBushel || state.landPrice % rules::halfBushelsPerBushel != 0 || !std::isfinite(state.starvationSum) || state.starvationSum < 0.0 || state.starvationSum > (state.year - 1) * rules::starvationLossThreshold + 1e-9) {
        return false;
    }
    const YearReport& report = state.report;
    return report.starved >= 0 && report.arrived >= rules::newCitizens::minNewCitizens && report.arrived <= rules::newCitizens::maxNewCitizens && report.newWeat >= 0 && report.yieldPerAcre >= (state.year == 1 ? 0 : rules::land::minYieldPerAcre) && report.yieldPerAcre <= rules::land::maxYieldPerAcre && report.ratsLoss >= 0;
}
}

bool saveGame(const GameState& state, const std::string& filename) {
    if (!isValidSave(state) || filename.empty()) { return false; }
    std::ofstream output(filename);
    if (!output) { return false; }
    output.precision(std::numeric_limits<double>::max_digits10); //limits (Для double)
    output << "HAMMURABI\n"
           << state.year << ' ' << state.landPrice << ' ' << state.starvationSum << '\n'
           << state.city.population << ' ' << state.city.wheat << ' ' << state.city.land << '\n'
           << state.report.starved << ' ' << state.report.arrived << ' '
           << state.report.plague << ' ' << state.report.newWeat << ' '
           << state.report.yieldPerAcre << ' ' << state.report.ratsLoss << '\n';
    output.close();
    return !output.fail();
}

bool loadGame(GameState& state, const std::string& filename) {
    std::ifstream input(filename);
    GameState loaded;
    std::string signature;
    int plague = 0;
    if (!(input >> signature) || signature != "HAMMURABI" ||
        !(input >> loaded.year >> loaded.landPrice >> loaded.starvationSum
                >> loaded.city.population >> loaded.city.wheat >> loaded.city.land
                >> loaded.report.starved >> loaded.report.arrived >> plague
                >> loaded.report.newWeat >> loaded.report.yieldPerAcre >> loaded.report.ratsLoss) ||
        (plague != 0 && plague != 1)) 
        { return false; }
    loaded.report.plague = plague != 0;
    input >> std::ws;
    if (!input.eof() || input.bad() || !isValidSave(loaded)) { return false; }
    state = loaded;
    return true;
}
