#include <iostream>
#include <vector>
#include <algorithm>
#include <string>
using namespace std;

struct Road {
    string name;
    int vehicles;
};

// Greedy Algorithm
void manageTraffic(vector<Road>& roads) {

    cout << "\n===== TRAFFIC INTERSECTION =====\n";

    // Display traffic information
    cout << "\nTraffic Information:\n";

    for (int i = 0; i < roads.size(); i++) {
        cout << roads[i].name
             << " : " << roads[i].vehicles
             << " vehicles\n";
    }

    // Find road with maximum vehicles
    int selected = 0;

    for (int i = 1; i < roads.size(); i++) {

        if (roads[i].vehicles > roads[selected].vehicles) {
            selected = i;
        }
    }

    // Give green light to selected road
    cout << "\n===== TRAFFIC LIGHT STATUS =====\n";

    for (int i = 0; i < roads.size(); i++) {

        if (i == selected) {
            cout << roads[i].name
                 << " : GREEN LIGHT\n";
        }
        else {
            cout << roads[i].name
                 << " : RED LIGHT\n";
        }
    }

    cout << "\nGreedy Decision: "
         << roads[selected].name
         << " receives priority.\n";

    cout << "Reason: It has the highest number of vehicles.\n";
}

int main() {

    vector<Road> roads(4);

    cout << "SMART TRAFFIC INTERSECTION MANAGEMENT\n";

    // Input traffic information
    for (int i = 0; i < 4; i++) {

        roads[i].name = "Road " + string(1, 'A' + i);

        cout << "Enter number of vehicles on "
             << roads[i].name << ": ";

        cin >> roads[i].vehicles;

        if (roads[i].vehicles < 0) {
            cout << "Invalid vehicle number!\n";
            return 1;
        }
    }

    // Apply Greedy Algorithm
    manageTraffic(roads);

    return 0;
}