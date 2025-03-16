#include <iostream>
#include <vector>
#include <queue>
#include <limits>
#include <atomic>
#include <mutex>
#include <random>
#include <unistd.h>
#include <tbb/tbb.h>
#include <tbb/parallel_for.h>
#include <tbb/concurrent_priority_queue.h>
#include <chrono>

using namespace std;
using namespace tbb;
using namespace chrono;

const int INF = numeric_limits<int>::max();

// toNode - node, where the edge ends
// weight - evaluation of the edge 
struct Edge {
    int toNode;
    int weight;
};

// node - id of the node
// distToStartNode - distance of this node to starting node
struct NodeStruct {
    int node;
    int distToStartNode;

    // overloading operator > (it is used in priority_queue)
    bool operator>(const NodeStruct& other) const {
        return distToStartNode > other.distToStartNode;
    }
};

class SequentialDijkstra {
    private:
        vector<vector<Edge>> graph;
        vector<int> dist;
    public:
        SequentialDijkstra(int nodesCount) 
            : graph(nodesCount), dist(nodesCount, INF) {}

    void compute(int start) {
        // Create min-heap priority queue with nodes
        // Node with shortest distance is always sorted first
        priority_queue<NodeStruct, vector<NodeStruct>, greater<NodeStruct>> nodesQueue;

        // Initialize values for starting node (distance = 0)
        dist[start] = 0;
        nodesQueue.push({start, 0});

        while (!nodesQueue.empty()) {
            // Get node with the shortest distance to starting node
            NodeStruct nodeStruct = nodesQueue.top();
            nodesQueue.pop();

            int curNodeId = nodeStruct.node;
            int distToStartNode = nodeStruct.distToStartNode;

            // Ignore node, which has bigger distance than the lowest distance
            if (distToStartNode > dist[curNodeId]) {
                continue;
            }

            for (const Edge& edge : graph[curNodeId]) {
                int nextNodeId = edge.toNode;
                int newDist = distToStartNode + edge.weight;

                // Assign distance of a new shorter path to dist element
                // Push new node into priority queue
                if (newDist < dist[nextNodeId]) {
                    dist[nextNodeId] = newDist;
                    nodesQueue.push({nextNodeId, newDist});
                }
            }
        }
    }

    // Add edges to graph
    // Used for initializing graph before computing
    void addEdge(int nodeIdx, int nodeToIdx, int weight) {
        graph[nodeIdx].push_back({nodeToIdx, weight});
    }

    void clearEdges() {
        graph.assign(graph.size(), std::vector<Edge>());
    }

    // Show distances from given nodes to starting node
    void printDistToStartNode() {
        for (size_t i = 0; i < dist.size(); i++) {
            cout << "Node " << i << ": " << (dist[i] == INF ? -1 : dist[i]) << endl;
        }
    }

    // Reset values in dist array
    // Used when making another computing
    void resetDistances() {
        fill(dist.begin(), dist.end(), INF);
    }

    const vector<int>& getDistances() const {
        return dist;
}
};

class ParallelDijkstra {
private:
    vector<vector<Edge>> graph;
    // Using atomic values to handle concurrent updates
    vector<atomic<int>> dist;
    int numThreads;

public:
    ParallelDijkstra(int nodesCount, int numThreads)
        : graph(nodesCount), dist(nodesCount), numThreads(numThreads) {
        for (auto& d : dist) {
            d.store(INF, memory_order_relaxed);
        }
    }

    void compute(int start) {
        // Create min-heap priority queue with node elemenets
        // Node element with shortest distance is sorted always first
        concurrent_priority_queue<NodeStruct, greater<NodeStruct>> nodesQueue;

        // Initialize values for starting node (distance = 0)
        dist[start].store(0, memory_order_relaxed);
        nodesQueue.push({start, 0});

        task_arena arena(numThreads);
        while (!nodesQueue.empty()) {
            NodeStruct nodeStruct;

            // Non-blocking operation
            // Get node with the shortest distance to starting node
            if (!nodesQueue.try_pop(nodeStruct)) {
                continue;
            }

            int curNodeId = nodeStruct.node;
            int distToStartNode = nodeStruct.distToStartNode;

            // Ignore node, which has bigger distance than the lowest distance
            if (distToStartNode > dist[curNodeId].load(memory_order_relaxed)) {
                continue; 
            }

            // Parallelize processing of edges, code inside arena.execute can be executed by numThreads threads.
            arena.execute([&] { 
                // Divide edges into subranges, each subrange is then processed by individual thread 
                parallel_for(blocked_range<size_t>(0, graph[curNodeId].size()), [&](const blocked_range<size_t>& range) {
                    for (size_t i = range.begin(); i < range.end(); i++) {
                        const Edge& edge = graph[curNodeId][i];
                        int nextNodeId = edge.toNode;
                        int newDist = distToStartNode + edge.weight;

                        // Ensures that current distance is loaded (in case, some other thread updates it)
                        int oldDist = dist[nextNodeId].load();
                        while (newDist < oldDist) {
                            // break the cycle if distance has not been modified by other thread
                            if (dist[nextNodeId].compare_exchange_weak(oldDist, newDist)) {
                                break;
                            }   
                            oldDist = dist[nextNodeId].load();
                        }

                        if (newDist < oldDist) {
                            nodesQueue.push({nextNodeId, newDist});
                        }
                    }
                });
            });
        }
    }

    // Add edges to graph
    // Used for initializing graph before computing
     void addEdge(int nodeIdx, int nodeToIdx, int weight) {
        graph[nodeIdx].push_back({nodeToIdx, weight});
    }

    void clearEdges() {
        graph.assign(graph.size(), std::vector<Edge>());
    }

    // Show distances from given nodes to starting node
    void printDistToStartNode() {
        for (size_t i = 0; i < dist.size(); i++) {
            cout << "Node " << i << ": " << (dist[i].load(memory_order_relaxed) == INF ? -1 : dist[i].load(memory_order_relaxed)) << endl;
        }
    }

    // Reset values in dist array
    // Used when making another computing
    void resetDistances() {
        for (auto& d : dist) {
            d.store(INF);
        }
    }

    vector<int> getDistances() const {
        vector<int> result(dist.size());
        for (size_t i = 0; i < dist.size(); i++) {
            result[i] = dist[i].load();
        }
        return result;
    }
};

void get_opt_args(int argc, char* argv[], int& nodesCount, int& edgesCount, int& threadsCount);
void make_measurements(int measurementsCount, int nodesCount, int edgesCount, int threadsCount);
void compare_graphs();

int main(int argc, char* argv[]) {
    
    int nodesCount = 0, edgesCount = 0, threadsCount = 1;
    get_opt_args(argc, argv, nodesCount, edgesCount, threadsCount);
    make_measurements(5, nodesCount, edgesCount, threadsCount);

    return 0;
}

void compare_graphs(SequentialDijkstra& dijkstra_seq, ParallelDijkstra& dijkstra_par) {
    vector<int> seq_results = dijkstra_seq.getDistances();
    vector<int> par_results = dijkstra_par.getDistances();
    
    size_t nodesCount = seq_results.size();
    
    for (size_t i = 0; i < nodesCount; i++) {
        if (seq_results[i] != par_results[i]) {
            cout << "Wrong result found at node " << i << "!" << endl;
            cout << "Sequential = " << seq_results[i] << endl;
            cout << "Parallel = " << par_results[i] << endl << endl;
            return;
        }
    }
    
    cout << "Both implementations produced identical results." << endl;
}

void get_opt_args(int argc, char* argv[], int& nodesCount, int& edgesCount, int& threadsCount) {
    int opt;
    while ((opt = getopt(argc, argv, "n:e:t:")) != -1) {
        switch (opt) {
            case 'n':
                nodesCount = atoi(optarg);
                break;
            case 'e':
                edgesCount = atoi(optarg);
                break;
            case 't':
                threadsCount = atoi(optarg);
                break;
            default:
                exit(EXIT_FAILURE);
        }
    }
}

void make_measurements(int measurementsCount, int nodesCount, int edgesCount, int threadsCount) {
    microseconds average_seq_duration(0); 
    microseconds average_par_duration(0);

    SequentialDijkstra dijkstra_seq(nodesCount);
    ParallelDijkstra dijkstra_par(nodesCount, threadsCount);

    random_device rd;
    mt19937 gen(rd());
    uniform_int_distribution<int> nodeDist(0, nodesCount - 1);
    uniform_int_distribution<int> weightDist(1, 200);

    for (int measurementIdx = 0; measurementIdx < measurementsCount; measurementIdx++) {
        for (int edgeIdx = 0; edgeIdx < edgesCount; edgeIdx++) {
            int fromNodeId = nodeDist(gen);
            int toNodeId = nodeDist(gen);
            int weight = weightDist(gen);

            if (fromNodeId != toNodeId) {
                dijkstra_par.addEdge(fromNodeId, toNodeId, weight);
                dijkstra_par.addEdge(toNodeId, fromNodeId, weight);
                dijkstra_seq.addEdge(fromNodeId, toNodeId, weight);
                dijkstra_seq.addEdge(toNodeId, fromNodeId, weight);
            }
        }

        auto start_seq = high_resolution_clock::now();
        dijkstra_seq.compute(0);
        auto end_seq = high_resolution_clock::now();
        auto duration_seq = duration_cast<microseconds>(end_seq - start_seq);
        average_seq_duration += duration_seq;


        auto start_par = high_resolution_clock::now();
        dijkstra_par.compute(0);
        auto end_par = high_resolution_clock::now();
        auto duration_par = duration_cast<microseconds>(end_par - start_par);
        average_par_duration += duration_par;

        compare_graphs(dijkstra_seq, dijkstra_par);

        cout << measurementIdx + 1 << ". Sequential Duration: " << duration_seq.count() << " microseconds\n";
        cout << measurementIdx + 1 << ". Parallel Duration: " << duration_par.count() << " microseconds\n\n";

        dijkstra_seq.clearEdges();
        dijkstra_seq.resetDistances();

        dijkstra_par.clearEdges();
        dijkstra_par.resetDistances();
    }

    auto avg_seq_duration = average_seq_duration.count() / measurementsCount;
    auto avg_par_duration = average_par_duration.count() / measurementsCount;

    cout << "Average Sequential Duration: " << avg_seq_duration << " microseconds\n";
    cout << "Average Parallel Duration: " << avg_par_duration << " microseconds\n";
}
