// Search.h : shared by BFS (Jan) and DFS (Will)

#pragma once

#include <chrono>
#include <cmath>
#include <queue>
#include "Map.h"

// The four required paths
enum PathGoal
{
	MOST_TREASURE,
	MOST_MYSTERY,
	SAFEST,
	MOST_DANGEROUS
};

// What a search returns
struct PathResult
{
	bool found;        // false if no path exists
	vector<int> path;  // node ids, first row to last row
	int count;         // matching nodes on the path
};

string GoalName(PathGoal goal);
int GoalScore(NodeType type, PathGoal goal);        // 1 if the node counts, else 0
char TypeLetter(NodeType type);                     // E, M, T, R, S
void PrintPath(const Map& map, const PathResult& result);

// BFS (Jan)
PathResult BFS(const Map& map, PathGoal goal);
void RunAllBFS(const Map& map);

// Bonus (Jan)
int EdgeWeight(const Node& from, const Node& to);
PathResult CheapestRoute(const Map& map);           // count = total cost
void PrintWeightedMatrix(const Map& map, ostream& out = cout);   // weights instead of 1s
void RunBonus(const Map& map);

// DFS (Will)
// PathResult DFS(const Map& map, PathGoal goal);
// void RunAllDFS(const Map& map);