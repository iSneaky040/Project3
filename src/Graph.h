#pragma once
#include <map>
#include <string>
#include <vector>

struct EdgeInfo {
    int travelTime;
    bool isClosed;
};

// Undirected, weighted graph used to represent the campus map.
class Graph {
public:
    void addEdge(int First_location, int Second_location, int travelTime);
    bool hasLocation(int location) const;

    bool edgeExists(int First_location, int Second_location) const;
    // Flips an edge between open and closed.
    bool toggleEdge(int First_location, int Second_location);
    // Returns "open", "closed" or "DNE".
    std::string getEdgeInfo(int First_location, int Second_location) const;
    bool isConnected(int First_location, int Second_location) const;

    // Shortest travel time from start_location to every reachable location.
    std::map<int, int> shortestTime(int start_location) const;

    // MST cost of the graph built from the shortest paths to every
    // reachable class location from residence_location.
    int studentZoneCost(int residence_location, const std::vector<int>& class_locations) const;

private:
    std::map<int, std::map<int, EdgeInfo> > adjacencyList;
    void Dijkstra(int start_location, std::map<int, int>& distances, std::map<int, int>& previous) const;
    int findRoot(std::map<int, int>& parent, int node) const;
};