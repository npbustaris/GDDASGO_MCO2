// main.cpp : Defines the entry point for the application.
//

#include "main.h"
#include "Search.h"

using namespace std;

int main()
{
	Map map;

	map.GenerateMap();
	RunAllBFS(map);

	return 0;
}
