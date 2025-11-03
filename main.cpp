#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include <sstream>

using namespace std;

struct Submission {
    string problem;
    string status;
    int time;
};

struct ProblemStatus {
    bool solved = false;
    int wrongAttempts = 0;
    int solveTime = 0;
    int frozenSubmissions = 0;
    int wrongAttemptsBeforeFreeze = 0;
};

struct Team {
    string name;
    map<string, ProblemStatus> problems;
    vector<Submission> submissions;
    int solvedCount = 0;
    int penaltyTime = 0;
    vector<int> solveTimes;
    int ranking = 0;
};

class ICPCSystem {
private:
    map<string, Team> teams;
    vector<string> teamOrder;
    bool started = false;
    bool frozen = false;
    int durationTime = 0;
    int problemCount = 0;
    vector<string> problemNames;
    int freezeTime = -1;
    
    void calculateTeamStats(Team& team, bool includeFrozen = false) {
        team.solvedCount = 0;
        team.penaltyTime = 0;
        team.solveTimes.clear();

        for (auto& p : team.problems) {
            ProblemStatus& ps = p.second;
            bool shouldInclude = false;

            if (includeFrozen) {
                // During scroll, include solved problems that are not frozen
                shouldInclude = ps.solved && ps.frozenSubmissions == 0;
            } else {
                // Before scroll, include solved problems before freeze
                shouldInclude = ps.solved && (ps.solveTime <= freezeTime || freezeTime == -1);
            }

            if (shouldInclude) {
                team.solvedCount++;
                team.penaltyTime += ps.solveTime + 20 * ps.wrongAttempts;
                team.solveTimes.push_back(ps.solveTime);
            }
        }
        sort(team.solveTimes.rbegin(), team.solveTimes.rend());
    }
    
    bool compareTeams(const string& a, const string& b, bool includeFrozen = false) {
        Team& t1 = teams[a];
        Team& t2 = teams[b];
        
        calculateTeamStats(t1, includeFrozen);
        calculateTeamStats(t2, includeFrozen);
        
        if (t1.solvedCount != t2.solvedCount)
            return t1.solvedCount > t2.solvedCount;
        if (t1.penaltyTime != t2.penaltyTime)
            return t1.penaltyTime < t2.penaltyTime;
        
        size_t minSize = min(t1.solveTimes.size(), t2.solveTimes.size());
        for (size_t i = 0; i < minSize; i++) {
            if (t1.solveTimes[i] != t2.solveTimes[i])
                return t1.solveTimes[i] < t2.solveTimes[i];
        }
        
        return a < b;
    }
    
    void updateRankings(bool includeFrozen = false) {
        vector<string> sortedTeams = teamOrder;
        sort(sortedTeams.begin(), sortedTeams.end(), 
             [this, includeFrozen](const string& a, const string& b) {
                 return compareTeams(a, b, includeFrozen);
             });
        
        for (size_t i = 0; i < sortedTeams.size(); i++) {
            teams[sortedTeams[i]].ranking = i + 1;
        }
    }
    
    void printScoreboard(bool includeFrozen = false) {
        vector<string> sortedTeams = teamOrder;
        sort(sortedTeams.begin(), sortedTeams.end(), 
             [this, includeFrozen](const string& a, const string& b) {
                 return compareTeams(a, b, includeFrozen);
             });
        
        for (size_t i = 0; i < sortedTeams.size(); i++) {
            Team& team = teams[sortedTeams[i]];
            calculateTeamStats(team, includeFrozen);
            
            cout << team.name << " " << (i + 1) << " " 
                 << team.solvedCount << " " << team.penaltyTime;
            
            for (const string& prob : problemNames) {
                cout << " ";
                ProblemStatus& ps = team.problems[prob];
                
                if (ps.solved && (includeFrozen || ps.solveTime <= freezeTime || freezeTime == -1)) {
                    if (ps.wrongAttempts == 0)
                        cout << "+";
                    else
                        cout << "+" << ps.wrongAttempts;
                } else if (!frozen || freezeTime == -1 || ps.solved) {
                    if (ps.wrongAttempts == 0)
                        cout << ".";
                    else
                        cout << "-" << ps.wrongAttempts;
                } else {
                    if (ps.frozenSubmissions > 0) {
                        if (ps.wrongAttemptsBeforeFreeze == 0)
                            cout << "0/" << ps.frozenSubmissions;
                        else
                            cout << "-" << ps.wrongAttemptsBeforeFreeze << "/" << ps.frozenSubmissions;
                    } else {
                        if (ps.wrongAttempts == 0)
                            cout << ".";
                        else
                            cout << "-" << ps.wrongAttempts;
                    }
                }
            }
            cout << "\n";
        }
    }
    
public:
    void addTeam(const string& name) {
        if (started) {
            cout << "[Error]Add failed: competition has started.\n";
            return;
        }
        if (teams.find(name) != teams.end()) {
            cout << "[Error]Add failed: duplicated team name.\n";
            return;
        }
        Team team;
        team.name = name;
        teams[name] = team;
        teamOrder.push_back(name);
        cout << "[Info]Add successfully.\n";
    }
    
    void start(int duration, int problems) {
        if (started) {
            cout << "[Error]Start failed: competition has started.\n";
            return;
        }
        started = true;
        durationTime = duration;
        problemCount = problems;

        for (int i = 0; i < problems; i++) {
            problemNames.push_back(string(1, 'A' + i));
        }

        for (auto& t : teams) {
            for (const string& prob : problemNames) {
                t.second.problems[prob] = ProblemStatus();
            }
        }

        // Initialize rankings based on lexicographic order
        updateRankings(false);

        cout << "[Info]Competition starts.\n";
    }
    
    void submit(const string& problem, const string& teamName, 
                const string& status, int time) {
        Team& team = teams[teamName];
        ProblemStatus& ps = team.problems[problem];
        
        Submission sub;
        sub.problem = problem;
        sub.status = status;
        sub.time = time;
        team.submissions.push_back(sub);
        
        if (frozen && freezeTime != -1) {
            if (!ps.solved) {
                ps.frozenSubmissions++;
            }
        } else {
            if (!ps.solved) {
                if (status == "Accepted") {
                    ps.solved = true;
                    ps.solveTime = time;
                } else {
                    ps.wrongAttempts++;
                }
            }
        }
    }
    
    void flush() {
        updateRankings(false);
        cout << "[Info]Flush scoreboard.\n";
    }
    
    void freeze() {
        if (frozen) {
            cout << "[Error]Freeze failed: scoreboard has been frozen.\n";
            return;
        }
        frozen = true;

        // Record current time as freeze time
        freezeTime = 0;
        for (auto& t : teams) {
            if (!t.second.submissions.empty()) {
                freezeTime = max(freezeTime, t.second.submissions.back().time);
            }
        }

        // Save state before freeze
        for (auto& t : teams) {
            for (auto& p : t.second.problems) {
                if (!p.second.solved) {
                    p.second.wrongAttemptsBeforeFreeze = p.second.wrongAttempts;
                    p.second.frozenSubmissions = 0;
                }
            }
        }

        cout << "[Info]Freeze scoreboard.\n";
    }
    
    void scroll() {
        if (!frozen) {
            cout << "[Error]Scroll failed: scoreboard has not been frozen.\n";
            return;
        }

        cout << "[Info]Scroll scoreboard.\n";

        // First flush and print scoreboard before scrolling
        updateRankings(false);
        printScoreboard(false);

        // Now perform scroll with ranking changes
        while (true) {
            // Update current rankings and get sorted teams
            updateRankings(true);
            vector<string> sortedTeams = teamOrder;
            sort(sortedTeams.begin(), sortedTeams.end(),
                 [this](const string& a, const string& b) {
                     return compareTeams(a, b, true);
                 });

            // Find lowest ranked team with frozen problems
            string lowestTeam;
            int lowestRank = -1;
            for (int i = sortedTeams.size() - 1; i >= 0; i--) {
                Team& team = teams[sortedTeams[i]];
                bool hasFrozen = false;
                for (auto& p : team.problems) {
                    if (p.second.frozenSubmissions > 0) {
                        hasFrozen = true;
                        break;
                    }
                }
                if (hasFrozen) {
                    lowestTeam = sortedTeams[i];
                    lowestRank = i + 1;
                    break;
                }
            }

            if (lowestTeam.empty()) break;

            // Find smallest problem number with frozen submissions
            Team& team = teams[lowestTeam];
            string unfreezeProb;
            for (const string& prob : problemNames) {
                if (team.problems[prob].frozenSubmissions > 0) {
                    unfreezeProb = prob;
                    break;
                }
            }

            // Unfreeze this problem - process frozen submissions for this problem
            ProblemStatus& ps = team.problems[unfreezeProb];
            ps.frozenSubmissions = 0;

            // Process submissions after freeze for this problem
            for (auto& sub : team.submissions) {
                if (sub.time > freezeTime && sub.problem == unfreezeProb) {
                    if (!ps.solved) {
                        if (sub.status == "Accepted") {
                            ps.solved = true;
                            ps.solveTime = sub.time;
                        } else {
                            ps.wrongAttempts++;
                        }
                    }
                }
            }

            // Check if ranking changed
            updateRankings(true);
            vector<string> newSortedTeams = teamOrder;
            sort(newSortedTeams.begin(), newSortedTeams.end(),
                 [this](const string& a, const string& b) {
                     return compareTeams(a, b, true);
                 });

            int newRank = 0;
            for (size_t i = 0; i < newSortedTeams.size(); i++) {
                if (newSortedTeams[i] == lowestTeam) {
                    newRank = i + 1;
                    break;
                }
            }

            if (newRank < lowestRank) {
                calculateTeamStats(team, true);
                // The team that was at newRank position before is now displaced
                string replacedTeam = sortedTeams[newRank - 1];
                cout << lowestTeam << " " << replacedTeam << " "
                     << team.solvedCount << " " << team.penaltyTime << "\n";
            }
        }

        // Print final scoreboard
        updateRankings(true);
        printScoreboard(true);

        frozen = false;
        freezeTime = -1;
    }
    
    void queryRanking(const string& teamName) {
        if (teams.find(teamName) == teams.end()) {
            cout << "[Error]Query ranking failed: cannot find the team.\n";
            return;
        }
        
        cout << "[Info]Complete query ranking.\n";
        if (frozen) {
            cout << "[Warning]Scoreboard is frozen. The ranking may be inaccurate until it were scrolled.\n";
        }
        cout << teamName << " NOW AT RANKING " << teams[teamName].ranking << "\n";
    }
    
    void querySubmission(const string& teamName, const string& problem, 
                        const string& status) {
        if (teams.find(teamName) == teams.end()) {
            cout << "[Error]Query submission failed: cannot find the team.\n";
            return;
        }
        
        cout << "[Info]Complete query submission.\n";
        
        Team& team = teams[teamName];
        Submission* found = nullptr;
        
        for (int i = team.submissions.size() - 1; i >= 0; i--) {
            Submission& sub = team.submissions[i];
            bool matchProblem = (problem == "ALL" || sub.problem == problem);
            bool matchStatus = (status == "ALL" || sub.status == status);
            
            if (matchProblem && matchStatus) {
                found = &sub;
                break;
            }
        }
        
        if (found) {
            cout << teamName << " " << found->problem << " " 
                 << found->status << " " << found->time << "\n";
        } else {
            cout << "Cannot find any submission.\n";
        }
    }
    
    void end() {
        cout << "[Info]Competition ends.\n";
    }
};

int main() {
    ICPCSystem system;
    string line;
    
    while (getline(cin, line)) {
        istringstream iss(line);
        string cmd;
        iss >> cmd;
        
        if (cmd == "ADDTEAM") {
            string name;
            iss >> name;
            system.addTeam(name);
        } else if (cmd == "START") {
            string dummy;
            int duration, problems;
            iss >> dummy >> duration >> dummy >> problems;
            system.start(duration, problems);
        } else if (cmd == "SUBMIT") {
            string problem, by, teamName, with, status, at;
            int time;
            iss >> problem >> by >> teamName >> with >> status >> at >> time;
            system.submit(problem, teamName, status, time);
        } else if (cmd == "FLUSH") {
            system.flush();
        } else if (cmd == "FREEZE") {
            system.freeze();
        } else if (cmd == "SCROLL") {
            system.scroll();
        } else if (cmd == "QUERY_RANKING") {
            string teamName;
            iss >> teamName;
            system.queryRanking(teamName);
        } else if (cmd == "QUERY_SUBMISSION") {
            string teamName, where, rest;
            iss >> teamName >> where;
            getline(iss, rest);
            
            size_t probPos = rest.find("PROBLEM=");
            size_t andPos = rest.find(" AND ");
            size_t statPos = rest.find("STATUS=");
            
            string problem = rest.substr(probPos + 8, andPos - probPos - 8);
            string status = rest.substr(statPos + 7);
            
            system.querySubmission(teamName, problem, status);
        } else if (cmd == "END") {
            system.end();
            break;
        }
    }
    
    return 0;
}

