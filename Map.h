// Map Generation Algorithm
// Directed graph with unidirectional edges

#pragma once

#ifndef NOMINMAX
#define NOMINMAX	// to prevent using min() in <Windows.h>
#endif

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <string>
#include <unordered_map>
#include <vector>
#include <Windows.h>
using namespace std;

// Constant Variables
constexpr int ROWS = 8;
constexpr int COLS = 12;
constexpr int TOTAL_NODES = ROWS * COLS;

// Static Variables
static random_device rd;							// random engine to seed random number generator
static mt19937 generator(rd());						// random number generator
static HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);	// for coloring nodes

enum NodeType {ENEMY, MYSTERY, TREASURE, REST, MERCHANT};

struct Node {
	int pos;
	int row;
	int col;
	NodeType type;
};


class Map
{
private:
	unordered_map<int, Node> nodes;
	vector<pair<int, int>> edges;
	unordered_map<int, unordered_map<int, int>> adjMatrix;
	unordered_map<int, vector<int>> adjList;

public:
	Map() {}

	// For BFS/DFS (read only)
	const unordered_map<int, Node>& GetNodes() const { return nodes; }
	const unordered_map<int, vector<int>>& GetAdjList() const { return adjList; }

	int RandIntGenerator(int min, int max);
	int GetNodePos(int row, int col);

	NodeType GenerateNodeTypes(int usedType);
	void GenerateNodes();

	string NodeTypeName(NodeType type);
	string NodeTypeSymbol(NodeType type);
	
	bool CheckEdgeIntersection(int currNodePos1, int currNodePos2, 
							   int nextNodePos1, int nextNodePos2);
	bool CheckEdgeValidity(int currentNodePos, int nextNodePos);
	bool GenerateEdges();
	bool HasIncomingEdge(int target);
	void AddEdge(int source, int target);
	bool FixMissingEdges(int row);
	void ClearMap();

	void PrintMap();
	void GenerateAdjacencyMatrix(ostream& out = cout);	// console or file
	void GenerateAdjacencyList();
	void GenerateMap();
};