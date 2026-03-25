import random

def generate_graph(filename, v, e):
    print(f"{v} вершин, {e} ребер.")
    with open(filename, 'w') as f:
        f.write(f"{v} {e}\n")
        for _ in range(e):
            u = random.randint(0, v - 1)
            v_node = random.randint(0, v - 1)
            f.write(f"{u} {v_node}\n")
    print(f"Граф сохранен в {filename}")

if __name__ == "__main__":
    generate_graph("graph.txt", 500_000, 3_000_000)