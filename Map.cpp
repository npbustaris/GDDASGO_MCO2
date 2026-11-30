#include "Map.h"

int Map::RandIntGenerator(int min, int max)
{
	uniform_int_distribution<int> random(min, max);	// range from min to max
	return random(generator);
}

int Map::GetNodePos(int row, int col)
{
	return row * COLS + col;
}

NodeType Map::GenerateNodeTypes(int usedType)
{
	vector<NodeType> types = {ENEMY, MYSTERY, TREASURE, REST, MERCHANT};
	vector<double> chances = {40, 25, 15, 15, 5};

	// Rest/Treasure/Merchant nodes cannot be consecutively 
	// occurring for the same type
	if (usedType != -1) {
		for (int i = 0; i < 5; i++) {
			if (types[i] == usedType) {
				chances[i] = 0;
			}
		}
	}

	discrete_distribution<int> randType(chances.begin(), chances.end());

	return types[randType(generator)];
}

void Map::GenerateNodes()
{
	// First row starts at the bottom
	for (int row = 0; row < ROWS; row++) {
		int nodeCount;

		if (row == 0 || row == ROWS - 1) {
			nodeCount = RandIntGenerator(3, 5);
		}
		else {
			nodeCount = RandIntGenerator(1, COLS);
		}

		// Randomly select unique columns
		vector<int> columns;

		for (int col = 0; col < COLS; col++) {
			columns.push_back(col);
		}

		shuffle(columns.begin(), columns.end(), generator);

		columns.resize(nodeCount);

		sort(columns.begin(), columns.end());

		int usedType = -1;

		for (int col : columns) {
			int id = GetNodePos(row, col);
			NodeType type;

			// FIX 1: first row (bottom) is enemy only
			if (row == 0) {
				type = ENEMY;
			}

			// FIX 1: last row (top) is rest only
			else if (row == ROWS - 1) {
				type = REST;
			}

			// Middle rows for random assigned node types
			else {
				type = GenerateNodeTypes(usedType);
			}

			// Insert node into unordered_map
			nodes[id] = {id, row, col, type};

			// Initialize adjacency list
			adjList[id] = {};

			// Remember previous used node
			if (type == REST || type == TREASURE ||	type == MERCHANT) {
				usedType = type;
			}
			else {
				usedType = -1;
			}
		}
	}
}

string Map::NodeTypeName(NodeType type)
{
	switch (type) {
		case ENEMY:	
			SetConsoleTextAttribute(h, 4);	// red
			return "Enemy"; break;
		case MYSTERY: 
			SetConsoleTextAttribute(h, 1);	// blue
			return "Mystery"; break;
		case TREASURE: 
			SetConsoleTextAttribute(h, 6);	// yellow
			return "Treasure"; break;
		case REST: 
			SetConsoleTextAttribute(h, 2);	// green
			return "Rest"; break;
		case MERCHANT: 
			SetConsoleTextAttribute(h, 5);	// purple
			return "Merchant"; break;
	}

	return "None";
}

string Map::NodeTypeSymbol(NodeType type)
{
	switch (type) {
		case ENEMY: 
			SetConsoleTextAttribute(h, 4);	// red
			return "E"; break;
		case MYSTERY: 
			SetConsoleTextAttribute(h, 1);	// blue
			return "M"; break;
		case TREASURE: 
			SetConsoleTextAttribute(h, 6);	// yellow
			return "T"; break;
		case REST:
			SetConsoleTextAttribute(h, 2);	// green
			return "R"; break;
		case MERCHANT: 
			SetConsoleTextAttribute(h, 5);	// purple
			return "S"; break;
	}

	return "None";
}

// FIX 2: the old check compared the wrong columns
bool Map::CheckEdgeIntersection(int currNodePos1, int currNodePos2, int nextNodePos1, int nextNodePos2)
{
	// New edge: source and target columns
	int x1 = nodes.at(currNodePos1).col;
	int x2 = nodes.at(currNodePos2).col;

	// Existing edge: source and target columns
	int y1 = nodes.at(nextNodePos1).col;
	int y2 = nodes.at(nextNodePos2).col;

	// Cross = sources and targets are in opposite left/right order
	// Sharing a source or target gives 0 (allowed)
	return (x1 - y1) * (x2 - y2) < 0;
}

bool Map::CheckEdgeValidity(int currentNodePos, int nextNodePos)
{
	Node s = nodes.at(currentNodePos);
	Node t = nodes.at(nextNodePos);

	// Must connect to the next row
	if (t.row != s.row + 1) {
		return false;
	}

	// Cannot exceed 2 columns apart
	if (abs(t.col - s.col) > 2) {
		return false;
	}

	// FIX 5: Rest/Treasure/Merchant cannot connect to the same type
	if (s.type == t.type &&
		(s.type == REST || s.type == TREASURE || s.type == MERCHANT)) {
		return false;
	}

	// Check existing edges
	for (auto edge : edges) {
		if (nodes.at(edge.first).row != s.row) continue;

		if (CheckEdgeIntersection(currentNodePos, nextNodePos,
								  edge.first, edge.second)) {
			return false;
		}
	}

	return true;
}

bool Map::GenerateEdges()
{
	/*
	Edges cannot be horizontal, cannot intersect, 
	and may be a maximum of 2 columns apart
	Edges must only go from lower row to upper row (going up the map)
	*/
	for (int row = 0; row < ROWS - 1; row++) {
		// Process columns from left to right
		for (int col = 0; col < COLS; col++) {

			int source = GetNodePos(row, col);

			// Skip empty positions
			if (nodes.find(source) == nodes.end()) continue;
			

			vector<int> candidates;

			// Find valid destination nodes
			for (int nextCol = 0; nextCol < COLS; nextCol++) {
				int target = GetNodePos(row + 1, nextCol);

				// Check whether destination exists
				if (nodes.find(target) == nodes.end()) {
					continue;
				}

				if (CheckEdgeValidity(source, target)) {
					candidates.push_back(target);
				}
			}

			// Randomize destinations
			shuffle(candidates.begin(), candidates.end(), generator);

			// Choose one or two destinations
			int edgeCount = std::min((int)candidates.size(), RandIntGenerator(1, 2));

			for (int i = 0; i < edgeCount; i++) {
				int target = candidates[i];

				if (CheckEdgeValidity(source, target)) {
					// Add to adjacency list
					adjList[source].push_back(target);
					// Add to adjacency matrix
					adjMatrix[source][target] = 1;
					// Save edge for intersection checking
					edges.push_back({ source, target });
				}
			}
		}

		// FIX 3: give an edge to any node that has none
		// If that is impossible, stop and let GenerateMap try again
		if (!FixMissingEdges(row)) {
			return false;
		}
	}

	return true;
}

// NEW (FIX 3): helper functions
bool Map::HasIncomingEdge(int target)
{
	for (auto edge : edges) {
		if (edge.second == target) return true;
	}
	return false;
}

void Map::AddEdge(int source, int target)
{
	adjList[source].push_back(target);
	adjMatrix[source][target] = 1;
	edges.push_back({ source, target });
}

bool Map::FixMissingEdges(int row)
{
	// Nodes in this row with no edge up
	for (int col = 0; col < COLS; col++) {
		int source = GetNodePos(row, col);

		if (nodes.find(source) == nodes.end()) continue;
		if (!adjList[source].empty()) continue;

		for (int nextCol = 0; nextCol < COLS; nextCol++) {
			int target = GetNodePos(row + 1, nextCol);

			if (nodes.find(target) == nodes.end()) continue;

			if (CheckEdgeValidity(source, target)) {
				AddEdge(source, target);
				break;
			}
		}

		// Still no edge: this map cannot be fixed
		if (adjList[source].empty()) return false;
	}

	// Nodes in the next row with no edge in
	for (int nextCol = 0; nextCol < COLS; nextCol++) {
		int target = GetNodePos(row + 1, nextCol);

		if (nodes.find(target) == nodes.end()) continue;
		if (HasIncomingEdge(target)) continue;

		for (int col = 0; col < COLS; col++) {
			int source = GetNodePos(row, col);

			if (nodes.find(source) == nodes.end()) continue;

			if (CheckEdgeValidity(source, target)) {
				AddEdge(source, target);
				break;
			}
		}

		// Still no edge in: this map cannot be fixed
		if (!HasIncomingEdge(target)) return false;
	}

	return true;
}

void Map::ClearMap()
{
	nodes.clear();
	edges.clear();
	adjMatrix.clear();
	adjList.clear();
}

void Map::PrintMap()
{
	cout << "==================== MAP ====================" << endl << endl;

	cout << "   ";

	for (int col = 0; col < COLS; col++) {
		cout << setw(3) << col;
	}

	cout << endl;

	// Row 0 is the first row, so print it at the bottom
	for (int row = ROWS - 1; row >= 0; row--) {
		cout << row << "  ";

		for (int col = 0; col < COLS; col++) {
			int id = GetNodePos(row, col);

			if (nodes.find(id) != nodes.end()) {
				cout << setw(3) << NodeTypeSymbol(nodes.at(id).type);
				SetConsoleTextAttribute(h, 7);	// reset to default white
			}
			else {
				cout << setw(3) << ".";
			}
		}
		cout << endl;
	}

	SetConsoleTextAttribute(h, 7);	// reset to default white
	cout << endl << "Legend: " << endl;
	SetConsoleTextAttribute(h, 4);	// red
	cout << "Enemy		= E" << endl;
	SetConsoleTextAttribute(h, 1);	// blue
	cout << "Mystery         = M" << endl;
	SetConsoleTextAttribute(h, 6);	// yellow
	cout << "Treasure	= T" << endl;
	SetConsoleTextAttribute(h, 2);	// green
	cout << "Rest		= R" << endl;
	SetConsoleTextAttribute(h, 5);	// purple
	cout << "Merchant	= S" << endl;
	SetConsoleTextAttribute(h, 7);	// reset to default white
	cout << "Empty		= ." << endl;

}

void Map::GenerateAdjacencyMatrix(ostream& out)
{
	out << "==================== ADJACENCY MATRIX ====================" << endl;

	vector<int> pos;

	for (auto& entry : nodes) {
		pos.push_back(entry.first);
	}

	sort(pos.begin(), pos.end());

	out << "    ";

	for (int p : pos) {
		out << setw(3) << p;
	}

	out << endl;

	for (int source : pos) {
		out << setw(3) << source << " ";

		for (int target : pos) {
			int value = adjMatrix[source][target];
			out << setw(3) << value;
		}
		out << endl;
	}

	out << endl << "Matrix dimensions: " 
		<< pos.size() << " x " << pos.size() << endl;
}

void Map::GenerateAdjacencyList()
{
	cout << "==================== ADJACENCY LIST ====================" << endl;

	cout << endl << "Read from Map" << endl;
	cout << "Start: first row (bottom)" << endl;
	cout << "End: last row (top)" << endl << endl;

	vector<int> pos;

	for (auto& entry : nodes) {
		pos.push_back(entry.first);
	}

	sort(pos.begin(), pos.end());

	int num = 1;

	for (int p : pos) {
		cout << num << ". " << p << " (" << NodeTypeName(nodes.at(p).type);
		SetConsoleTextAttribute(h, 7);	// reset to default white
		cout << ") -> ";

		vector<int>& neighbors = adjList.at(p);

		if (neighbors.empty()) {
			cout << "None";
		}
		else {
			for (int target : neighbors) {
				cout << target << " ";
			}
		}

		num++;
		cout << endl;
	}
}

void Map::GenerateMap()
{
	// FIX 4: generate again until every node is connected
	do {
		ClearMap();

		GenerateNodes();

	} while (!GenerateEdges());

	// Initialize Adjacency Matrix (only cells that are still empty)
	for (auto& entry : nodes) {
		int id = entry.first;

		for (auto& destination : nodes) {
			if (adjMatrix[id].count(destination.first) == 0) {
				adjMatrix[id][destination.first] = 0;
			}
		}
	}

	PrintMap();

	cout << endl << endl;

	GenerateAdjacencyMatrix();

	cout << endl << endl;

	GenerateAdjacencyList();

	// Also save the matrix to a file (long rows wrap in the console)
	ofstream matrixFile("adjacency_matrix.txt");
	GenerateAdjacencyMatrix(matrixFile);
	cout << endl << "Matrix saved to: "
		<< filesystem::absolute("adjacency_matrix.txt").string() << endl;

	cout << endl << endl;
}