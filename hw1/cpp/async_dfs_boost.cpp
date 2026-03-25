#include <iostream>
#include <fstream>
#include <vector>
#include <chrono>
#include <boost/fiber/all.hpp>

using namespace std;

int visited_count = 0;
bool dfs_done = false; 

void dfs_iterative(int start_node, const vector<vector<int>>& adj, vector<bool>& visited) {
    vector<int> stack;
    stack.push_back(start_node);

    while (!stack.empty()) {
        int node = stack.back();
        stack.pop_back();

        if (!visited[node]) {
            visited[node] = true;
            visited_count++;

            if (visited_count % 5000 == 0) {
                boost::this_fiber::yield();
            }

            for (int neighbor : adj[node]) {
                if (!visited[neighbor]) {
                    stack.push_back(neighbor);
                }
            }
        }
    }
}

void run_all_dfs(int V, const vector<vector<int>>& adj, vector<bool>& visited) {
    for (int i = 0; i < V; ++i) {
        if (!visited[i]) {
            dfs_iterative(i, adj, visited);
        }
    }
    dfs_done = true;
}

void progress_monitor(int total_v) {
    while (!dfs_done) {
        cout << "Посещено: " << visited_count << " / " << total_v << " вершин." << endl;
        boost::this_fiber::sleep_for(std::chrono::milliseconds(500));
    }
    cout << "Все " << total_v << " вершин достижимы." << endl;
}

int main() {
    string filename = "hw1/graph.txt";
    ifstream fin(filename);
    if (!fin) {
        cerr << "Не удалось открыть " << filename << endl;
        return 1;
    }

    cout << "Чтение файла и построение списка смежности." << endl;
    int V, E;
        int u, v;
        fin >> u >> v;
        adj[u].push_back(v);
    }
    fin.close();

    fin >> V >> E;

    vector<vector<int>> adj(V);
    for (int i = 0; i < E; ++i) {
    cout << "Запуск обхода." << endl;
    vector<bool> visited(V, false);

    auto start_time = chrono::high_resolution_clock::now();

    boost::fibers::fiber f_monitor(progress_monitor, V);
    boost::fibers::fiber f_dfs(run_all_dfs, V, std::ref(adj), std::ref(visited));

    f_dfs.join();
    f_monitor.join();

    auto end_time = chrono::high_resolution_clock::now();
    chrono::duration<double> elapsed = end_time - start_time;

    cout << "DFS завершен за " << elapsed.count() << " секунд." << endl;

    return 0;
}