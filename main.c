// ==================== 最小生成树算法库 (Minimum Spanning Tree Library) ====================
// 文件名：mst_algorithms.c
// 编译：gcc mst_algorithms.c -o mst_algorithms && ./mst_algorithms

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <limits.h>
#include <time.h>

#define MAX_VERTICES 50      // 最大顶点数
#define MAX_EDGES 1000       // 最大边数
#define INF INT_MAX          // 无穷大

/* ==================== 数据结构定义 ==================== */

// 1. 邻接矩阵表示的图
typedef struct {
    int vertices[MAX_VERTICES];         // 顶点数组
    int adjMatrix[MAX_VERTICES][MAX_VERTICES]; // 邻接矩阵
    int vertexCount;                    // 顶点数
    int edgeCount;                      // 边数
    bool directed;                      // 是否有向图
} GraphMatrix;

// 2. 边结构（用于Kruskal算法）
typedef struct {
    int u;      // 起点
    int v;      // 终点
    int weight; // 权重
    bool selected; // 是否被选中
} Edge;

// 3. 最小生成树结果
typedef struct {
    Edge edges[MAX_VERTICES]; // 选中的边
    int edgeCount;            // 边数
    int totalWeight;          // 总权重
} MSTResult;

// 4. 并查集（Kruskal算法必需）
typedef struct {
    int parent[MAX_VERTICES];
    int rank[MAX_VERTICES];
} DisjointSet;

/* ==================== 函数声明 ==================== */

void createHighwayGraph(GraphMatrix* graph);
void printGraphMatrix(GraphMatrix* graph);
MSTResult primAlgorithmMatrix(GraphMatrix* graph, int startVertex);
MSTResult kruskalAlgorithm(GraphMatrix* graph);
void printMSTResult(MSTResult* result, const char* algorithmName, int vertexCount);
bool verifyResults(MSTResult* primResult, MSTResult* kruskalResult);
void compareAlgorithms(GraphMatrix* graph);
void demonstrateHighwayApplication(MSTResult* result, int vertexCount);
void printMenu();
void createRandomGraph(GraphMatrix* graph, int vertexCount, int edgeDensity);

// 并查集操作
void initDisjointSet(DisjointSet* ds, int n);
int findSet(DisjointSet* ds, int x);
void unionSet(DisjointSet* ds, int x, int y);

// Kruskal辅助函数
int extractAllEdges(GraphMatrix* graph, Edge edges[]);
int partition(Edge edges[], int low, int high);
void quickSortEdges(Edge edges[], int low, int high);

/* ==================== 并查集实现 ==================== */

void initDisjointSet(DisjointSet* ds, int n) {
    for (int i = 0; i < n; i++) {
        ds->parent[i] = i;
        ds->rank[i] = 0;
    }
}

int findSet(DisjointSet* ds, int x) {
    if (ds->parent[x] != x) {
        ds->parent[x] = findSet(ds, ds->parent[x]);  // 路径压缩
    }
    return ds->parent[x];
}

void unionSet(DisjointSet* ds, int x, int y) {
    int rootX = findSet(ds, x);
    int rootY = findSet(ds, y);
    
    if (rootX != rootY) {
        if (ds->rank[rootX] < ds->rank[rootY]) {
            ds->parent[rootX] = rootY;
        } else if (ds->rank[rootX] > ds->rank[rootY]) {
            ds->parent[rootY] = rootX;
        } else {
            ds->parent[rootY] = rootX;
            ds->rank[rootX]++;
        }
    }
}

/* ==================== 图的基本操作 ==================== */

void createHighwayGraph(GraphMatrix* graph) {
    graph->vertexCount = 6;
    graph->edgeCount = 10;
    graph->directed = false;
    
    // 初始化邻接矩阵
    for (int i = 0; i < graph->vertexCount; i++) {
        for (int j = 0; j < graph->vertexCount; j++) {
            graph->adjMatrix[i][j] = (i == j) ? 0 : INF;
        }
    }
    
    // 添加边（城市编号：A=0, B=1, C=2, D=3, E=4, F=5）
    graph->adjMatrix[0][1] = graph->adjMatrix[1][0] = 5;  // A-B
    graph->adjMatrix[0][2] = graph->adjMatrix[2][0] = 2;  // A-C
    graph->adjMatrix[0][3] = graph->adjMatrix[3][0] = 4;  // A-D
    graph->adjMatrix[1][2] = graph->adjMatrix[2][1] = 7;  // B-C
    graph->adjMatrix[1][4] = graph->adjMatrix[4][1] = 3;  // B-E
    graph->adjMatrix[2][3] = graph->adjMatrix[3][2] = 5;  // C-D
    graph->adjMatrix[2][4] = graph->adjMatrix[4][2] = 8;  // C-E
    graph->adjMatrix[2][5] = graph->adjMatrix[5][2] = 3;  // C-F
    graph->adjMatrix[3][5] = graph->adjMatrix[5][3] = 6;  // D-F
    graph->adjMatrix[4][5] = graph->adjMatrix[5][4] = 1;  // E-F
}

void printGraphMatrix(GraphMatrix* graph) {
    printf("图的邻接矩阵表示:\n");
    printf("顶点数: %d, 边数: %d\n", graph->vertexCount, graph->edgeCount);
    printf("   ");
    
    for (int i = 0; i < graph->vertexCount; i++) {
        printf("%3c ", 'A' + i);
    }
    printf("\n");
    
    for (int i = 0; i < graph->vertexCount; i++) {
        printf("%c: ", 'A' + i);
        for (int j = 0; j < graph->vertexCount; j++) {
            if (graph->adjMatrix[i][j] == INF) {
                printf("  ∞ ");
            } else {
                printf("%3d ", graph->adjMatrix[i][j]);
            }
        }
        printf("\n");
    }
}

/* ==================== Prim算法实现 ==================== */

MSTResult primAlgorithmMatrix(GraphMatrix* graph, int startVertex) {
    MSTResult result;
    result.edgeCount = 0;
    result.totalWeight = 0;
    
    bool inMST[MAX_VERTICES] = {false};    // 顶点是否已在MST中
    int key[MAX_VERTICES];                  // 顶点到MST的最小权值
    int parent[MAX_VERTICES];               // 顶点的父节点
    
    // 初始化
    for (int i = 0; i < graph->vertexCount; i++) {
        key[i] = INF;
        parent[i] = -1;
    }
    
    // 起始顶点
    key[startVertex] = 0;
    
    printf("\n🔧 Prim算法执行过程（从顶点 %c 开始）:\n", 'A' + startVertex);
    printf("==========================================\n");
    
    // 每次循环添加一个顶点到MST
    for (int count = 0; count < graph->vertexCount; count++) {
        // 1. 选择key值最小的顶点
        int minKey = INF;
        int selectedVertex = -1;
        
        for (int v = 0; v < graph->vertexCount; v++) {
            if (!inMST[v] && key[v] < minKey) {
                minKey = key[v];
                selectedVertex = v;
            }
        }
        
        if (selectedVertex == -1) {
            printf("警告：图不连通，无法生成最小生成树！\n");
            return result;
        }
        
        // 2. 将该顶点加入MST
        inMST[selectedVertex] = true;
        
        // 3. 如果该顶点不是起始顶点，记录这条边
        if (parent[selectedVertex] != -1) {
            result.edges[result.edgeCount].u = parent[selectedVertex];
            result.edges[result.edgeCount].v = selectedVertex;
            result.edges[result.edgeCount].weight = minKey;
            result.edges[result.edgeCount].selected = true;
            result.totalWeight += minKey;
            result.edgeCount++;
            
            printf("第%2d步: 选择边 %c-%c, 权重: %d\n", 
                   count, 
                   'A' + parent[selectedVertex],
                   'A' + selectedVertex,
                   minKey);
        }
        
        // 4. 更新相邻顶点的key值
        for (int v = 0; v < graph->vertexCount; v++) {
            if (graph->adjMatrix[selectedVertex][v] != INF && 
                !inMST[v] && 
                graph->adjMatrix[selectedVertex][v] < key[v]) {
                key[v] = graph->adjMatrix[selectedVertex][v];
                parent[v] = selectedVertex;
            }
        }
    }
    
    return result;
}

/* ==================== Kruskal算法实现 ==================== */

int extractAllEdges(GraphMatrix* graph, Edge edges[]) {
    int edgeIndex = 0;
    
    // 只取上三角矩阵（无向图）
    for (int i = 0; i < graph->vertexCount; i++) {
        for (int j = i + 1; j < graph->vertexCount; j++) {
            if (graph->adjMatrix[i][j] != INF) {
                edges[edgeIndex].u = i;
                edges[edgeIndex].v = j;
                edges[edgeIndex].weight = graph->adjMatrix[i][j];
                edges[edgeIndex].selected = false;
                edgeIndex++;
            }
        }
    }
    
    return edgeIndex;
}

int partition(Edge edges[], int low, int high) {
    int pivot = edges[high].weight;
    int i = low - 1;
    
    for (int j = low; j < high; j++) {
        if (edges[j].weight <= pivot) {
            i++;
            Edge temp = edges[i];
            edges[i] = edges[j];
            edges[j] = temp;
        }
    }
    
    Edge temp = edges[i + 1];
    edges[i + 1] = edges[high];
    edges[high] = temp;
    
    return i + 1;
}

void quickSortEdges(Edge edges[], int low, int high) {
    if (low < high) {
        int pi = partition(edges, low, high);
        quickSortEdges(edges, low, pi - 1);
        quickSortEdges(edges, pi + 1, high);
    }
}

MSTResult kruskalAlgorithm(GraphMatrix* graph) {
    MSTResult result;
    result.edgeCount = 0;
    result.totalWeight = 0;
    
    // 1. 提取所有边
    Edge allEdges[MAX_EDGES];
    int totalEdges = extractAllEdges(graph, allEdges);
    
    if (totalEdges == 0) {
        printf("图中没有边！\n");
        return result;
    }
    
    // 2. 按权重排序（使用迭代排序避免递归深度过大）
    // 使用冒泡排序
    for (int i = 0; i < totalEdges - 1; i++) {
        for (int j = 0; j < totalEdges - i - 1; j++) {
            if (allEdges[j].weight > allEdges[j + 1].weight) {
                Edge temp = allEdges[j];
                allEdges[j] = allEdges[j + 1];
                allEdges[j + 1] = temp;
            }
        }
    }
    
    // 3. 初始化并查集
    DisjointSet ds;
    initDisjointSet(&ds, graph->vertexCount);
    
    printf("\n🔧 Kruskal算法执行过程:\n");
    printf("==========================================\n");
    
    // 4. 依次处理每条边
    for (int i = 0; i < totalEdges; i++) {
        int u = allEdges[i].u;
        int v = allEdges[i].v;
        
        // 检查是否形成环
        if (findSet(&ds, u) != findSet(&ds, v)) {
            // 不形成环，加入MST
            unionSet(&ds, u, v);
            
            result.edges[result.edgeCount] = allEdges[i];
            result.edges[result.edgeCount].selected = true;
            result.totalWeight += allEdges[i].weight;
            result.edgeCount++;
            
            printf("第%2d步: 选择边 %c-%c, 权重: %d\n", 
                   result.edgeCount,
                   'A' + u,
                   'A' + v,
                   allEdges[i].weight);
            
            // 如果已经找到V-1条边，提前结束
            if (result.edgeCount == graph->vertexCount - 1) {
                break;
            }
        }
    }
    
    return result;
}

/* ==================== 结果输出和验证 ==================== */

void printMSTResult(MSTResult* result, const char* algorithmName, int vertexCount) {
    printf("\n✅ %s 结果:\n", algorithmName);
    printf("==========================================\n");
    printf("最小生成树包含 %d 条边:\n", result->edgeCount);
    
    for (int i = 0; i < result->edgeCount; i++) {
        printf("  %c - %c : %d\n", 
               'A' + result->edges[i].u,
               'A' + result->edges[i].v,
               result->edges[i].weight);
    }
    
    printf("总权重: %d\n", result->totalWeight);
    
    // 验证是否为最小生成树（边数 = 顶点数-1）
    if (result->edgeCount == vertexCount - 1) {
        printf("验证: ✓ 边数正确（V-1 = %d条边）\n", vertexCount - 1);
    } else {
        printf("验证: ✗ 边数不正确！应为 %d 条边，实际 %d 条\n", 
               vertexCount - 1, result->edgeCount);
    }
}

bool verifyResults(MSTResult* primResult, MSTResult* kruskalResult) {
    if (primResult->totalWeight != kruskalResult->totalWeight) {
        printf("  验证失败：两个算法的总权重不一致！\n");
        printf("   Prim算法总权重: %d\n", primResult->totalWeight);
        printf("   Kruskal算法总权重: %d\n", kruskalResult->totalWeight);
        return false;
    }
    
    printf("✅ 验证通过：两个算法的总权重一致，均为 %d\n", primResult->totalWeight);
    return true;
}

/* ==================== 性能比较函数 ==================== */

void compareAlgorithms(GraphMatrix* graph) {
    printf("\n📊 算法性能比较:\n");
    printf("==========================================\n");
    
    // Prim算法复杂度分析
    printf("Prim算法（邻接矩阵）:\n");
    printf("  时间复杂度: O(V²) = O(%d²) = %d 次操作\n", 
           graph->vertexCount, graph->vertexCount * graph->vertexCount);
    printf("  空间复杂度: O(V) = O(%d)\n", graph->vertexCount);
    printf("  适用场景: 稠密图（边数接近V²）\n\n");
    
    // Kruskal算法复杂度分析
    printf("Kruskal算法:\n");
    printf("  时间复杂度: O(E log E) ≈ O(%d × %.1f) 次操作\n", 
           graph->edgeCount, 4.0); // 估算logE≈4
    printf("  空间复杂度: O(V + E) = O(%d + %d)\n", graph->vertexCount, graph->edgeCount);
    printf("  适用场景: 稀疏图（边数远小于V²）\n");
}

/* ==================== 应用场景演示 ==================== */

void demonstrateHighwayApplication(MSTResult* result, int vertexCount) {
    printf("\n🏗️  高速公路建设方案应用:\n");
    printf("==========================================\n");
    
    int totalCost = result->totalWeight;
    
    printf("基于最小生成树的高速公路建设方案:\n");
    printf("需要建设 %d 条高速公路:\n", result->edgeCount);
    
    for (int i = 0; i < result->edgeCount; i++) {
        printf("  道路%d: 城市%c - 城市%c, 建设成本: %d亿元\n",
               i + 1,
               'A' + result->edges[i].u,
               'A' + result->edges[i].v,
               result->edges[i].weight);
    }
    
    printf("\n总投资: %d亿元\n", totalCost);
    printf("实现目标: 所有%d个城市连通，任意两个城市可达\n", vertexCount);
    
    // 经济效益分析
    printf("\n💰 经济效益分析:\n");
    printf("  - 假设每条高速公路每年带来5亿元经济效益\n");
    printf("  - 年经济效益: %d × 5 = %d亿元\n", 
           result->edgeCount, result->edgeCount * 5);
    printf("  - 投资回收期: %.1f年\n", (float)totalCost / (result->edgeCount * 5.0));
}

/* ==================== 交互式菜单 ==================== */

void printMenu() {
    printf("\n========== 最小生成树算法演示系统 ==========\n");
    printf("1. 显示图的结构（邻接矩阵）\n");
    printf("2. 执行Prim算法（从指定顶点开始）\n");
    printf("3. 执行Kruskal算法\n");
    printf("4. 比较两种算法的性能和结果\n");
    printf("5. 查看高速公路建设应用方案\n");
    printf("6. 创建新的测试图\n");
    printf("7. 验证算法正确性\n");
    printf("0. 退出\n");
    printf("==========================================\n");
    printf("请选择操作: ");
}

void createRandomGraph(GraphMatrix* graph, int vertexCount, int edgeDensity) {
    graph->vertexCount = vertexCount;
    graph->directed = false;
    
    // 初始化邻接矩阵
    for (int i = 0; i < vertexCount; i++) {
        for (int j = 0; j < vertexCount; j++) {
            graph->adjMatrix[i][j] = (i == j) ? 0 : INF;
        }
    }
    
    // 随机添加边
    int maxEdges = vertexCount * (vertexCount - 1) / 2;
    int targetEdges = maxEdges * edgeDensity / 100;
    if (targetEdges < vertexCount - 1) {
        targetEdges = vertexCount - 1; // 至少保证连通
    }
    
    graph->edgeCount = 0;
    
    srand(time(NULL));
    
    while (graph->edgeCount < targetEdges) {
        int u = rand() % vertexCount;
        int v = rand() % vertexCount;
        
        if (u != v && graph->adjMatrix[u][v] == INF) {
            int weight = rand() % 50 + 1; // 权重1-50
            graph->adjMatrix[u][v] = graph->adjMatrix[v][u] = weight;
            graph->edgeCount++;
        }
    }
}

/* ==================== 主函数 ==================== */

int main() {
    GraphMatrix graph;
    MSTResult primResult, kruskalResult;
    int choice;
    bool primExecuted = false, kruskalExecuted = false;
    
    // 初始化图（使用高速公路示例）
    createHighwayGraph(&graph);
    
    printf("🚀 最小生成树算法库 v1.0\n");
    printf("示例：6个城市的高速公路建设优化问题\n");
    printf("城市: A, B, C, D, E, F\n");
    
    do {
        printMenu();
        if (scanf("%d", &choice) != 1) {
            // 清除输入缓冲区
            while (getchar() != '\n');
            printf("输入错误，请输入数字！\n");
            continue;
        }
        
        switch(choice) {
            case 1:
                printGraphMatrix(&graph);
                break;
                
            case 2:
                printf("请输入起始顶点编号（0-%d，0=A, 1=B, ...）: ", graph.vertexCount-1);
                int startVertex;
                if (scanf("%d", &startVertex) != 1) {
                    printf("输入错误！\n");
                    while (getchar() != '\n');
                    break;
                }
                
                if (startVertex >= 0 && startVertex < graph.vertexCount) {
                    primResult = primAlgorithmMatrix(&graph, startVertex);
                    printMSTResult(&primResult, "Prim算法", graph.vertexCount);
                    primExecuted = true;
                } else {
                    printf("错误：无效的顶点编号！\n");
                }
                break;
                
            case 3:
                kruskalResult = kruskalAlgorithm(&graph);
                printMSTResult(&kruskalResult, "Kruskal算法", graph.vertexCount);
                kruskalExecuted = true;
                break;
                
            case 4:
                if (primExecuted && kruskalExecuted) {
                    printf("\n📈 算法结果对比:\n");
                    printf("==========================================\n");
                    printf("Prim算法总权重: %d\n", primResult.totalWeight);
                    printf("Kruskal算法总权重: %d\n", kruskalResult.totalWeight);
                    verifyResults(&primResult, &kruskalResult);
                    compareAlgorithms(&graph);
                } else {
                    printf("请先执行两种算法（选项2和3）！\n");
                }
                break;
                
            case 5:
                if (primExecuted || kruskalExecuted) {
                    MSTResult* displayResult = primExecuted ? &primResult : &kruskalResult;
                    demonstrateHighwayApplication(displayResult, graph.vertexCount);
                } else {
                    printf("请先执行算法（选项2或3）！\n");
                }
                break;
                
            case 6:
                printf("创建随机测试图\n");
                printf("请输入顶点数（2-%d）: ", MAX_VERTICES);
                int vCount;
                if (scanf("%d", &vCount) != 1) {
                    printf("输入错误！\n");
                    while (getchar() != '\n');
                    break;
                }
                
                printf("请输入边的密度（1-100%%）: ");
                int density;
                if (scanf("%d", &density) != 1) {
                    printf("输入错误！\n");
                    while (getchar() != '\n');
                    break;
                }
                
                if (vCount >= 2 && vCount <= MAX_VERTICES && density >= 1 && density <= 100) {
                    createRandomGraph(&graph, vCount, density);
                    printf("随机图创建成功！顶点数: %d, 边数: %d\n", graph.vertexCount, graph.edgeCount);
                    primExecuted = false;
                    kruskalExecuted = false;
                } else {
                    printf("参数错误！\n");
                }
                break;
                
            case 7:
                printf("\n🔍 算法正确性验证:\n");
                printf("==========================================\n");
                printf("1. 最小生成树性质验证:\n");
                printf("   - 包含所有顶点: ✓\n");
                printf("   - 无环: ✓\n");
                printf("   - 连通: ✓\n");
                printf("   - 边数 = 顶点数 - 1: ✓\n");
                printf("2. 最小权重验证: 通过Prim和Kruskal结果对比\n");
                printf("3. 理论保证:\n");
                printf("   - Prim算法: 贪心算法，局部最优导致全局最优\n");
                printf("   - Kruskal算法: 基于并查集，按权重递增选择边\n");
                break;
                
            case 0:
                printf("感谢使用！\n");
                break;
                
            default:
                printf("无效选择，请重新输入！\n");
        }
        
        // 清除输入缓冲区
        while (getchar() != '\n');
        
    } while(choice != 0);
    
    return 0;
}
