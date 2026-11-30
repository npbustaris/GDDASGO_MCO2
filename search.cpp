#include "Search.h"

string GoalName(PathGoal goal)
{
	switch (goal)
	{
	case MOST_TREASURE:  return "Most treasure nodes";
	case MOST_MYSTERY:   return "Most mystery nodes";
	case SAFEST:         return "Safest route (fewest enemies)";
	default:             return "Most dangerous route (most enemies)";
	}
}

int GoalScore(NodeType type, PathGoal goal)
{
	if (goal == MOST_TREASURE)
	{
		return (type == TREASURE) ? 1 : 0;
	}
	if (goal == MOST_MYSTERY)
	{
		return (type == MYSTERY) ? 1 : 0;
	}
	return (type == ENEMY) ? 1 : 0;   // safest and most dangerous
}

// Letter for printing (no console colors)
char TypeLetter(NodeType type)
{
	switch (type)
	{
	case ENEMY:    return 'E';
	case MYSTERY:  return 'M';
	case TREASURE: return 'T';
	case REST:     return 'R';
	case MERCHANT: return 'S';
	}
	return '?';
}

void PrintPath(const Map& map, const PathResult& result)
{
	if (!result.found)
	{
		cout << "No path from the first row to the last row." << endl;
		return;
	}

	for (int i = 0; i < (int)result.path.size(); i++)
	{
		int id = result.path[i];
		cout << id << "(" << TypeLetter(map.GetNodes().at(id).type) << ")";
		if (i < (int)result.path.size() - 1)
		{
			cout << " -> ";
		}
	}
	cout << endl;
}

PathResult BFS(const Map& map, PathGoal goal)
{
	const unordered_map<int, Node>& nodes = map.GetNodes();
	const unordered_map<int, vector<int>>& adjList = map.GetAdjList();

	bool wantMax = (goal != SAFEST);   // safest wants the smallest count

	unordered_map<int, int> best;      // best count reaching each node
	unordered_map<int, int> parent;    // previous node on that best path
	queue<int> toVisit;

	// Start from every first-row node
	for (const auto& entry : nodes)
	{
		const Node& node = entry.second;
		if (node.row == 0)
		{
			best[node.pos] = GoalScore(node.type, goal);
			parent[node.pos] = -1;
			toVisit.push(node.pos);
		}
	}

	// Visit row by row. A node's parents are always visited before it.
	while (!toVisit.empty())
	{
		int current = toVisit.front();
		toVisit.pop();

		auto found = adjList.find(current);
		if (found == adjList.end())
		{
			continue;   // no edges going up
		}

		for (int next : found->second)
		{
			// count if we reach 'next' through 'current'
			int newCount = best[current] + GoalScore(nodes.at(next).type, goal);

			if (best.count(next) == 0)
			{
				// first time seen
				best[next] = newCount;
				parent[next] = current;
				toVisit.push(next);
			}
			else
			{
				// seen before: keep the better count
				bool isBetter = wantMax ? (newCount > best[next]) : (newCount < best[next]);
				if (isBetter)
				{
					best[next] = newCount;
					parent[next] = current;
				}
			}
		}
	}

	// Pick the best reached node in the last row
	PathResult result;
	result.found = false;
	result.count = 0;
	int endNode = -1;

	for (const auto& entry : nodes)
	{
		const Node& node = entry.second;
		if (node.row != ROWS - 1 || best.count(node.pos) == 0)
		{
			continue;
		}

		bool isBetter = (endNode == -1) ||
			(wantMax ? (best[node.pos] > best[endNode]) : (best[node.pos] < best[endNode]));
		if (isBetter)
		{
			endNode = node.pos;
		}
	}

	if (endNode == -1)
	{
		return result;   // no path
	}

	// Build the path backwards, then flip it
	result.found = true;
	result.count = best[endNode];

	for (int id = endNode; id != -1; id = parent[id])
	{
		result.path.push_back(id);
	}

	return result;
}

// Runs BFS for all 4 goals, prints route and average runtime
void RunAllBFS(const Map& map)
{
	PathGoal goals[4] = { MOST_TREASURE, MOST_MYSTERY, SAFEST, MOST_DANGEROUS };
	const int RUNS = 1000;   // repeat to get a measurable time

	cout << "==================== BFS RESULTS ====================" << endl;

	for (int i = 0; i < 4; i++)
	{
		PathResult result;

		auto startTime = chrono::high_resolution_clock::now();
		for (int run = 0; run < RUNS; run++)
		{
			result = BFS(map, goals[i]);
		}
		auto endTime = chrono::high_resolution_clock::now();

		chrono::duration<double, micro> total = endTime - startTime;

		cout << endl << GoalName(goals[i]) << endl;
		cout << "Route: ";
		PrintPath(map, result);
		if (result.found)
		{
			cout << "Count: " << result.count << endl;
		}
		cout << "Average runtime: " << total.count() / RUNS << " microseconds" << endl << endl;
	}
}

PathResult DFS(const Map& map, PathGoal goal)
{
	const unordered_map<int, Node>& nodes = map.GetNodes();
	const unordered_map<int, vector<int>>& adjList = map.GetAdjList();

	bool wantMax = (goal != SAFEST);   // safest wants the smallest count

	struct SearchState
	{
		int node;
		int count;
		vector<int> path;
	};

	PathResult result;
	result.found = false;
	result.count = 0;
	vector<SearchState> toVisit;

	// Start a depth-first traversal from every first-row node
	for (const auto& entry : nodes)
	{
		const Node& node = entry.second;
		if (node.row == 0)
		{
			SearchState start;
			start.node = node.pos;
			start.count = GoalScore(node.type, goal);
			start.path.push_back(node.pos);
			toVisit.push_back(start);
		}
	}

	while (!toVisit.empty())
	{
		SearchState current = toVisit.back();
		toVisit.pop_back();

		if (nodes.at(current.node).row == ROWS - 1)
		{
			bool isBetter = !result.found ||
				(wantMax ? (current.count > result.count) : (current.count < result.count));
			if (isBetter)
			{
				result.found = true;
				result.count = current.count;
				result.path = current.path;
			}
			continue;
		}

		auto found = adjList.find(current.node);
		if (found == adjList.end())
		{
			continue;   // no outgoing edges
		}

		for (auto next = found->second.rbegin(); next != found->second.rend(); ++next)
		{
			SearchState nextState = current;
			nextState.node = *next;
			nextState.count += GoalScore(nodes.at(*next).type, goal);
			nextState.path.push_back(*next);
			toVisit.push_back(nextState);
		}
	}

	reverse(result.path.begin(), result.path.end());

	return result;
}

// Runs BFS for all 4 goals, prints route and average runtime
void RunAllDFS(const Map& map)
{
	PathGoal goals[4] = { MOST_TREASURE, MOST_MYSTERY, SAFEST, MOST_DANGEROUS };
	const int RUNS = 1000;   // repeat to get a measurable time

	cout << "==================== DFS RESULTS ====================" << endl;

	for (int i = 0; i < 4; i++)
	{
		PathResult result;

		auto startTime = chrono::high_resolution_clock::now();
		for (int run = 0; run < RUNS; run++)
		{
			result = DFS(map, goals[i]);
		}
		auto endTime = chrono::high_resolution_clock::now();

		chrono::duration<double, micro> total = endTime - startTime;

		cout << endl << GoalName(goals[i]) << endl;
		cout << "Route: ";
		PrintPath(map, result);
		if (result.found)
		{
			cout << "Count: " << result.count << endl;
		}
		cout << "Average runtime: " << total.count() / RUNS << " microseconds" << endl;
	}
}