#include "ConflictGraph.h"

ConflictGraph::ConflictGraph() {
    numberOfCourses = 0;
}

void ConflictGraph::buildGraph(
    const vector<CourseInfo>& courses) {

    numberOfCourses = courses.size();

    conflictMatrix.assign(
        numberOfCourses,
        vector<bool>(numberOfCourses, false)
    );

    adjacencyList.assign(numberOfCourses, vector<int>());

    // Compare every pair of courses
    for (int i = 0; i < numberOfCourses; i++) {

        for (int j = i + 1; j < numberOfCourses; j++) {

            bool conflict = false;

            // Check whether courses share students
            for (int student1 : courses[i].studentIds) {

                for (int student2 : courses[j].studentIds) {

                    if (student1 == student2) {
                        conflict = true;
                        break;
                    }
                }

                if (conflict)
                    break;
            }

            // Record the conflict
            if (conflict) {

                conflictMatrix[i][j] = true;
                conflictMatrix[j][i] = true;

                adjacencyList[i].push_back(j);
                adjacencyList[j].push_back(i);
            }
        }
    }
}

bool ConflictGraph::hasConflict(
    int course1, int course2) const {

    if (course1 < 0 || course2 < 0 ||
        course1 >= numberOfCourses ||
        course2 >= numberOfCourses) {

        return false;
    }

    return conflictMatrix[course1][course2];
}

int ConflictGraph::getDegree(int course) const {

    if (course < 0 || course >= numberOfCourses)
        return -1;

    return adjacencyList[course].size();
}

const vector<int>& ConflictGraph::getNeighbors(
    int course) const {

    static const vector<int> emptyList;

    if (course < 0 || course >= numberOfCourses)
        return emptyList;

    return adjacencyList[course];
}

void ConflictGraph::displayConflictMatrix() const {

    cout << "\nCONFLICT MATRIX\n\n";

    cout << "     ";

    for (int i = 0; i < numberOfCourses; i++)
        cout << i << " ";

    cout << endl;

    for (int i = 0; i < numberOfCourses; i++) {

        cout << i << "    ";

        for (int j = 0; j < numberOfCourses; j++) {

            cout << conflictMatrix[i][j] << " ";
        }

        cout << endl;
    }
}

void ConflictGraph::displayGraph() const {

    cout << "\nCONFLICT GRAPH\n";

    for (int i = 0; i < numberOfCourses; i++) {

        cout << "Course " << i << " -> ";

        for (int neighbor : adjacencyList[i]) {

            cout << neighbor << " ";
        }

        cout << endl;
    }
}

int ConflictGraph::getNumberOfCourses() const {
    return numberOfCourses;
}