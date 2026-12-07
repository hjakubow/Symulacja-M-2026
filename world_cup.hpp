#pragma once

#include <random>
#include <string>
#include <vector>

struct Team {
    std::string teamName;
    std::string groupName;
    double eloRating = 1600.0;
    double calculatedStrength = 75.0;
    std::vector<int> playerRatings;
};

struct Match {
    std::string homeTeamName;
    std::string awayTeamName;
    std::string groupName;
    int homeGoals = 0;
    int awayGoals = 0;
    bool decidedByPenalties = false;
};

struct GroupStanding {
    std::string teamName;
    std::string groupName;
    int points = 0;
    int goalsFor = 0;
    int goalsAgainst = 0;
    double teamStrength = 75.0;
};

std::vector<Team> loadWorldCupTeams(const std::string& dataFolderPath);
std::vector<Match> loadScheduledMatches(const std::string& matchesFilePath);
Match simulateSingleMatch(const Team& homeTeam, const Team& awayTeam, bool isKnockout, std::mt19937& randomGenerator);
std::string runTournamentSimulation(
    const std::vector<Team>& teams,
    const std::vector<Match>& scheduledMatches,
    std::mt19937& randomGenerator,
    bool printDetails
);