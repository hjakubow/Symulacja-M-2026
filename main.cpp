#include "world_cup.hpp"
#include <algorithm>
#include <iomanip>
#include <iostream>
#include <map>
#include <random>
#include <string>
#include <utility>
#include <vector>

int main(int argc, char* argv[]) {
    std::string dataFolderPath = ".";
    int simulationCount = 1;
    std::random_device randomDevice;
    unsigned int randomSeed = randomDevice();

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--data" && i + 1 < argc) dataFolderPath = argv[++i];
        else if (arg == "--sims" && i + 1 < argc) simulationCount = std::stoi(argv[++i]);
        else if (arg == "--seed" && i + 1 < argc) randomSeed = static_cast<unsigned int>(std::stoul(argv[++i]));
    }

    std::vector<Team> teams = loadWorldCupTeams(dataFolderPath);
    if (teams.empty()) {
        std::cerr << "Nie wczytano druzyn z folderu: " << dataFolderPath << "\n";
        return 1;
    }

    std::vector<Match> scheduledMatches = loadScheduledMatches(dataFolderPath + "/matches_detailed.csv");
    std::mt19937 randomGenerator(randomSeed);

    if (simulationCount <= 1) {
        runTournamentSimulation(teams, scheduledMatches, randomGenerator, true);
    } else {
        std::map<std::string, int> titleCounts;
        for (int i = 0; i < simulationCount; ++i) {
            titleCounts[runTournamentSimulation(teams, scheduledMatches, randomGenerator, false)]++;
        }
        std::vector<std::pair<std::string, int>> ranking(titleCounts.begin(), titleCounts.end());
        std::sort(ranking.begin(), ranking.end(), [](const auto& a, const auto& b) { return a.second > b.second; });

        std::cout << "=== SYMULACJA MONTE CARLO (" << simulationCount << " turniejow) ===\n\n";
        for (size_t i = 0; i < ranking.size(); ++i) {
            double winPercentage = (100.0 * ranking[i].second) / static_cast<double>(simulationCount);
            std::cout << std::setw(2) << (i + 1) << ". " << std::left << std::setw(22) << ranking[i].first
                      << " Wygrane: " << std::setw(5) << ranking[i].second
                      << " (" << std::fixed << std::setprecision(2) << winPercentage << "%)\n";
        }
    }
    return 0;
}