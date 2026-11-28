#include "Graph.h"
#include <algorithm>
#include <functional>
#include <queue>
#include <set>
#include <utility>

namespace {
struct WeightedEdge {
    int travelTime;
    int from;
    int to;
    bool operator<(const WeightedEdge& other) const {
        return travelTime < other.travelTime;
    }
};
}

void Graph::addEdge(int First_location, int Second_location, int travelTime) {
    EdgeInfo info;
    info.travelTime = travelTime;
    info.isClosed = false;
    adjacencyList[First_location][Second_location] = info;
    adjacencyList[Second_location][First_location] = info;
}

bool Graph::hasLocation(int locationId) const {
    return adjacencyList.find(locationId) != adjacencyList.end();
}

bool Graph::edgeExists(int First_location, int Second_location) const {
    std::map<int, std::map<int, EdgeInfo> >::const_iterator row = adjacencyList.find(First_location);
    if (row == adjacencyList.end()) {
        return false;
    }
    return row->second.find(Second_location) != row->second.end();
}

bool Graph::toggleEdge(int First_location, int Second_location) {
    std::map<int, std::map<int, EdgeInfo> >::iterator rowA = adjacencyList.find(First_location);
    std::map<int, std::map<int, EdgeInfo> >::iterator rowB = adjacencyList.find(Second_location);
    if (rowA == adjacencyList.end() || rowB == adjacencyList.end()) {
        return false;
    }
    std::map<int, EdgeInfo>::iterator edgeAB = rowA->second.find(Second_location);
    std::map<int, EdgeInfo>::iterator edgeBA = rowB->second.find(First_location);
    if (edgeAB == rowA->second.end() || edgeBA == rowB->second.end()) {
        return false;
    }
    edgeAB->second.isClosed = !edgeAB->second.isClosed;
    edgeBA->second.isClosed = !edgeBA->second.isClosed;
    return true;
}

std::string Graph::getEdgeInfo(int First_location, int Second_location) const {
    std::map<int, std::map<int, EdgeInfo> >::const_iterator row = adjacencyList.find(First_location);
    if (row == adjacencyList.end()) {
        return "DNE";
    }
    std::map<int, EdgeInfo>::const_iterator edge = row->second.find(Second_location);
    if (edge == row->second.end()) {
        return "DNE";
    }
    if (edge->second.isClosed) {
        return "closed";
    }
    return "open";
}

bool Graph::isConnected(int First_location, int Second_location) const {
    if (!hasLocation(First_location) || !hasLocation(Second_location)) {
        return false;
    }
    std::set<int> visited;
    std::queue<int> toVisit;
    visited.insert(First_location);
    toVisit.push(First_location);

    while (!toVisit.empty()) {
        int current = toVisit.front();
        toVisit.pop();
        if (current == Second_location) {
            return true;
        }
        const std::map<int, EdgeInfo>& neighbors = adjacencyList.find(current)->second;
        for (std::map<int, EdgeInfo>::const_iterator it = neighbors.begin();
             it != neighbors.end(); ++it) {
            if (it->second.isClosed) {
                continue;
            }
            if (visited.find(it->first) == visited.end()) {
                visited.insert(it->first);
                toVisit.push(it->first);
            }
        }
    }
    return false;
}

void Graph::Dijkstra(int start_location, std::map<int, int>& distances,
                        std::map<int, int>& previous) const {
    distances.clear();
    previous.clear();
    if (!hasLocation(start_location)) {
        return;
    }

    typedef std::pair<int, int> TimeAndLocation;
    std::priority_queue<TimeAndLocation, std::vector<TimeAndLocation>,
                        std::greater<TimeAndLocation> > queue;

    distances[start_location] = 0;
    queue.push(TimeAndLocation(0, start_location));

    while (!queue.empty()) {
        TimeAndLocation top = queue.top();
        queue.pop();
        int currentTime = top.first;
        int current = top.second;

        if (currentTime > distances[current]) {
            continue;  // stale queue entry
        }

        const std::map<int, EdgeInfo>& neighbors = adjacencyList.find(current)->second;
        for (std::map<int, EdgeInfo>::const_iterator it = neighbors.begin();
             it != neighbors.end(); ++it) {
            if (it->second.isClosed) {
                continue;
            }
            int neighbor = it->first;
            int newTime = currentTime + it->second.travelTime;
            std::map<int, int>::iterator known = distances.find(neighbor);
            if (known == distances.end() || newTime < known->second) {
                distances[neighbor] = newTime;
                previous[neighbor] = current;
                queue.push(TimeAndLocation(newTime, neighbor));
            }
        }
    }
}

std::map<int, int> Graph::shortestTime(int start_location) const {
    std::map<int, int> distances;
    std::map<int, int> previous;
    Dijkstra(start_location, distances, previous);
    return distances;
}

int Graph::findRoot(std::map<int, int>& parent, int node) const {
    int root = node;
    while (parent[root] != root) {
        root = parent[root];
    }
    // path compression
    while (parent[node] != root) {
        int next = parent[node];
        parent[node] = root;
        node = next;
    }
    return root;
}

int Graph::studentZoneCost(int residence_location, const std::vector<int>& class_locations) const {
    std::map<int, int> distances;
    std::map<int, int> previous;
    Dijkstra(residence_location, distances, previous);
    if (distances.empty()) {
        return 0;
    }

    // Collect every vertex on a shortest path to a reachable class.
    std::set<int> zoneVertices;
    zoneVertices.insert(residence_location);
    for (size_t i = 0; i < class_locations.size(); i++) {
        int location = class_locations[i];
        if (distances.find(location) == distances.end()) {
            continue;  // unreachable class
        }
        int current = location;
        zoneVertices.insert(current);
        while (current != residence_location) {
            current = previous[current];
            zoneVertices.insert(current);
        }
    }

    // every open edge between two zone vertices.
    std::vector<WeightedEdge> zoneEdges;
    for (std::set<int>::const_iterator vertexIt = zoneVertices.begin();
         vertexIt != zoneVertices.end(); ++vertexIt) {
        int from = *vertexIt;
        const std::map<int, EdgeInfo>& neighbors = adjacencyList.find(from)->second;
        for (std::map<int, EdgeInfo>::const_iterator it = neighbors.begin();
             it != neighbors.end(); ++it) {
            int to = it->first;
            if (it->second.isClosed || from >= to) {
                continue;  // skip closed edges and the duplicate direction
            }
            if (zoneVertices.find(to) != zoneVertices.end()) {
                WeightedEdge edge;
                edge.travelTime = it->second.travelTime;
                edge.from = from;
                edge.to = to;
                zoneEdges.push_back(edge);
            }
        }
    }

    // Step 3: Kruskal's algorithm.
    std::sort(zoneEdges.begin(), zoneEdges.end());
    std::map<int, int> parent;
    for (std::set<int>::const_iterator it = zoneVertices.begin();
         it != zoneVertices.end(); ++it) {
        parent[*it] = *it;
    }

    int totalCost = 0;
    for (size_t i = 0; i < zoneEdges.size(); i++) {
        int rootFrom = findRoot(parent, zoneEdges[i].from);
        int rootTo = findRoot(parent, zoneEdges[i].to);
        if (rootFrom != rootTo) {
            parent[rootFrom] = rootTo;
            totalCost += zoneEdges[i].travelTime;
        }
    }
    return totalCost;
}