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

	cin.get();   // wait for Enter before closing
	return 0;

	return 0;
}
