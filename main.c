#include <stdio.h>
#include <stdlib.h>
#include <limits.h>

#define MAX_JOBS 100
#define MAX_MACHINES 20
#define INF 1000000000

// структура для задания
typedef struct 
{
    int id;           // номер задания
    int t;            // время выполнения
    int cnt;          // сколько допустимых машин
    int ok[MAX_MACHINES]; // список допустимых машин
} Job;

// структура для решения
typedef struct {
    int where[MAX_JOBS];      // для каждого задания - какая машина
    int load[MAX_MACHINES];   // нагрузка на каждую машину
    int makespan;             // максимальная нагрузка
    char name[50];            // имя алгоритма
} Solution;

Job jobs[MAX_JOBS];
int n, m;

// максимум
int max(int a, int b) {
    return a > b ? a : b;
}

// считаем makespan
void compute_makespan(Solution *sol) 
{
    sol->makespan = 0;
    for (int i = 0; i < m; i++) 
    
{
        if (sol->load[i] > sol->makespan)
            sol->makespan = sol->load[i];
    }
}

// очищаем решение
void init_solution(Solution *sol, const char *name) 

{
    for (int i = 0; i < MAX_JOBS; i++)
        sol->where[i] = -1;
    for (int i = 0; i < MAX_MACHINES; i++)
        sol->load[i] = 0;
    sol->makespan = 0;
    
    int i = 0;
    while (name[i] != '\0' && i < 49) 
    {
        sol->name[i] = name[i];
        i++;
    }
    sol->name[i] = '\0';
}

// вывод решения
void print_solution(const Solution *sol) 
{
    printf("\n=== %s ===\n", sol->name);
    printf("Назначения:\n");
    for (int i = 0; i < n; i++)
        printf("  задание %d (t=%d) -> машина %d\n", i, jobs[i].t, sol->where[i]);
    printf("Нагрузка:\n");
    for (int i = 0; i < m; i++)
        printf("  машина %d: %d\n", i, sol->load[i]);
    printf("Makespan = %d\n", sol->makespan);
}

// копирование решения
void copy_solution(Solution *dest, const Solution *src) 
{
    for (int i = 0; i < n; i++)
        dest->where[i] = src->where[i];
    for (int i = 0; i < m; i++)
        dest->load[i] = src->load[i];
    dest->makespan = src->makespan;
}



// сравнение для сортировки по убыванию
int cmp_desc(const void *a, const void *b) {
    Job *ja = (Job*)a;
    Job *jb = (Job*)b;
    return jb->t - ja->t;
}

// ==================== 1. Simple Greedy ====================
// просто идем по заданиям по порядку, ставим на самую свободную машину
void simple_greedy(Solution *sol) 
{
    init_solution(sol, "Simple Greedy");
    
    for (int j = 0; j < n; j++) {
        int best = -1;
        int min_load = INF;
        for (int i = 0; i < jobs[j].cnt; i++) 
        {
            int m = jobs[j].ok[i];
            if (sol->load[m] < min_load) 
            {
                min_load = sol->load[m];
                best = m;
            }
        }

        if (best != -1) {
            sol->where[jobs[j].id] = best;
            sol->load[best] += jobs[j].t;
        }
    }
    compute_makespan(sol);
}

// ==================== 2. LPT Greedy ====================
// сортируем задания по убыванию, потом жадный алгоритм
void lpt_greedy(Solution *sol) {
    init_solution(sol, "LPT Greedy");
    
    Job sorted[MAX_JOBS];
    for (int i = 0; i < n; i++)
        sorted[i] = jobs[i];
    
    qsort(sorted, n, sizeof(Job), cmp_desc);
    
    for (int j = 0; j < n; j++) {
        int best = -1;
        int min_load = INF;
        
        for (int i = 0; i < sorted[j].cnt; i++) {
            int m = sorted[j].ok[i];
            if (sol->load[m] < min_load) {
                min_load = sol->load[m];
                best = m;
            }
        }
        
        if (best != -1) {
            sol->where[sorted[j].id] = best;
            sol->load[best] += sorted[j].t;
        }


    }

    compute_makespan(sol);
}

// ==================== 3. Multifit ====================
// проверяем, можно ли разместить все задания при ограничении C
int can_pack(int C) {
    int load[MAX_MACHINES] = {0};
    Job sorted[MAX_JOBS];


    
    for (int i = 0; i < n; i++)
        sorted[i] = jobs[i];
    qsort(sorted, n, sizeof(Job), cmp_desc);
    
    for (int j = 0; j < n; j++) 
    {
        int placed = 0;
        for (int i = 0; i < sorted[j].cnt; i++) 
        {
            int m = sorted[j].ok[i];
            if (load[m] + sorted[j].t <= C) 
            {
                load[m] += sorted[j].t;
                placed = 1;
                break;
            }
        }
        if (!placed) return 0;
    }
    return 1;
}




// бинарный поиск минимального makespan
void multifit(Solution *sol) {
    init_solution(sol, "Multifit");
    
    int max_job = 0, sum = 0;
    for (int i = 0; i < n; i++) 
    {
        sum += jobs[i].t;
        if (jobs[i].t > max_job) max_job = jobs[i].t;
    }
    
    int left = max_job, right = sum, best = right;
    while (left < right) {
        int mid = (left + right) / 2;
        if (can_pack(mid)) {
            best = mid;
            right = mid;
        } else {
            left = mid + 1;
        }
    }
    
    // берем LPT как конкретное назначение
    lpt_greedy(sol);
    printf("\n[Multifit] найденный makespan = %d\n", best);
}

// ==================== 4. LP + Local Search ====================
// 2-приближение (Shmoys-Tardos)
void lp_approximation(Solution *sol) {
    init_solution(sol, "LP Approximation");
    
    Job sorted[MAX_JOBS];
    for (int i = 0; i < n; i++)
        sorted[i] = jobs[i];
    qsort(sorted, n, sizeof(Job), cmp_desc);
    
    for (int j = 0; j < n; j++) {
        int best = -1;
        int best_val = INF;
        
        for (int i = 0; i < sorted[j].cnt; i++) {
            int m = sorted[j].ok[i];
            int new_load = sol->load[m] + sorted[j].t;
            if (new_load < best_val) {
                best_val = new_load;
                best = m;
            }
        }
        
        if (best != -1) {
            sol->where[sorted[j].id] = best;
            sol->load[best] += sorted[j].t;
        }
    }
    compute_makespan(sol);
}

// локальный поиск - пытаемся перекинуть задания с самой загруженной машины
void local_search(Solution *sol) 
{
    int improved = 1;
    
    while (improved) {
        improved = 0;
        compute_makespan(sol);
        
        // ищем самую загруженную машину
        int busy = -1;
        for (int i = 0; i < m; i++) {
            if (sol->load[i] == sol->makespan) 
            
            {
                busy = i;
                break;
            }
        }
        if (busy == -1) break;
        
        // пробуем перекинуть задания
        for (int j = 0; j < n; j++) {
            if (sol->where[j] != busy) continue;
            
            for (int k = 0; k < jobs[j].cnt; k++) {
                int to = jobs[j].ok[k];
                if (to == busy) continue;
                
                int old_busy = sol->load[busy];
                int old_to = sol->load[to];
                
                sol->load[busy] -= jobs[j].t;
                sol->load[to] += jobs[j].t;
                compute_makespan(sol);
                
                if (sol->makespan < old_busy) {
                    sol->where[j] = to;
                    improved = 1;
                    break;
                } else {
                    sol->load[busy] = old_busy;
                    sol->load[to] = old_to;
                }
            }
            if (improved) break;
        }
    }
    compute_makespan(sol);
}

// ==================== Сравнение ====================
void compare_all() {
    Solution s[5];
    printf("СРАВНЕНИЕ АЛГОРИТМОВ\n");
    
    simple_greedy(&s[0]);
    lpt_greedy(&s[1]);
    multifit(&s[2]);
    lp_approximation(&s[3]);
    
    copy_solution(&s[4], &s[3]);
    local_search(&s[4]);
    
    // ищем лучший результат
    int best = INF;
    for (int i = 0; i < 5; i++)
        if (s[i].makespan < best) best = s[i].makespan;
    
    printf("\n%-25s %10s %10s\n", "Алгоритм", "Makespan", "Отношение");
    printf("------------------------------------------------\n");
    for (int i = 0; i < 5; i++) {
        printf("%-25s %8d %12.3f\n", 
               s[i].name, s[i].makespan, (double)s[i].makespan / best);
    }
    
    for (int i = 0; i < 5; i++)
        print_solution(&s[i]);
}

// ==================== Ввод данных ====================
int read_data(const char *filename) {
    FILE *f = stdin;
    if (filename != NULL) {
        f = fopen(filename, "r");
        if (!f) return 0;
    }
    
    fscanf(f, "%d %d", &n, &m);
    
    for (int i = 0; i < n; i++) {
        jobs[i].id = i;
        fscanf(f, "%d %d", &jobs[i].t, &jobs[i].cnt);
        for (int j = 0; j < jobs[i].cnt; j++)
            fscanf(f, "%d", &jobs[i].ok[j]);
    }
    
    if (f != stdin) fclose(f);
    return 1;
}

// тестовый пример
void default_test() 
{
    printf("Используем тестовый пример\n");
    n = 8; m = 3;
    
    jobs[0] = (Job){0, 9, 2, {0, 1}};
    jobs[1] = (Job){1, 7, 2, {1, 2}};
    jobs[2] = (Job){2, 6, 2, {0, 2}};
    jobs[3] = (Job){3, 5, 3, {0, 1, 2}};
    jobs[4] = (Job){4, 4, 1, {1}};
    jobs[5] = (Job){5, 3, 2, {0, 2}};
    jobs[6] = (Job){6, 2, 3, {0, 1, 2}};
    jobs[7] = (Job){7, 8, 2, {1, 2}};
}

// ==================== main ====================
int main(int argc, char *argv[]) {
    printf("\nОбобщенная задача распределения нагрузки\n");
    
    if (argc > 1) {
        if (!read_data(argv[1]))
            default_test();
    } else {
        default_test();
    }
    
    printf("Заданий: %d, Машин: %d\n", n, m);
    for (int i = 0; i < n; i++) {
        printf("Задание %d: t=%d, машины: ", i, jobs[i].t);
        for (int j = 0; j < jobs[i].cnt; j++)
            printf("%d ", jobs[i].ok[j]);
        printf("\n");
    }
    
    compare_all();
    
    return 0;
}