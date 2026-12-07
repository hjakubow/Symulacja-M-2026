#include "world_cup.hpp"
#include <algorithm>
#include <cctype>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <queue>
#include <set>
#include <sstream>

namespace {

std::string cleanText(const std::string& text) {
    size_t start = text.find_first_not_of(" \t\r\n\"");
    if (start == std::string::npos) return "";
    size_t end = text.find_last_not_of(" \t\r\n\"");
    return text.substr(start, end - start + 1);
}

std::string toLowerText(const std::string& text) {
    std::string result = cleanText(text);
    for (char& ch : result) {
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }
    return result;
}

std::string normalizeGroupName(const std::string& rawGroup) {
    std::string cleaned = cleanText(rawGroup);
    if (cleaned.rfind("Group ", 0) == 0 && cleaned.size() > 6) {
        return cleaned.substr(6);
    }
    return cleaned;
}

std::vector<std::string> splitCsvLine(const std::string& line, char delimiter) {
    std::vector<std::string> cells;
    std::string currentCell;
    bool insideQuotes = false;
    for (char ch : line) {
        if (ch == '"') {
            insideQuotes = !insideQuotes;
        } else if (ch == delimiter && !insideQuotes) {
            cells.push_back(cleanText(currentCell));
            currentCell.clear();
        } else {
            currentCell += ch;
        }
    }
    cells.push_back(cleanText(currentCell));
    return cells;
}

int findColumnIndex(const std::vector<std::string>& headers, const std::vector<std::string>& candidates) {
    for (size_t i = 0; i < headers.size(); ++i) {
        std::string header = toLowerText(headers[i]);
        for (const std::string& candidate : candidates) {
            if (header == candidate) return static_cast<int>(i);
        }
    }
    return -1;
}

std::map<std::string, int> loadPlayerRatings(const std::string& overallFilePath) {
    std::map<std::string, int> ratingsMap;
    std::ifstream file(overallFilePath);
    std::string line;
    if (!file.is_open() || !std::getline(file, line)) return ratingsMap;

    char delimiter = (std::count(line.begin(), line.end(), ';') > std::count(line.begin(), line.end(), ',')) ? ';' : ',';
    std::vector<std::string> headers = splitCsvLine(line, delimiter);
    int shortNameCol = findColumnIndex(headers, {"short_name", "name", "player_name", "player"});
    int longNameCol = findColumnIndex(headers, {"long_name", "full_name"});
    int ratingCol = findColumnIndex(headers, {"overall", "ova", "rating", "overall_rating"});
    if (ratingCol == -1) return ratingsMap;

    while (std::getline(file, line)) {
        std::vector<std::string> row = splitCsvLine(line, delimiter);
        if (ratingCol >= static_cast<int>(row.size())) continue;
        try {
            int rating = std::stoi(row[ratingCol]);
            if (shortNameCol != -1 && shortNameCol < static_cast<int>(row.size())) {
                ratingsMap[toLowerText(row[shortNameCol])] = rating;
            }
            if (longNameCol != -1 && longNameCol < static_cast<int>(row.size())) {
                ratingsMap[toLowerText(row[longNameCol])] = rating;
            }
        } catch (...) {
        }
    }
    return ratingsMap;
}

bool compareGroupStandings(const GroupStanding& a, const GroupStanding& b) {
    if (a.points != b.points) return a.points > b.points;
    int goalDiffA = a.goalsFor - a.goalsAgainst;
    int goalDiffB = b.goalsFor - b.goalsAgainst;
    if (goalDiffA != goalDiffB) return goalDiffA > goalDiffB;
    if (a.goalsFor != b.goalsFor) return a.goalsFor > b.goalsFor;
    return a.teamStrength > b.teamStrength;
}

}

std::vector<Team> loadWorldCupTeams(const std::string& dataFolderPath) {
    std::vector<Team> teams;
    std::map<std::string, size_t> teamIndexByName;
    std::ifstream teamsFile(dataFolderPath + "/teams.csv");
    std::string line;
    if (!teamsFile.is_open() || !std::getline(teamsFile, line)) return teams;

    char teamsDelimiter = (std::count(line.begin(), line.end(), ';') > std::count(line.begin(), line.end(), ',')) ? ';' : ',';
    std::vector<std::string> teamHeaders = splitCsvLine(line, teamsDelimiter);
    int nameCol = findColumnIndex(teamHeaders, {"team_name", "name", "team", "country"});
    int groupCol = findColumnIndex(teamHeaders, {"group", "group_name", "wc_group", "tournament_group", "world_cup_group", "pool"});
    int eloCol = findColumnIndex(teamHeaders, {"elo_rating", "elo", "rating", "points"});

    while (std::getline(teamsFile, line)) {
        std::vector<std::string> row = splitCsvLine(line, teamsDelimiter);
        if (nameCol == -1 || nameCol >= static_cast<int>(row.size()) || row[nameCol].empty()) continue;

        Team team;
        team.teamName = row[nameCol];
        team.groupName = (groupCol != -1 && groupCol < static_cast<int>(row.size())) ? normalizeGroupName(row[groupCol]) : "";
        if (eloCol != -1 && eloCol < static_cast<int>(row.size())) {
            try {
                team.eloRating = std::stod(row[eloCol]);
            } catch (...) {
            }
        }
        teamIndexByName[toLowerText(team.teamName)] = teams.size();
        teams.push_back(team);
    }

    std::map<std::string, int> playerRatingsMap = loadPlayerRatings(dataFolderPath + "/overall.csv");
    std::ifstream squadsFile(dataFolderPath + "/squads_and_players.csv");
    if (squadsFile.is_open() && std::getline(squadsFile, line)) {
        char squadsDelimiter = (std::count(line.begin(), line.end(), ';') > std::count(line.begin(), line.end(), ',')) ? ';' : ',';
        std::vector<std::string> squadHeaders = splitCsvLine(line, squadsDelimiter);
        int squadTeamCol = findColumnIndex(squadHeaders, {"team_name", "team", "country", "squad"});
        int playerCol = findColumnIndex(squadHeaders, {"player_name", "name", "player", "full_name"});

        while (std::getline(squadsFile, line)) {
            std::vector<std::string> row = splitCsvLine(line, squadsDelimiter);
            if (squadTeamCol == -1 || playerCol == -1 ||
                squadTeamCol >= static_cast<int>(row.size()) || playerCol >= static_cast<int>(row.size())) {
                continue;
            }
            std::string lowerTeam = toLowerText(row[squadTeamCol]);
            std::string lowerPlayer = toLowerText(row[playerCol]);
            if (teamIndexByName.count(lowerTeam)) {
                int rating = playerRatingsMap.count(lowerPlayer) ? playerRatingsMap[lowerPlayer] : 74;
                teams[teamIndexByName[lowerTeam]].playerRatings.push_back(rating);
            }
        }
    }

    for (Team& team : teams) {
        if (team.playerRatings.empty()) {
            team.calculatedStrength = std::max(60.0, std::min(92.0, 50.0 + (team.eloRating - 1200.0) / 25.0));
        } else {
            std::sort(team.playerRatings.rbegin(), team.playerRatings.rend());
            size_t topPlayersCount = std::min<size_t>(16, team.playerRatings.size());
            double ratingSum = 0.0;
            for (size_t i = 0; i < topPlayersCount; ++i) {
                ratingSum += team.playerRatings[i];
            }
            team.calculatedStrength = (ratingSum / static_cast<double>(topPlayersCount)) + (team.eloRating - 1600.0) / 100.0;
        }
    }
    return teams;
}

std::vector<Match> loadScheduledMatches(const std::string& matchesFilePath) {
    std::vector<Match> matches;
    std::ifstream file(matchesFilePath);
    std::string line;
    if (!file.is_open() || !std::getline(file, line)) return matches;

    char delimiter = (std::count(line.begin(), line.end(), ';') > std::count(line.begin(), line.end(), ',')) ? ';' : ',';
    std::vector<std::string> headers = splitCsvLine(line, delimiter);
    int homeCol = findColumnIndex(headers, {"home_team", "team1", "home", "home_team_name"});
    int awayCol = findColumnIndex(headers, {"away_team", "team2", "away", "away_team_name"});
    int groupCol = findColumnIndex(headers, {"group", "group_name", "wc_group", "tournament_group"});
    if (homeCol == -1 || awayCol == -1) return matches;

    while (std::getline(file, line)) {
        std::vector<std::string> row = splitCsvLine(line, delimiter);
        if (homeCol >= static_cast<int>(row.size()) || awayCol >= static_cast<int>(row.size())) continue;
        std::string groupName = (groupCol != -1 && groupCol < static_cast<int>(row.size())) ? normalizeGroupName(row[groupCol]) : "";
        matches.push_back({row[homeCol], row[awayCol], groupName, 0, 0, false});
    }
    return matches;
}

Match simulateSingleMatch(const Team& homeTeam, const Team& awayTeam, bool isKnockout, std::mt19937& randomGenerator) {
    double strengthDiff = (homeTeam.calculatedStrength - awayTeam.calculatedStrength) / 10.0;
    double expectedHomeGoals = std::max(0.25, 1.35 + strengthDiff * 0.48);
    double expectedAwayGoals = std::max(0.25, 1.35 - strengthDiff * 0.48);

    std::poisson_distribution<int> homeGoalDist(expectedHomeGoals);
    std::poisson_distribution<int> awayGoalDist(expectedAwayGoals);

    Match match{homeTeam.teamName, awayTeam.teamName, "", homeGoalDist(randomGenerator), awayGoalDist(randomGenerator), false};

    if (isKnockout && match.homeGoals == match.awayGoals) {
        std::poisson_distribution<int> extraHomeDist(expectedHomeGoals * 0.35);
        std::poisson_distribution<int> extraAwayDist(expectedAwayGoals * 0.35);
        match.homeGoals += extraHomeDist(randomGenerator);
        match.awayGoals += extraAwayDist(randomGenerator);
        if (match.homeGoals == match.awayGoals) {
            match.decidedByPenalties = true;
        }
    }
    return match;
}

std::string runTournamentSimulation(
    const std::vector<Team>& teams,
    const std::vector<Match>& scheduledMatches,
    std::mt19937& randomGenerator,
    bool printDetails
) {
    std::map<std::string, Team> teamsByName;
    for (const Team& team : teams) {
        teamsByName[team.teamName] = team;
    }

    std::set<std::string> existingGroups;
    for (const auto& entry : teamsByName) {
        if (!entry.second.groupName.empty()) {
            existingGroups.insert(entry.second.groupName);
        }
    }

    if (existingGroups.size() <= 1 && teams.size() > 4) {
        size_t groupMatchLimit = std::min(scheduledMatches.size(), (teams.size() * 3) / 2);
        for (size_t i = 0; i < groupMatchLimit; ++i) {
            const Match& m = scheduledMatches[i];
            if (!m.groupName.empty() && teamsByName.count(m.homeTeamName) && teamsByName.count(m.awayTeamName)) {
                teamsByName[m.homeTeamName].groupName = m.groupName;
                teamsByName[m.awayTeamName].groupName = m.groupName;
            }
        }

        existingGroups.clear();
        for (const auto& entry : teamsByName) {
            if (!entry.second.groupName.empty()) {
                existingGroups.insert(entry.second.groupName);
            }
        }

        if (existingGroups.size() <= 1) {
            std::map<std::string, std::vector<std::string>> adjacency;
            for (size_t i = 0; i < groupMatchLimit; ++i) {
                const Match& m = scheduledMatches[i];
                if (teamsByName.count(m.homeTeamName) && teamsByName.count(m.awayTeamName)) {
                    adjacency[m.homeTeamName].push_back(m.awayTeamName);
                    adjacency[m.awayTeamName].push_back(m.homeTeamName);
                }
            }

            char currentGroupLetter = 'A';
            std::set<std::string> visitedTeams;
            for (const Team& team : teams) {
                if (visitedTeams.count(team.teamName)) continue;
                std::string assignedGroup(1, currentGroupLetter++);
                std::queue<std::string> bfsQueue;
                bfsQueue.push(team.teamName);
                visitedTeams.insert(team.teamName);

                while (!bfsQueue.empty()) {
                    std::string currentTeam = bfsQueue.front();
                    bfsQueue.pop();
                    teamsByName[currentTeam].groupName = assignedGroup;
                    for (const std::string& opponent : adjacency[currentTeam]) {
                        if (!visitedTeams.count(opponent)) {
                            visitedTeams.insert(opponent);
                            bfsQueue.push(opponent);
                        }
                    }
                }
            }
        }
    }

    std::map<std::string, std::vector<Team>> groups;
    std::map<std::string, GroupStanding> standings;
    for (auto& entry : teamsByName) {
        if (entry.second.groupName.empty()) {
            entry.second.groupName = "A";
        }
        groups[entry.second.groupName].push_back(entry.second);
        standings[entry.second.teamName] = {entry.second.teamName, entry.second.groupName, 0, 0, 0, entry.second.calculatedStrength};
    }

    std::map<std::string, int> matchesPlayedInGroup;
    auto recordGroupMatch = [&](const Team& home, const Team& away) {
        Match played = simulateSingleMatch(home, away, false, randomGenerator);
        matchesPlayedInGroup[home.teamName]++;
        matchesPlayedInGroup[away.teamName]++;

        GroupStanding& homeStanding = standings[home.teamName];
        GroupStanding& awayStanding = standings[away.teamName];
        homeStanding.goalsFor += played.homeGoals;
        homeStanding.goalsAgainst += played.awayGoals;
        awayStanding.goalsFor += played.awayGoals;
        awayStanding.goalsAgainst += played.homeGoals;
        if (played.homeGoals > played.awayGoals) {
            homeStanding.points += 3;
        } else if (played.awayGoals > played.homeGoals) {
            awayStanding.points += 3;
        } else {
            homeStanding.points += 1;
            awayStanding.points += 1;
        }
    };

    std::map<std::string, bool> groupPlayedFromSchedule;
    for (const Match& scheduled : scheduledMatches) {
        if (teamsByName.count(scheduled.homeTeamName) && teamsByName.count(scheduled.awayTeamName)) {
            const Team& home = teamsByName[scheduled.homeTeamName];
            const Team& away = teamsByName[scheduled.awayTeamName];
            if (home.groupName == away.groupName &&
                matchesPlayedInGroup[home.teamName] < 3 &&
                matchesPlayedInGroup[away.teamName] < 3) {
                groupPlayedFromSchedule[home.groupName] = true;
                recordGroupMatch(home, away);
            }
        }
    }

    for (const auto& groupEntry : groups) {
        if (groupPlayedFromSchedule[groupEntry.first]) continue;
        const std::vector<Team>& groupTeams = groupEntry.second;
        for (size_t i = 0; i < groupTeams.size(); ++i) {
            for (size_t j = i + 1; j < groupTeams.size(); ++j) {
                recordGroupMatch(groupTeams[i], groupTeams[j]);
            }
        }
    }

    std::vector<std::string> knockoutTeams;
    std::vector<GroupStanding> thirdPlaceCandidates;

    if (printDetails) std::cout << "=== FAZA GRUPOWA ===\n";

    for (const auto& groupEntry : groups) {
        std::vector<GroupStanding> table;
        for (const Team& team : groupEntry.second) {
            table.push_back(standings[team.teamName]);
        }
        std::sort(table.begin(), table.end(), compareGroupStandings);

        if (printDetails) {
            std::cout << "\nGrupa " << groupEntry.first << ":\n";
            for (size_t i = 0; i < table.size(); ++i) {
                std::cout << "  " << (i + 1) << ". " << std::left << std::setw(20) << table[i].teamName
                          << " Pkt: " << std::setw(3) << table[i].points
                          << " Bramki: " << table[i].goalsFor << ":" << table[i].goalsAgainst << "\n";
            }
        }
        if (table.size() >= 1) knockoutTeams.push_back(table[0].teamName);
        if (table.size() >= 2) knockoutTeams.push_back(table[1].teamName);
        if (table.size() >= 3) thirdPlaceCandidates.push_back(table[2]);
    }

    std::sort(thirdPlaceCandidates.begin(), thirdPlaceCandidates.end(), compareGroupStandings);
    size_t advancingThirds = std::min<size_t>(8, thirdPlaceCandidates.size());
    for (size_t i = 0; i < advancingThirds; ++i) {
        knockoutTeams.push_back(thirdPlaceCandidates[i].teamName);
    }

    std::vector<std::string> roundNames = {"1/16 finalu", "1/8 finalu", "Cwiercfinaly", "Polfinaly", "FINAL"};
    size_t roundIndex = 0;

    while (knockoutTeams.size() > 1) {
        std::string roundTitle = (roundIndex < roundNames.size()) ? roundNames[roundIndex] : "Runda pucharowa";
        if (printDetails) std::cout << "\n=== " << roundTitle << " ===\n";

        std::vector<std::string> nextRoundTeams;
        for (size_t i = 0; i + 1 < knockoutTeams.size(); i += 2) {
            const Team& home = teamsByName[knockoutTeams[i]];
            const Team& away = teamsByName[knockoutTeams[i + 1]];
            Match match = simulateSingleMatch(home, away, true, randomGenerator);

            std::string winnerName = match.homeTeamName;
            if (match.awayGoals > match.homeGoals) {
                winnerName = match.awayTeamName;
            } else if (match.homeGoals == match.awayGoals) {
                double homePenaltyChance = std::max(0.30, std::min(0.70, 0.50 + (home.calculatedStrength - away.calculatedStrength) * 0.005));
                std::bernoulli_distribution penaltyDist(homePenaltyChance);
                winnerName = penaltyDist(randomGenerator) ? match.homeTeamName : match.awayTeamName;
            }
            nextRoundTeams.push_back(winnerName);

            if (printDetails) {
                std::cout << "  " << std::left << std::setw(18) << home.teamName
                          << " " << match.homeGoals << " : " << match.awayGoals << " "
                          << std::setw(18) << away.teamName
                          << " -> Awans: " << winnerName
                          << (match.decidedByPenalties ? " (karne)" : "") << "\n";
            }
        }
        knockoutTeams = nextRoundTeams;
        roundIndex++;
    }

    std::string champion = knockoutTeams.empty() ? "Brak danych" : knockoutTeams[0];
    if (printDetails) {
        std::cout << "\nMISTRZ SWIATA 2026: " << champion << "\n";
    }
    return champion;
}