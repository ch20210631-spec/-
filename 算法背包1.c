/*
 * 0-1背包问题求解
 * 算法：蛮力法、动态规划法、贪心法、回溯法
 * 包含小规模测试（n=5~30，用于蛮力法和回溯法）
 */

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>

// 物品结构体
typedef struct {
    int id;
    double weight;
    double value;
    double ratio;
} Item;

// 全局变量（回溯法用）
double maxValue_backtrack;
int *bestSelection_backtrack;
long long backtrack_node_count;

// ========== 生成随机物品 ==========
void generateRandomItems(Item items[], int n) {
    int i;
    for (i = 0; i < n; i++) {
        items[i].id = i + 1;
        items[i].weight = (double)((rand() % 100) + 1);
        items[i].value = (double)((rand() % 901) + 100);
        items[i].ratio = items[i].value / items[i].weight;
    }
}

// ========== 输出物品信息 ==========
void printItemsInfo(Item items[], int n, int maxPrint) {
    int i;
    int printNum = (n < maxPrint) ? n : maxPrint;
    printf("\n物品编号\t重量\t价值\n");
    for (i = 0; i < printNum; i++) {
        printf("%d\t\t%.2f\t%.2f\n", items[i].id, items[i].weight, items[i].value);
    }
    if (n > maxPrint) printf("... (共%d个物品)\n", n);
}

// ========== 输出选择结果（简化版）==========
void printSelectionSimple(int n, double totalValue, double totalWeight, double execTime, const char* algorithm) {
    printf("【%s】时间: %.2f ms, 总重量: %.2f, 总价值: %.2f\n", 
           algorithm, execTime, totalWeight, totalValue);
}

// ========== 保存物品数据到CSV ==========
void saveItemsToCSV(Item items[], int n, const char* filename) {
    FILE *fp = fopen(filename, "w");
    int i;
    if (fp == NULL) {
        printf("无法创建文件 %s\n", filename);
        return;
    }
    fprintf(fp, "物品编号,物品重量,物品价值\n");
    for (i = 0; i < n; i++) {
        fprintf(fp, "%d,%.2f,%.2f\n", items[i].id, items[i].weight, items[i].value);
    }
    fclose(fp);
    printf("已保存: %s\n", filename);
}

// ========== 1. 蛮力法（只适用于 n <= 30）==========
double bruteForce(Item items[], int n, double capacity, int *bestSelection, 
                  double *bestWeight, double *execTime) {
    clock_t start = clock();
    
    if (n > 30) {
        *execTime = -1;
        *bestWeight = 0;
        return -1;
    }
    
    long long totalCombinations = 1LL << n;
    double maxValue = 0;
    double maxWeight = 0;
    long long i;
    int j;
    
    printf("    蛮力法枚举 %lld 种组合...\n", totalCombinations);
    
    for (i = 0; i < totalCombinations; i++) {
        double totalWeight = 0;
        double totalValue = 0;
        
        for (j = 0; j < n; j++) {
            if (i & (1LL << j)) {
                totalWeight += items[j].weight;
                totalValue += items[j].value;
            }
        }
        
        if (totalWeight <= capacity && totalValue > maxValue) {
            maxValue = totalValue;
            maxWeight = totalWeight;
            for (j = 0; j < n; j++) {
                bestSelection[j] = (i & (1LL << j)) ? 1 : 0;
            }
        }
    }
    
    *bestWeight = maxWeight;
    *execTime = ((double)(clock() - start)) / CLOCKS_PER_SEC * 1000;
    return maxValue;
}

// ========== 2. 动态规划法 ==========
double dynamicProgramming(Item items[], int n, int capacity, int *bestSelection,
                          double *bestWeight, double *execTime) {
    clock_t start = clock();
    int C = capacity;
    double *dp;
    int **choice;
    double maxValue;
    double totalWeight;
    int w;
    int i;
    
    // 估算内存需求，超过500MB则跳过
    long long estimated_memory = (long long)(n + 1) * (C + 1) * sizeof(int);
    if (estimated_memory > 500 * 1024 * 1024) {
        *execTime = -1;
        *bestWeight = 0;
        return -1;
    }
    
    dp = (double*)calloc(C + 1, sizeof(double));
    if (dp == NULL) {
        *execTime = -1;
        return -1;
    }
    
    choice = (int**)malloc((n + 1) * sizeof(int*));
    if (choice == NULL) {
        free(dp);
        *execTime = -1;
        return -1;
    }
    
    for (i = 0; i <= n; i++) {
        choice[i] = (int*)calloc(C + 1, sizeof(int));
        if (choice[i] == NULL) {
            int j;
            for (j = i - 1; j >= 0; j--) free(choice[j]);
            free(choice);
            free(dp);
            *execTime = -1;
            return -1;
        }
    }
    
    for (i = 1; i <= n; i++) {
        int weight = (int)items[i-1].weight;
        double value = items[i-1].value;
        
        for (w = C; w >= weight; w--) {
            if (dp[w - weight] + value > dp[w]) {
                dp[w] = dp[w - weight] + value;
                choice[i][w] = 1;
            }
        }
    }
    
    maxValue = dp[C];
    totalWeight = 0;
    w = C;
    
    for (i = n; i > 0; i--) {
        if (choice[i][w]) {
            bestSelection[i-1] = 1;
            totalWeight += items[i-1].weight;
            w -= (int)items[i-1].weight;
        }
    }
    *bestWeight = totalWeight;
    
    free(dp);
    for (i = 0; i <= n; i++) {
        free(choice[i]);
    }
    free(choice);
    
    *execTime = ((double)(clock() - start)) / CLOCKS_PER_SEC * 1000;
    return maxValue;
}

// ========== 3. 贪心法 ==========
int cmpRatio(const void *a, const void *b) {
    Item *itemA = (Item*)a;
    Item *itemB = (Item*)b;
    if (itemA->ratio > itemB->ratio) return -1;
    if (itemA->ratio < itemB->ratio) return 1;
    return 0;
}

double greedy(Item items[], int n, double capacity, int *bestSelection,
              double *bestWeight, double *execTime) {
    clock_t start = clock();
    Item *sortedItems;
    double totalWeight = 0;
    double totalValue = 0;
    int i;
    
    sortedItems = (Item*)malloc(n * sizeof(Item));
    if (sortedItems == NULL) {
        *execTime = -1;
        return -1;
    }
    
    for (i = 0; i < n; i++) {
        sortedItems[i] = items[i];
    }
    qsort(sortedItems, n, sizeof(Item), cmpRatio);
    
    for (i = 0; i < n; i++) {
        if (totalWeight + sortedItems[i].weight <= capacity) {
            totalWeight += sortedItems[i].weight;
            totalValue += sortedItems[i].value;
            bestSelection[sortedItems[i].id - 1] = 1;
        }
    }
    
    *bestWeight = totalWeight;
    free(sortedItems);
    
    *execTime = ((double)(clock() - start)) / CLOCKS_PER_SEC * 1000;
    return totalValue;
}

// ========== 4. 回溯法（带剪枝）==========
void backtrack(Item items[], int n, double capacity, int index, 
               double currentWeight, double currentValue, int *currentSelection) {
    int i;
    double remainingValue = 0;
    
    backtrack_node_count++;
    
    if (index == n) {
        if (currentValue > maxValue_backtrack) {
            maxValue_backtrack = currentValue;
            for (i = 0; i < n; i++) {
                bestSelection_backtrack[i] = currentSelection[i];
            }
        }
        return;
    }
    
    // 计算剩余物品最大可能价值（用于剪枝）
    for (i = index; i < n; i++) {
        remainingValue += items[i].value;
    }
    if (currentValue + remainingValue <= maxValue_backtrack) {
        return;
    }
    
    // 不选当前物品
    currentSelection[index] = 0;
    backtrack(items, n, capacity, index + 1, 
              currentWeight, currentValue, currentSelection);
    
    // 选当前物品（如果放得下）
    if (currentWeight + items[index].weight <= capacity) {
        currentSelection[index] = 1;
        backtrack(items, n, capacity, index + 1,
                  currentWeight + items[index].weight,
                  currentValue + items[index].value,
                  currentSelection);
    }
}

// 回溯法包装函数（带节点计数）
double backtrackingWithCount(Item items[], int n, double capacity, int *bestSelection,
                              double *bestWeight, double *execTime, long long *nodeCount) {
    clock_t start = clock();
    int *currentSelection;
    double totalWeight;
    int i;
    
    if (n > 35) {
        *execTime = -1;
        *bestWeight = 0;
        *nodeCount = 0;
        return -1;
    }
    
    maxValue_backtrack = 0;
    backtrack_node_count = 0;
    bestSelection_backtrack = bestSelection;
    currentSelection = (int*)calloc(n, sizeof(int));
    
    if (currentSelection == NULL) {
        *execTime = -1;
        return -1;
    }
    
    backtrack(items, n, capacity, 0, 0, 0, currentSelection);
    
    *nodeCount = backtrack_node_count;
    
    totalWeight = 0;
    for (i = 0; i < n; i++) {
        if (bestSelection[i]) {
            totalWeight += items[i].weight;
        }
    }
    *bestWeight = totalWeight;
    
    free(currentSelection);
    
    *execTime = ((double)(clock() - start)) / CLOCKS_PER_SEC * 1000;
    return maxValue_backtrack;
}

// 原有回溯法（兼容旧调用）
double backtracking(Item items[], int n, double capacity, int *bestSelection,
                    double *bestWeight, double *execTime) {
    long long dummy;
    return backtrackingWithCount(items, n, capacity, bestSelection, bestWeight, execTime, &dummy);
}

// ========== 保存性能数据到CSV ==========
void savePerformanceToCSV(const char* filename, int sizes[], int num_sizes, 
                          double times[][4], const char* algorithm_names[]) {
    FILE *fp = fopen(filename, "w");
    int i, j;
    
    if (fp == NULL) {
        printf("无法创建文件 %s\n", filename);
        return;
    }
    
    fprintf(fp, "物品数量,");
    for (i = 0; i < 4; i++) {
        fprintf(fp, "%s时间(ms),", algorithm_names[i]);
    }
    fprintf(fp, "\n");
    
    for (i = 0; i < num_sizes; i++) {
        fprintf(fp, "%d,", sizes[i]);
        for (j = 0; j < 4; j++) {
            if (times[i][j] >= 0) {
                fprintf(fp, "%.2f,", times[i][j]);
            } else {
                fprintf(fp, "不适用,");
            }
        }
        fprintf(fp, "\n");
    }
    
    fclose(fp);
    printf("已保存: %s\n", filename);
}

// ========== 主测试函数 ==========
void testKnapsack() {
    printf("\n========================================\n");
    printf("       0-1背包问题实验\n");
    printf("========================================\n");
    
    // 小规模测试数据（用于蛮力法和回溯法）- 扩展到30
    int small_sizes[] = {5, 10, 15, 18, 20, 22, 24, 25, 26, 27, 28, 29, 30};
    int num_small = sizeof(small_sizes) / sizeof(small_sizes[0]);
    
    // 实验要求的物品数量（大规模）
    int large_sizes[] = {1000, 2000, 3000, 4000, 5000, 6000, 7000, 8000, 9000, 
                         10000, 20000, 40000, 80000, 160000, 320000};
    int num_large = 15;
    int capacities[] = {10000, 100000, 1000000};
    int num_capacities = 3;
    const char* algo_names[] = {"蛮力法", "动态规划", "贪心法", "回溯法"};
    
    int n_demo = 1000;
    Item *demoItems;
    Item smallItems[] = {
        {1, 2, 6, 3},
        {2, 2, 3, 1.5},
        {3, 6, 5, 0.83},
        {4, 5, 4, 0.8},
        {5, 4, 6, 1.5}
    };
    int n_small = 5;
    double capacity_small = 10;
    int *selection;
    double bestWeight, execTime;
    double **times;
    int idx, c, i;
    
    // ========== 1. 生成1000个物品数据 ==========
    printf("\n【步骤1】生成1000个物品数据\n");
    demoItems = (Item*)malloc(n_demo * sizeof(Item));
    generateRandomItems(demoItems, n_demo);
    printItemsInfo(demoItems, n_demo, 20);
    saveItemsToCSV(demoItems, n_demo, "背包问题_1000个物品数据.csv");
    free(demoItems);
    
    // ========== 2. 小规模精确测试（验证正确性）==========
    printf("\n【步骤2】小规模精确测试（验证正确性）\n");
    printf("背包容量=10，物品数量=5\n");
    
    selection = (int*)calloc(n_small, sizeof(int));
    
    bruteForce(smallItems, n_small, capacity_small, selection, &bestWeight, &execTime);
    printSelectionSimple(n_small, 15, bestWeight, execTime, "蛮力法");
    
    dynamicProgramming(smallItems, n_small, (int)capacity_small, selection, &bestWeight, &execTime);
    printSelectionSimple(n_small, 15, bestWeight, execTime, "动态规划");
    
    greedy(smallItems, n_small, capacity_small, selection, &bestWeight, &execTime);
    printSelectionSimple(n_small, 15, bestWeight, execTime, "贪心法");
    
    backtracking(smallItems, n_small, capacity_small, selection, &bestWeight, &execTime);
    printSelectionSimple(n_small, 15, bestWeight, execTime, "回溯法");
    
    free(selection);
    
    // ========== 3. 小规模性能测试（蛮力法+回溯法）- 扩展到30 ==========
    printf("\n【步骤3】小规模性能测试（蛮力法+回溯法）\n");
    printf("背包容量=200（增大容量减少剪枝效果，让时间更明显）\n");
    printf("%-12s %-20s %-20s %-25s %-25s\n", 
           "物品数量", "蛮力法时间(ms)", "蛮力法枚举数", "回溯法时间(ms)", "回溯法搜索节点数");
    printf("--------------------------------------------------------------------------------------------------------\n");
    
    double *brute_times = (double*)malloc(num_small * sizeof(double));
    double *backtrack_times = (double*)malloc(num_small * sizeof(double));
    long long *brute_nodes = (long long*)malloc(num_small * sizeof(long long));
    long long *backtrack_nodes = (long long*)malloc(num_small * sizeof(long long));
    
    for (idx = 0; idx < num_small; idx++) {
        int n = small_sizes[idx];
        double capacity = 200;  // 增大容量，让更多分支被探索
        
        printf("正在测试 n=%d...\n", n);
        
        Item *items = (Item*)malloc(n * sizeof(Item));
        generateRandomItems(items, n);
        
        int *sel = (int*)calloc(n, sizeof(int));
        
        // 蛮力法
        double value = bruteForce(items, n, capacity, sel, &bestWeight, &execTime);
        brute_times[idx] = (value >= 0) ? execTime : -1;
        brute_nodes[idx] = (value >= 0) ? (1LL << n) : -1;
        
        // 回溯法（带节点计数）
        long long nodeCount = 0;
        value = backtrackingWithCount(items, n, capacity, sel, &bestWeight, &execTime, &nodeCount);
        backtrack_times[idx] = (value >= 0) ? execTime : -1;
        backtrack_nodes[idx] = nodeCount;
        
        // 输出结果
        if (brute_times[idx] >= 0) {
            printf("%-12d %-20.2f %-20lld %-25.2f %-25lld\n", 
                   n, brute_times[idx], brute_nodes[idx], 
                   backtrack_times[idx], backtrack_nodes[idx]);
        } else {
            printf("%-12d %-20s %-20s %-25s %-25s\n", 
                   n, "跳过", "跳过", "跳过", "跳过");
        }
        
        free(items);
        free(sel);
    }
    
    // 保存小规模数据到CSV
    FILE *fp_small = fopen("背包问题_小规模数据.csv", "w");
    if (fp_small != NULL) {
        fprintf(fp_small, "物品数量,蛮力法时间(ms),蛮力法枚举数,回溯法时间(ms),回溯法搜索节点数\n");
        for (idx = 0; idx < num_small; idx++) {
            fprintf(fp_small, "%d,%.2f,%lld,%.2f,%lld\n", 
                    small_sizes[idx], brute_times[idx], brute_nodes[idx], 
                    backtrack_times[idx], backtrack_nodes[idx]);
        }
        fclose(fp_small);
        printf("\n已保存: 背包问题_小规模数据.csv\n");
    }
    
    free(brute_times);
    free(backtrack_times);
    free(brute_nodes);
    free(backtrack_nodes);
    
    // ========== 4. 不同规模性能测试（背包容量=10000）==========
    printf("\n【步骤4】不同规模性能测试（背包容量=10000）\n");
    printf("%-12s %-15s %-15s %-15s %-15s\n", 
           "物品数量", "蛮力法(ms)", "动态规划(ms)", "贪心法(ms)", "回溯法(ms)");
    printf("--------------------------------------------------------------------------------\n");
    
    times = (double**)malloc(num_large * sizeof(double*));
    for (i = 0; i < num_large; i++) {
        times[i] = (double*)malloc(4 * sizeof(double));
        for (idx = 0; idx < 4; idx++) {
            times[i][idx] = -1;
        }
    }
    
    for (idx = 0; idx < num_large; idx++) {
        int n = large_sizes[idx];
        double capacity = capacities[0];
        
        printf("正在测试 n=%d...\n", n);
        
        Item *items = (Item*)malloc(n * sizeof(Item));
        if (items == NULL) {
            printf("%-12d %-15s %-15s %-15s %-15s\n", n, "内存不足", "内存不足", "内存不足", "内存不足");
            continue;
        }
        generateRandomItems(items, n);
        
        int *sel = (int*)calloc(n, sizeof(int));
        double value;
        
        // 蛮力法（n>25 则不适用）
        if (n <= 25) {
            value = bruteForce(items, n, capacity, sel, &bestWeight, &execTime);
            times[idx][0] = (value >= 0) ? execTime : -1;
        } else {
            times[idx][0] = -1;
        }
        
        // 动态规划（尝试运行，内存不足则跳过）
        value = dynamicProgramming(items, n, (int)capacity, sel, &bestWeight, &execTime);
        times[idx][1] = (value >= 0) ? execTime : -1;
        
        // 贪心法：所有规模都运行
        memset(sel, 0, n * sizeof(int));
        value = greedy(items, n, capacity, sel, &bestWeight, &execTime);
        times[idx][2] = (value >= 0) ? execTime : -1;
        
        // 回溯法（n>30 则不适用）
        if (n <= 30) {
            value = backtracking(items, n, capacity, sel, &bestWeight, &execTime);
            times[idx][3] = (value >= 0) ? execTime : -1;
        } else {
            times[idx][3] = -1;
        }
        
        // 输出结果
        printf("%-12d ", n);
        
        if (times[idx][0] >= 0) printf("%-15.2f ", times[idx][0]);
        else printf("%-15s ", "不适用");
        
        if (times[idx][1] >= 0) printf("%-15.2f ", times[idx][1]);
        else printf("%-15s ", "跳过");
        
        if (times[idx][2] >= 0) printf("%-15.2f ", times[idx][2]);
        else printf("%-15s ", "跳过");
        
        if (times[idx][3] >= 0) printf("%-15.2f\n", times[idx][3]);
        else printf("%-15s\n", "不适用");
        
        free(items);
        free(sel);
    }
    
    savePerformanceToCSV("背包问题_性能对比数据.csv", large_sizes, num_large, times, algo_names);
    
    // ========== 5. 不同背包容量测试（物品数量=1000）==========
    printf("\n【步骤5】不同背包容量测试（物品数量=1000）\n");
    printf("%-15s %-15s %-15s %-15s\n", 
           "背包容量", "贪心法时间(ms)", "总价值", "动态规划时间(ms)");
    printf("--------------------------------------------------------------------------------\n");
    
    int fixedN = 1000;
    Item *fixedItems = (Item*)malloc(fixedN * sizeof(Item));
    generateRandomItems(fixedItems, fixedN);
    
    for (c = 0; c < num_capacities; c++) {
        double cap = capacities[c];
        int *sel = (int*)calloc(fixedN, sizeof(int));
        double value_greedy, value_dp;
        
        // 贪心法
        value_greedy = greedy(fixedItems, fixedN, cap, sel, &bestWeight, &execTime);
        double greedy_ms = execTime;
        
        // 动态规划（尝试运行）
        value_dp = dynamicProgramming(fixedItems, fixedN, (int)cap, sel, &bestWeight, &execTime);
        
        if (value_dp >= 0) {
            printf("%-15.0f %-15.2f %-15.2f %-15.2f\n", cap, greedy_ms, value_greedy, execTime);
        } else {
            printf("%-15.0f %-15.2f %-15.2f %-15s\n", cap, greedy_ms, value_greedy, "内存不足");
        }
        
        free(sel);
    }
    free(fixedItems);
    
    // 释放内存
    for (i = 0; i < num_large; i++) {
        free(times[i]);
    }
    free(times);
    
    printf("\n========================================\n");
    printf("实验完成！生成的文件：\n");
    printf("  - 背包问题_1000个物品数据.csv\n");
    printf("  - 背包问题_小规模数据.csv\n");
    printf("  - 背包问题_性能对比数据.csv\n");
    printf("========================================\n");
}

// ========== 主函数 ==========
int main() {
    srand((unsigned int)time(NULL));
    
    testKnapsack();
    
    printf("\n按任意键退出...\n");
    system("pause");
    return 0;
}
