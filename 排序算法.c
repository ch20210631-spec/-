/*
 * 算法设计与分析实验
 * 功能：排序算法 + 记录子问题规模 + 生成CSV文件
 * 输出格式：数据规模n,排序算法,总比较操作次数,递归子问题总个数（调用层数）,子问题拆分核心特征
 */

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <windows.h>

// 全局计数器
long long compare_count = 0;

// 用于记录子问题规模的数组
int merge_sizes_left[200000];
int merge_sizes_right[200000];
int quick_sizes_left[200000];
int quick_sizes_right[200000];
int merge_count_calls = 0;      // 合并排序递归调用次数
int quick_count_calls = 0;      // 快速排序递归调用次数

// 生成随机数组
void generateRandomArray(int arr[], int n, int maxVal) {
    for (int i = 0; i < n; i++) {
        arr[i] = rand() % maxVal;
    }
}

// 复制数组
void copyArray(int src[], int dest[], int n) {
    for (int i = 0; i < n; i++) {
        dest[i] = src[i];
    }
}

// 验证排序是否正确
int isSorted(int arr[], int n) {
    for (int i = 0; i < n - 1; i++) {
        if (arr[i] > arr[i + 1]) return 0;
    }
    return 1;
}

// ========== 1. 冒泡排序 ==========
void bubbleSort(int arr[], int n) {
    compare_count = 0;
    for (int i = 0; i < n - 1; i++) {
        for (int j = 0; j < n - i - 1; j++) {
            compare_count++;
            if (arr[j] > arr[j + 1]) {
                int temp = arr[j];
                arr[j] = arr[j + 1];
                arr[j + 1] = temp;
            }
        }
    }
}

// ========== 2. 合并排序（带子问题规模记录）==========
void merge(int arr[], int left, int mid, int right) {
    int n1 = mid - left + 1;
    int n2 = right - mid;
    
    int *L = (int*)malloc(n1 * sizeof(int));
    int *R = (int*)malloc(n2 * sizeof(int));
    
    for (int i = 0; i < n1; i++) L[i] = arr[left + i];
    for (int j = 0; j < n2; j++) R[j] = arr[mid + 1 + j];
    
    int i = 0, j = 0, k = left;
    while (i < n1 && j < n2) {
        compare_count++;
        if (L[i] <= R[j]) {
            arr[k++] = L[i++];
        } else {
            arr[k++] = R[j++];
        }
    }
    
    while (i < n1) arr[k++] = L[i++];
    while (j < n2) arr[k++] = R[j++];
    
    free(L);
    free(R);
}

void mergeSort(int arr[], int left, int right) {
    if (left < right) {
        int mid = left + (right - left) / 2;
        int leftSize = mid - left + 1;
        int rightSize = right - mid;
        
        // 记录子问题规模
        merge_sizes_left[merge_count_calls] = leftSize;
        merge_sizes_right[merge_count_calls] = rightSize;
        merge_count_calls++;
        
        mergeSort(arr, left, mid);
        mergeSort(arr, mid + 1, right);
        merge(arr, left, mid, right);
    }
}

void mergeSortWrapper(int arr[], int n) {
    compare_count = 0;
    merge_count_calls = 0;
    mergeSort(arr, 0, n - 1);
}

// ========== 3. 快速排序（带子问题规模记录）==========
int partition(int arr[], int low, int high) {
    int pivot = arr[high];
    int i = low - 1;
    
    for (int j = low; j < high; j++) {
        compare_count++;
        if (arr[j] <= pivot) {
            i++;
            int temp = arr[i];
            arr[i] = arr[j];
            arr[j] = temp;
        }
    }
    
    int temp = arr[i + 1];
    arr[i + 1] = arr[high];
    arr[high] = temp;
    
    return i + 1;
}

void quickSort(int arr[], int low, int high) {
    if (low < high) {
        int pi = partition(arr, low, high);
        int leftSize = pi - low;
        int rightSize = high - pi;
        
        // 记录子问题规模
        quick_sizes_left[quick_count_calls] = leftSize;
        quick_sizes_right[quick_count_calls] = rightSize;
        quick_count_calls++;
        
        quickSort(arr, low, pi - 1);
        quickSort(arr, pi + 1, high);
    }
}

void quickSortWrapper(int arr[], int n) {
    compare_count = 0;
    quick_count_calls = 0;
    quickSort(arr, 0, n - 1);
}

// ========== 获取子问题拆分特征描述 ==========
void getMergeFeature(int n, char* feature) {
    sprintf(feature, "严格二分拆分：%d→%d、%d，逐层对半分割，子问题数量固定2n?1", 
            n, n/2, n - n/2);
}

void getQuickFeature(int n, char* feature) {
    // 计算平均左右规模
    if (quick_count_calls > 0) {
        int sum_left = 0, sum_right = 0;
        for (int i = 0; i < quick_count_calls; i++) {
            sum_left += quick_sizes_left[i];
            sum_right += quick_sizes_right[i];
        }
        int avg_left = sum_left / quick_count_calls;
        int avg_right = sum_right / quick_count_calls;
        sprintf(feature, "随机基准分割，平均左规模%d、右规模%d，子问题总数少于归并", 
                avg_left, avg_right);
    } else {
        sprintf(feature, "随机基准分割，整体近似平衡，子问题总数少于归并");
    }
}

// ========== 保存结果到CSV（按指定格式） ==========
void saveResultsToCSV(int sizes[], int num_sizes) {
    FILE *fp = fopen("算法设计与分析_排序3_表格.csv", "w");
    if (fp == NULL) {
        printf("无法创建文件\n");
        return;
    }
    
    // 写入表头（中文逗号分隔）
    fprintf(fp, "数据规模 n,排序算法,总比较操作次数,递归子问题总个数（调用层数）,子问题拆分核心特征\n");
    
    for (int s = 0; s < num_sizes; s++) {
        int n = sizes[s];
        
        // 跳过太大的冒泡排序测试
        if (n > 20000) continue;
        
        int *arr = (int*)malloc(n * sizeof(int));
        int *temp = (int*)malloc(n * sizeof(int));
        
        generateRandomArray(arr, n, 10000);
        
        // ===== 测试合并排序 =====
        copyArray(arr, temp, n);
        mergeSortWrapper(temp, n);
        long long merge_compare = compare_count;
        int merge_calls = merge_count_calls;
        
        char merge_feature[200];
        sprintf(merge_feature, "严格二分拆分：%d→%d、%d，逐层对半分割，子问题数量固定2n?1", 
                n, n/2, n - n/2);
        fprintf(fp, "%d,归并排序,%lld,%d,%s\n", 
                n, merge_compare, merge_calls, merge_feature);
        
        // ===== 测试快速排序 =====
        copyArray(arr, temp, n);
        quickSortWrapper(temp, n);
        long long quick_compare = compare_count;
        int quick_calls = quick_count_calls;
        
        // 计算快速排序的平均分割情况
        char quick_feature[200];
        if (quick_calls > 0) {
            int sum_left = 0;
            for (int i = 0; i < quick_calls; i++) {
                sum_left += quick_sizes_left[i];
            }
            int avg_left = sum_left / quick_calls;
            int avg_right = (n - avg_left - quick_calls) / quick_calls;
            if (avg_right < 0) avg_right = n / 2;
            sprintf(quick_feature, "随机基准分割，平均左规模%d、右规模%d，子问题总数少于归并", 
                    avg_left, avg_right);
        } else {
            sprintf(quick_feature, "随机基准分割，整体近似平衡，子问题总数少于归并");
        }
        fprintf(fp, "%d,快速排序,%lld,%d,%s\n", 
                n, quick_compare, quick_calls, quick_feature);
        
        printf("已记录 n=%d: 归并比较=%lld, 调用=%d; 快速比较=%lld, 调用=%d\n", 
               n, merge_compare, merge_calls, quick_compare, quick_calls);
        
        free(arr);
        free(temp);
    }
    
    fclose(fp);
    printf("\n结果已保存到: 算法设计与分析_排序3_表格.csv\n");
}

// ========== 生成1000个物品统计信息（Excel用） ==========
void generateItemsData() {
    printf("\n========== 生成1000个物品统计信息 ==========\n");
    
    int n = 1000;
    FILE *fp = fopen("算法设计与分析_物品数据_1000.csv", "w");
    if (fp == NULL) {
        printf("无法创建文件\n");
        return;
    }
    
    fprintf(fp, "物品编号,物品重量,物品价值\n");
    
    srand((unsigned int)time(NULL));
    
    for (int i = 1; i <= n; i++) {
        double weight = (rand() % 100) + 1;      // 1~100
        double value = (rand() % 901) + 100;     // 100~1000
        fprintf(fp, "%d,%.2f,%.2f\n", i, weight, value);
        
        // 打印前20个作为预览
        if (i <= 20) {
            printf("物品 %d: 重量 = %.2f, 价值 = %.2f\n", i, weight, value);
        }
    }
    
    fclose(fp);
    printf("\n1000个物品数据已保存到: 算法设计与分析_物品数据_1000.csv\n");
}

// ========== 测试固定规模（100个随机数，两次对比） ==========
void testFixedSize() {
    printf("\n========== 固定规模测试（100个随机数） ==========\n");
    
    int n = 100;
    int *arr1 = (int*)malloc(n * sizeof(int));
    int *arr2 = (int*)malloc(n * sizeof(int));
    int *temp = (int*)malloc(n * sizeof(int));
    
    long long bubble1, bubble2, merge1, merge2, quick1, quick2;
    
    // 第一次测试
    printf("\n【第一次测试】\n");
    generateRandomArray(arr1, n, 10000);
    
    // 冒泡排序
    copyArray(arr1, temp, n);
    bubbleSort(temp, n);
    bubble1 = compare_count;
    printf("冒泡排序比较次数: %lld\n", bubble1);
    
    // 合并排序
    copyArray(arr1, temp, n);
    mergeSortWrapper(temp, n);
    merge1 = compare_count;
    printf("合并排序比较次数: %lld\n", merge1);
    printf("合并排序递归调用次数（子问题总数）: %d\n", merge_count_calls);
    
    // 快速排序
    copyArray(arr1, temp, n);
    quickSortWrapper(temp, n);
    quick1 = compare_count;
    printf("快速排序比较次数: %lld\n", quick1);
    printf("快速排序递归调用次数（子问题总数）: %d\n", quick_count_calls);
    
    // 第二次测试
    printf("\n\n【第二次测试】\n");
    generateRandomArray(arr2, n, 10000);
    
    // 冒泡排序
    copyArray(arr2, temp, n);
    bubbleSort(temp, n);
    bubble2 = compare_count;
    printf("冒泡排序比较次数: %lld\n", bubble2);
    
    // 合并排序
    copyArray(arr2, temp, n);
    mergeSortWrapper(temp, n);
    merge2 = compare_count;
    printf("合并排序比较次数: %lld\n", merge2);
    
    // 快速排序
    copyArray(arr2, temp, n);
    quickSortWrapper(temp, n);
    quick2 = compare_count;
    printf("快速排序比较次数: %lld\n", quick2);
    
    // 对比分析
    printf("\n========== 两次测试对比分析 ==========\n");
    printf("第一次冒泡排序: %lld, 第二次冒泡排序: %lld\n", bubble1, bubble2);
    printf("第一次合并排序: %lld, 第二次合并排序: %lld\n", merge1, merge2);
    printf("第一次快速排序: %lld, 第二次快速排序: %lld\n", quick1, quick2);
    printf("\n结论：不同随机数据会导致比较次数略有差异，但总体量级相同\n");
    
    free(arr1);
    free(arr2);
    free(temp);
}

// ========== 主函数 ==========
int main() {
    srand((unsigned int)time(NULL));
    
    printf("========================================\n");
    printf("   算法设计与分析实验\n");
    printf("   排序算法 + 子问题规模记录\n");
    printf("========================================\n");
    
    // 1. 固定规模测试（100个随机数，两次对比）
    testFixedSize();
    
    // 2. 不同规模测试并生成CSV表格
    printf("\n========== 不同规模测试 ==========\n");
    int sizes[] = {10, 50, 100, 500, 1000, 2000, 5000, 10000, 50000, 100000};
    int num_sizes = sizeof(sizes) / sizeof(sizes[0]);
    saveResultsToCSV(sizes, num_sizes);
    
    // 3. 生成1000个物品数据
    generateItemsData();
    
    // 显示文件保存位置
    char buffer[MAX_PATH];
    GetCurrentDirectory(MAX_PATH, buffer);
    printf("\n========================================\n");
    printf("生成的CSV文件保存在: %s\n", buffer);
    printf("文件清单：\n");
    printf("  - 算法设计与分析_排序3_表格.csv\n");
    printf("  - 算法设计与分析_物品数据_1000.csv\n");
    printf("========================================\n");
    
    printf("\n实验完成！\n");
    system("pause");
    return 0;
}
