
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_LINE   2048
#define MAX_ROWS   120000
#define MAX_KEYS   50000
#define KEY_LEN    128

typedef struct {
    char date[16];
    int product_id;
    char product_name[KEY_LEN];
    char category[KEY_LEN];
    char subcategory[KEY_LEN];
    double unit_price;
    int quantity_sold;
    char country[KEY_LEN];
    char city[KEY_LEN];
    double revenue;
} Row;

typedef struct {
    char key[KEY_LEN];
    double value;
} Pair;

typedef struct {
    char key1[KEY_LEN];
    char key2[KEY_LEN];
    double value;
} Pair2;

static Row* rows;
static int nrows;

static int read_csv(const char* path) {
    FILE* f = fopen(path, "r");
    if (!f) {
        fprintf(stderr, "Eroare: nu s-a putut deschide %s\n", path);
        return -1;
    }
    rows = (Row*)malloc(MAX_ROWS * sizeof(Row));
    if (!rows) {
        fclose(f);
        return -1;
    }
    char buf[MAX_LINE];
    if (!fgets(buf, sizeof(buf), f)) {
        fclose(f);
        free(rows);
        return -1;
    }
    nrows = 0;
    while (nrows < MAX_ROWS && fgets(buf, sizeof(buf), f)) {
        int y, m, d, pid, qty;
        double price;
        char name[KEY_LEN], cat[KEY_LEN], sub[KEY_LEN], country[KEY_LEN], city[KEY_LEN];
        if (sscanf(buf, "%d-%d-%d,%d,%127[^,],%127[^,],%127[^,],%lf,%d,%127[^,],%127[^\r\n]",
                   &y, &m, &d, &pid, name, cat, sub, &price, &qty, country, city) >= 11) {
            sprintf(rows[nrows].date, "%04d-%02d", y, m);
            rows[nrows].product_id = pid;
            strncpy(rows[nrows].product_name, name, KEY_LEN - 1);
            rows[nrows].product_name[KEY_LEN - 1] = '\0';
            strncpy(rows[nrows].category, cat, KEY_LEN - 1);
            rows[nrows].category[KEY_LEN - 1] = '\0';
            strncpy(rows[nrows].subcategory, sub, KEY_LEN - 1);
            rows[nrows].subcategory[KEY_LEN - 1] = '\0';
            rows[nrows].unit_price = price;
            rows[nrows].quantity_sold = qty;
            strncpy(rows[nrows].country, country, KEY_LEN - 1);
            rows[nrows].country[KEY_LEN - 1] = '\0';
            strncpy(rows[nrows].city, city, KEY_LEN - 1);
            rows[nrows].city[KEY_LEN - 1] = '\0';
            rows[nrows].revenue = price * qty;
            nrows++;
        }
    }
    fclose(f);
    return nrows;
}

static int cmp_pair_desc(const void* a, const void* b) {
    double va = ((const Pair*)a)->value;
    double vb = ((const Pair*)b)->value;
    return va > vb ? -1 : (va < vb ? 1 : 0);
}

static void analiza1_venit_lunar(void) {
    Pair by_month[24];
    int n = 0;
    for (int i = 0; i < nrows; i++) {
        int j;
        for (j = 0; j < n; j++)
            if (strcmp(by_month[j].key, rows[i].date) == 0) break;
        if (j == n) {
            strcpy(by_month[n].key, rows[i].date);
            by_month[n].value = 0;
            n++;
            if (n >= 24) break;
        }
        for (j = 0; j < n; j++)
            if (strcmp(by_month[j].key, rows[i].date) == 0) {
                by_month[j].value += rows[i].revenue;
                break;
            }
    }
    Pair final[24];
    int nf = 0;
    for (int i = 0; i < nrows; i++) {
        int j;
        for (j = 0; j < nf; j++)
            if (strcmp(final[j].key, rows[i].date) == 0) break;
        if (j == nf) {
            strcpy(final[nf].key, rows[i].date);
            final[nf].value = 0;
            nf++;
            if (nf >= 24) break;
        }
    }
    for (int i = 0; i < nf; i++)
        for (int k = 0; k < nrows; k++)
            if (strcmp(final[i].key, rows[k].date) == 0)
                final[i].value += rows[k].revenue;
    for (int i = 0; i < nf - 1; i++)
        for (int j = i + 1; j < nf; j++)
            if (strcmp(final[i].key, final[j].key) > 0) {
                Pair t = final[i];
                final[i] = final[j];
                final[j] = t;
            }
    printf("\n=== 1. VENIT TOTAL PE LUNA ===\n");
    for (int i = 0; i < nf; i++)
        printf("  %s: %.2f\n", final[i].key, final[i].value);
}

static void analiza2_top5_produse(void) {
    Pair* by_product = (Pair*)calloc(MAX_KEYS, sizeof(Pair));
    int n = 0;
    for (int i = 0; i < nrows; i++) {
        int j;
        for (j = 0; j < n; j++)
            if (strcmp(by_product[j].key, rows[i].product_name) == 0) break;
        if (j == n) {
            strncpy(by_product[n].key, rows[i].product_name, KEY_LEN - 1);
            by_product[n].key[KEY_LEN - 1] = '\0';
            by_product[n].value = 0;
            n++;
            if (n >= MAX_KEYS) break;
        }
        for (j = 0; j < n; j++)
            if (strcmp(by_product[j].key, rows[i].product_name) == 0) {
                by_product[j].value += rows[i].revenue;
                break;
            }
    }
    qsort(by_product, n, sizeof(Pair), cmp_pair_desc);
    printf("\n=== 2. TOP 5 PRODUSE DUPA VENIT ===\n");
    for (int i = 0; i < 5 && i < n; i++)
        printf("  %d. %s: %.2f\n", i + 1, by_product[i].key, by_product[i].value);
    free(by_product);
}
static void analiza3_categorii(void) {
    Pair by_cat[2048];
    int n = 0;
    for (int i = 0; i < nrows; i++) {
        int j;
        for (j = 0; j < n; j++)
            if (strcmp(by_cat[j].key, rows[i].category) == 0) break;
        if (j == n) {
            strncpy(by_cat[n].key, rows[i].category, KEY_LEN - 1);
            by_cat[n].key[KEY_LEN - 1] = '\0';
            by_cat[n].value = 0;
            n++;
            if (n >= 2048) break;
        }
        for (j = 0; j < n; j++)
            if (strcmp(by_cat[j].key, rows[i].category) == 0) {
                by_cat[j].value += rows[i].revenue;
                break;
            }
    }
    qsort(by_cat, n, sizeof(Pair), cmp_pair_desc);
    double total = 0;
    for (int i = 0; i < n; i++) total += by_cat[i].value;
    printf("\n=== 3. DISTRIBUTIE VANZARI PE CATEGORII ===\n");
    for (int i = 0; i < n; i++)
        printf("  %s: %.2f (%.1f%%)\n", by_cat[i].key, by_cat[i].value,
               total > 0 ? 100.0 * by_cat[i].value / total : 0);
}

static void analiza4_orase_per_tara(void) {
    Pair2* cc = (Pair2*)malloc(MAX_KEYS * sizeof(Pair2));
    int n = 0;
    for (int i = 0; i < nrows; i++) {
        int j;
        for (j = 0; j < n; j++)
            if (strcmp(cc[j].key1, rows[i].country) == 0 &&
                strcmp(cc[j].key2, rows[i].city) == 0)
                break;
        if (j == n) {
            strncpy(cc[n].key1, rows[i].country, KEY_LEN - 1);
            cc[n].key1[KEY_LEN - 1] = '\0';
            strncpy(cc[n].key2, rows[i].city, KEY_LEN - 1);
            cc[n].key2[KEY_LEN - 1] = '\0';
            cc[n].value = 0;
            n++;
            if (n >= MAX_KEYS) break;
        }
        for (j = 0; j < n; j++)
            if (strcmp(cc[j].key1, rows[i].country) == 0 &&
                strcmp(cc[j].key2, rows[i].city) == 0) {
                cc[j].value += rows[i].revenue;
                break;
            }
    }
    for (int i = 0; i < n - 1; i++)
        for (int j = i + 1; j < n; j++)
            if (strcmp(cc[i].key1, cc[j].key1) > 0) {
                Pair2 t = cc[i];
                cc[i] = cc[j];
                cc[j] = t;
            }
    char last_country[KEY_LEN] = "";
    double max_val = 0;
    char best_city[KEY_LEN] = "";
    printf("\n=== 4. ORAS CU CELE MAI MARI VANZARI PENTRU FIECARE TARA ===\n");
    for (int i = 0; i < n; i++) {
        if (strcmp(cc[i].key1, last_country) != 0) {
            if (last_country[0])
                printf("  %s -> %s: %.2f\n", last_country, best_city, max_val);
            strcpy(last_country, cc[i].key1);
            strcpy(best_city, cc[i].key2);
            max_val = cc[i].value;
        } else if (cc[i].value > max_val) {
            strcpy(best_city, cc[i].key2);
            max_val = cc[i].value;
        }
    }
    if (last_country[0])
        printf("  %s -> %s: %.2f\n", last_country, best_city, max_val);
    free(cc);
}

static void analiza5_tendinte_subcategorii(void) {
    Pair2* by_sub_month = (Pair2*)malloc(8000 * sizeof(Pair2));
    if (!by_sub_month) return;
    int n = 0;
    for (int i = 0; i < nrows && n < 8000; i++) {
        int j;
        for (j = 0; j < n; j++)
            if (strcmp(by_sub_month[j].key1, rows[i].subcategory) == 0 &&
                strcmp(by_sub_month[j].key2, rows[i].date) == 0)
                break;
        if (j == n) {
            strncpy(by_sub_month[n].key1, rows[i].subcategory, KEY_LEN - 1);
            strncpy(by_sub_month[n].key2, rows[i].date, KEY_LEN - 1);
            by_sub_month[n].value = 0;
            n++;
        }
        for (j = 0; j < n; j++)
            if (strcmp(by_sub_month[j].key1, rows[i].subcategory) == 0 &&
                strcmp(by_sub_month[j].key2, rows[i].date) == 0) {
                by_sub_month[j].value += rows[i].revenue;
                break;
            }
    }
    for (int i = 0; i < n - 1; i++)
        for (int j = i + 1; j < n; j++) {
            int c1 = strcmp(by_sub_month[i].key1, by_sub_month[j].key1);
            if (c1 > 0 || (c1 == 0 && strcmp(by_sub_month[i].key2, by_sub_month[j].key2) > 0)) {
                Pair2 t = by_sub_month[i];
                by_sub_month[i] = by_sub_month[j];
                by_sub_month[j] = t;
            }
        }
    printf("\n=== 5. TENDINTE LUNARE PE SUBCATEGORII (primele 5 subcategorii) ===\n");
    char last_sub[KEY_LEN] = "";
    int count_sub = 0;
    for (int i = 0; i < n; i++) {
        if (strcmp(by_sub_month[i].key1, last_sub) != 0) {
            if (count_sub >= 5) continue; /* afisam doar primele 5 subcategorii */
            strcpy(last_sub, by_sub_month[i].key1);
            count_sub++;
            printf("\n  Subcategorie: %s\n", last_sub);
        }
        if (count_sub <= 5 && strcmp(by_sub_month[i].key1, last_sub) == 0)
            printf("    %s: %.2f\n", by_sub_month[i].key2, by_sub_month[i].value);
    }
    free(by_sub_month);
}

int main(int argc, char** argv) {
    const char* path = (argc > 1) ? argv[1] : "C:\\Users\\alexz\\Downloads\\sales.csv";
    printf("Incarcare date din: %s\n", path);
    if (read_csv(path) <= 0) {
        fprintf(stderr, "Nu s-au putut citi datele.\n");
        return 1;
    }
    printf("Randuri incarcate: %d\n", nrows);

    analiza1_venit_lunar();
    analiza2_top5_produse();
    analiza3_categorii();
    analiza4_orase_per_tara();
    analiza5_tendinte_subcategorii();

    printf("\n--- Gata ---\n");
    free(rows);
    return 0;
}
