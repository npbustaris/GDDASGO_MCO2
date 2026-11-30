#include "Search.h"
#include <chrono>
#include <cmath>
#include <queue>

const int BUDGET = 18;   // points we can spend to reach the end

// Weight from the spec table, based on the two node types
static int TypeWeight(NodeType from, NodeType to)
{
	// Enemy -> any node, any node -> Enemy
	if (from == ENEMY || to == ENEMY)
	{
		return 1;
	}

	// Treasure <-> Mystery
	if ((from == TREASURE && to == MYSTERY) || (from == MYSTERY && to == TREASURE))
	{
		return 1;
	}

	// Treasure -> Rest/Merchant, Rest/Merchant -> Treasure/Mystery
	if (from == TREASURE && (to == REST || to == MERCHANT))
	{
		return 2;
	}
	if ((from == REST || from == MERCHANT) && (to == TREASURE || to == MYSTERY))
	{
		return 2;
	}

	// Mystery -> Rest/Merchant
	if (from == MYSTERY && (to == REST || to == MERCHANT))
	{
		return 3;
	}

	// Rest <-> Merchant
	if ((from == REST && to == MERCHANT) || (from == MERCHANT && to == REST))
	{
		return 4;
	}

	return 1;   // Mystery -> Mystery is not in the table (we assume 1)
}

// Full edge weight: type weight, plus 1 if the edge spans 2 columns
int EdgeWeight(const Node& from, const Node& to)
{
	int weight = TypeWeight(from.type, to.type);

	if (abs(to.col - from.col) == 2)
	{
		weight++;
	}

	return weight;
}

// Cheapest route from the first row to the last row.
// result.count is the total cost of the route.
PathResult CheapestRoute(const Map& map)
{
	const unordered_map<int, Node>& nodes = map.GetNodes();
	const unordered_map<int, vector<int>>& adjList = map.GetAdjList();

	unordered_map<int, int> cost;     // cheapest cost to reach each node
	unordered_map<int, int> parent;   // previous node on that cheapest route
	queue<int> toVisit;

	// Start from every first-row node at cost 0
	for (const auto& entry : nodes)
	{
		const Node& node = entry.second;
		if (node.row == 0)
		{
			cost[node.pos] = 0;
			parent[node.pos] = -1;
			toVisit.push(node.pos);
		}
	}

	// Visit row by row (same idea as BFS)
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
			// cost if we reach 'next' through 'current'
			int newCost = cost[current] + EdgeWeight(nodes.at(current), nodes.at(next));

			if (cost.count(next) == 0)
			{
				// first time seen
				cost[next] = newCost;
				parent[next] = current;
				toVisit.push(next);
			}
			else if (newCost < cost[next])
			{
				// cheaper way found
				cost[next] = newCost;
				parent[next] = current;
			}
		}
	}

	// Pick the cheapest last-row node
	PathResult result;
	result.found = false;
	result.count = 0;
	int endNode = -1;

	for (const auto& entry : nodes)
	{
		const Node& node = entry.second;
		if (node.row != ROWS - 1 || cost.count(node.pos) == 0)
		{
			continue;
		}

		if (endNode == -1 || cost[node.pos] < cost[endNode])
		{
			endNode = node.pos;
		}
	}

	if (endNode == -1)
	{
		return result;   // no path
	}

	// Build the route backwards, then flip it
	result.found = true;
	result.count = cost[endNode];

	for (int id = endNode; id != -1; id = parent[id])
	{
		result.path.push_back(id);
	}
	reverse(result.path.begin(), result.path.end());

	return result;
}

// Prints the adjacency matrix with edge weights instead of 1s
void PrintWeightedMatrix(const Map& map, ostream& out)
{
	const unordered_map<int, Node>& nodes = map.GetNodes();
	const unordered_map<int, vector<int>>& adjList = map.GetAdjList();

	vector<int> pos;
	for (const auto& entry : nodes)
	{
		pos.push_back(entry.first);
	}
	sort(pos.begin(), pos.end());

	out << "==================== WEIGHTED ADJACENCY MATRIX ====================" << endl;

	// Column labels
	out << "    ";
	for (int p : pos)
	{
		out << setw(3) << p;
	}
	out << endl;

	// One row per node
	for (int source : pos)
	{
		out << setw(3) << source << " ";

		for (int target : pos)
		{
			int weight = 0;   // 0 means no edge

			for (int next : adjList.at(source))
			{
				if (next == target)
				{
					weight = EdgeWeight(nodes.at(source), nodes.at(target));
				}
			}

			out << setw(3) << weight;
		}
		out << endl;
	}

	out << endl << "Matrix dimensions: " << pos.size() << " x " << pos.size() << endl;
}

// Prints the cheapest route with each edge weight, the cost and the runtime
void RunBonus(const Map& map)
{
	const unordered_map<int, Node>& nodes = map.GetNodes();
	const int RUNS = 1000;   // repeat to get a measurable time

	PathResult result;

	auto startTime = chrono::high_resolution_clock::now();
	for (int run = 0; run < RUNS; run++)
	{
		result = CheapestRoute(map);
	}
	auto endTime = chrono::high_resolution_clock::now();

	chrono::duration<double, micro> total = endTime - startTime;

	cout << "==================== BONUS: CHEAPEST ROUTE ====================" << endl;
	cout << "Budget: " << BUDGET << " points" << endl;

	if (!result.found)
	{
		cout << "No path from the first row to the last row." << endl;
		return;
	}

	// Route like: 7(E) -[1]-> 19(T) -[2]-> 32(R)
	cout << "Route: ";
	for (int i = 0; i < (int)result.path.size(); i++)
	{
		const Node& node = nodes.at(result.path[i]);
		cout << node.pos << "(" << TypeLetter(node.type) << ")";

		if (i < (int)result.path.size() - 1)
		{
			const Node& next = nodes.at(result.path[i + 1]);
			cout << " -[" << EdgeWeight(node, next) << "]-> ";
		}
	}
	cout << endl;

	cout << "Total cost: " << result.count << endl;

	if (result.count <= BUDGET)
	{
		cout << "Within budget. Points left: " << BUDGET - result.count << endl;
	}
	else
	{
		cout << "Over budget by " << result.count - BUDGET << " points." << endl;
	}

	cout << "Average runtime: " << total.count() / RUNS << " microseconds" << endl;

	// Also save the weighted matrix to a file (long rows wrap in the console)
	ofstream matrixFile("weighted_adjacency_matrix.txt");
	PrintWeightedMatrix(map, matrixFile);
	cout << "Weighted matrix saved to: "
		<< filesystem::absolute("weighted_adjacency_matrix.txt").string() << endl;
}