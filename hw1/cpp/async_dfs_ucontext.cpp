#include <iostream>
#include <fstream>
#include <vector>
#include <chrono>
#include <ucontext.h> 
using namespace std;

ucontext_t ctx_main, ctx_dfs, ctx_monitor;

int total_V = 0;
vector<vector<int>> adj;
vector<bool> visited;

int visited_count = 0;
bool dfs_done = false;

void monitor_func() {
    auto last_print_time = chrono::steady_clock::now();

    while (!dfs_done) {
        auto now = chrono::steady_clock::now();
        auto elapsed = chrono::duration_cast<chrono::milliseconds>(now - last_print_time).count();

        if (elapsed >= 500) {
            cout << "Посещено: " << visited_count << " / " << total_V << " вершин..." << endl;
            last_print_time = now;
        }

        swapcontext(&ctx_monitor, &ctx_dfs);
    }

    cout << "Все " << total_V << " вершин достижимы." << endl;

}

void dfs_iterative(int start_node) {
    vector<int> stack;
    stack.push_back(start_node);

    while (!stack.empty()) {
        int node = stack.back();
        stack.pop_back();

        if (!visited[node]) {
            visited[node] = true;
            visited_count++;

            if (visited_count % 5000 == 0) {
                swapcontext(&ctx_dfs, &ctx_monitor); 
            }

            for (int neighbor : adj[node]) {
                if (!visited[neighbor]) {
                    stack.push_back(neighbor);
                }
            }
        }
    }
}

void dfs_func() {
    for (int i = 0; i < total_V; ++i) {
        if (!visited[i]) {
            dfs_iterative(i);
        }
    }
    dfs_done = true; 
    
    swapcontext(&ctx_dfs, &ctx_monitor);
}


int main() {
    string filename = "hw1/graph.txt";
    ifstream fin(filename);
    if (!fin) {
        cerr << "Не удалось открыть " << filename << endl;
        return 1;
    }

    cout << "Запуск обхода." << endl;
    int E;
    fin >> total_V >> E;

    adj.resize(total_V);
    visited.assign(total_V, false);

    for (int i = 0; i < E; ++i) {
        int u, v;
        fin >> u >> v;
        adj[u].push_back(v);
    }
    fin.close();

    cout << "Настраиваем контекст." << endl;

    vector<char> stack_dfs(1024 * 1024);
    vector<char> stack_monitor(1024 * 1024);

    getcontext(&ctx_dfs);
    ctx_dfs.uc_stack.ss_sp = stack_dfs.data();
    ctx_dfs.uc_stack.ss_size = stack_dfs.size();
    ctx_dfs.uc_link = &ctx_main; 
    makecontext(&ctx_dfs, dfs_func, 0);

    getcontext(&ctx_monitor);
    ctx_monitor.uc_stack.ss_sp = stack_monitor.data();
    ctx_monitor.uc_stack.ss_size = stack_monitor.size();
    ctx_monitor.uc_link = &ctx_main; 
    makecontext(&ctx_monitor, monitor_func, 0);

    auto start_time = chrono::high_resolution_clock::now();

    cout << "Запускаем." << endl;
    
    swapcontext(&ctx_main, &ctx_dfs);

    auto end_time = chrono::high_resolution_clock::now();
    chrono::duration<double> elapsed = end_time - start_time;

    cout << "DFS завершен за " << elapsed.count() << " секунд." << endl;

    return 0;
}