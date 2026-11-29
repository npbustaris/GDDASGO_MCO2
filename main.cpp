// main.cpp : Defines the entry point for the application.
//

#include "main.h"

using namespace std;

int main()
{
	Map map;

	map.GenerateMap();
	RunAllBFS(map);

	cout << "\n\nPress Enter to end: " << cin.get();   // wait for Enter before closing

	return 0;
}
