import asyncio
import time

visited_count = 0

async def async_dfs_iterative(start_node, adj, visited):
    global visited_count
    stack =[start_node]
    
    while stack:
        node = stack.pop()
        
        if not visited[node]:
            visited[node] = True
            visited_count += 1
            
            if visited_count % 5000 == 0:
                await asyncio.sleep(0) 
            
            for neighbor in adj[node]:
                if not visited[neighbor]:
                    stack.append(neighbor)

async def progress_monitor(total_v):
    while visited_count < total_v:
        print(f"Посещено: {visited_count} / {total_v} вершин...")
        await asyncio.sleep(0.5)
    print(f"Все {total_v} вершин достижимы.")

async def main():
    filename = r"hw1/graph.txt"
    print("Чтение файла и построение списка смежности.")
    
    with open(filename, 'r') as f:
        v_str, e_str = f.readline().split()
        V, E = int(v_str), int(e_str)
        
        adj = [[] for _ in range(V)]
        for line in f:
            u, v = map(int, line.split())
            adj[u].append(v)
            
    print("Запуск обхода.")
    visited = [False] * V
    
    monitor_task = asyncio.create_task(progress_monitor(V))
    
    start_time = time.time()
    
    for i in range(V):
        if not visited[i]:
            await async_dfs_iterative(i, adj, visited)
            
    end_time = time.time()
    
    await monitor_task
    
    print(f"DFS завершен за {end_time - start_time:.4f} секунд.")

if __name__ == "__main__":
    asyncio.run(main())