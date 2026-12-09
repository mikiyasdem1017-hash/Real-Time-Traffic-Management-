#ifndef CONFLICTGRAPH_H
#define CONFLICTGRAPH_H

#include <iostream>
#include <vector>
#include <string>

using namespace std;

struct CourseInfo {
    int id;
    string name;
    vector<int> studentIds;
};

class ConflictGraph {

private:
    vector<vector<bool>> conflictMatrix;
    vector<vector<int>> adjacencyList;
    int numberOfCourses;

public:

    ConflictGraph();

    void buildGraph(const vector<CourseInfo>& courses);

    bool hasConflict(int course1, int course2) const;

    int getDegree(int course) const;

    const vector<int>& getNeighbors(int course) const;

    void displayConflictMatrix() const;

    void displayGraph() const;

    int getNumberOfCourses() const;
};

#endif