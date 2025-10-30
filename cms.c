/*
 * cms.c - Implementation for the Class Management System (CMS)
 *
 * Provides a tiny in-memory DB with file-backed persistence. Records are stored
 * in a dynamic array; read/write use a simple pipe-separated text format.
 */

#include "cms.h"
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* Ensure the DB has capacity for at least one more record. */
static void ensure_capacity(DB *db) {
    if (db->capacity == 0) {
        db->capacity = 8;
        db->data = malloc(db->capacity * sizeof(Student));
    } else if (db->size >= db->capacity) {
        db->capacity *= 2;
        db->data = realloc(db->data, db->capacity * sizeof(Student));
    }
}

/* Initialize DB object to empty state. */
void db_init(DB *db) {
    db->data = NULL;
    db->size = 0;
    db->capacity = 0;
    db->filename[0] = '\0';
    db->modified = 0;
}

/* Free DB resources. Safe to call multiple times. */
void db_free(DB *db) {
    if (db->data) free(db->data);
    db->data = NULL;
    db->size = db->capacity = 0;
}

/* File format: id|name|programme|mark\n
 * Returns 0 on success, -1 on file error.
 */
int db_load(DB *db, const char *filename) {
    FILE *f = fopen(filename, "r");
    if (!f) return -1;
    db_free(db);
    db_init(db);
    strncpy(db->filename, filename, sizeof(db->filename)-1);
    db->filename[sizeof(db->filename)-1] = '\0';

    char line[512];
    while (fgets(line, sizeof(line), f)) {
        /* remove trailing newline */
        char *p = strchr(line, '\n'); if (p) *p = '\0';

        /* parse pipe-separated tokens */
        char *tok = strtok(line, "|");
        if (!tok) continue;
        Student s = {0};
        s.id = atoi(tok);

        tok = strtok(NULL, "|"); if (!tok) continue;
        strncpy(s.name, tok, NAME_LEN-1); s.name[NAME_LEN-1] = '\0';

        tok = strtok(NULL, "|"); if (!tok) continue;
        strncpy(s.programme, tok, PROG_LEN-1); s.programme[PROG_LEN-1] = '\0';

        tok = strtok(NULL, "|"); if (!tok) continue;
        s.mark = (float)atof(tok);

        ensure_capacity(db);
        db->data[db->size++] = s;
    }
    fclose(f);
    db->modified = 0;
    return 0;
}

/* Save DB contents to file. If filename is NULL or empty the last opened filename
 * (db->filename) is used. Returns 0 on success, -1 on write error, -2 when no
 * filename is known.
 */
int db_save(DB *db, const char *filename) {
    const char *fname = (filename && filename[0]) ? filename : db->filename;
    if (!fname || !fname[0]) return -2;
    FILE *f = fopen(fname, "w");
    if (!f) return -1;
    for (size_t i=0;i<db->size;i++) {
        Student *s = &db->data[i];
        fprintf(f, "%d|%s|%s|%.2f\n", s->id, s->name, s->programme, s->mark);
    }
    fclose(f);
    db->modified = 0;
    strncpy(db->filename, fname, sizeof(db->filename)-1);
    db->filename[sizeof(db->filename)-1] = '\0';
    return 0;
}

/* Return 1 if ID exists, 0 otherwise. */
int db_has_id(DB *db, int id) {
    for (size_t i=0;i<db->size;i++) if (db->data[i].id == id) return 1;
    return 0;
}

/* Insert a new record. Prevent duplicates. Returns 0 on success; -2 if duplicate. */
int db_insert(DB *db, const Student *s) {
    if (db_has_id(db, s->id)) return -2; /* duplicate */
    ensure_capacity(db);
    db->data[db->size++] = *s;
    db->modified = 1;
    return 0;
}

/* Find record by id; return pointer into the DB array or NULL if not found. */
Student* db_find(DB *db, int id) {
    for (size_t i=0;i<db->size;i++) if (db->data[i].id == id) return &db->data[i];
    return NULL;
}

/* Update record with id; returns 0 on success, -1 if not found. */
int db_update(DB *db, int id, const Student *newv) {
    Student *s = db_find(db, id);
    if (!s) return -1;
    *s = *newv;
    db->modified = 1;
    return 0;
}

/* Delete record by id; returns 0 on success, -1 if not found. */
int db_delete(DB *db, int id) {
    size_t idx = (size_t)-1;
    for (size_t i=0;i<db->size;i++) if (db->data[i].id == id) { idx = i; break; }
    if (idx == (size_t)-1) return -1;
    /* shift elements down */
    for (size_t i=idx;i+1<db->size;i++) db->data[i] = db->data[i+1];
    db->size--;
    db->modified = 1;
    return 0;
}

/* Sorting comparators used with qsort */
static int cmp_id_asc(const void *a, const void *b) {
    const Student *x = a, *y = b; return (x->id - y->id);
}
static int cmp_id_desc(const void *a, const void *b) { return cmp_id_asc(b,a); }
static int cmp_mark_asc(const void *a, const void *b) {
    const Student *x = a, *y = b; if (x->mark < y->mark) return -1; if (x->mark > y->mark) return 1; return 0;
}
static int cmp_mark_desc(const void *a, const void *b) { return cmp_mark_asc(b,a); }

/* Print all records. sort_by may be "ID" or "MARK" (case-insensitive). order may be "ASC" or "DESC" */
void db_show_all(DB *db, const char *sort_by, const char *order) {
    if (db->size == 0) { printf("No records.\n"); return; }
    /* make a copy for sorting so we don't mutate the DB order */
    Student *arr = malloc(db->size * sizeof(Student));
    memcpy(arr, db->data, db->size * sizeof(Student));
    int asc = 1;
    if (order && strcasecmp(order, "DESC") == 0) asc = 0;
    if (sort_by && strcasecmp(sort_by, "ID") == 0) {
        qsort(arr, db->size, sizeof(Student), asc ? cmp_id_asc : cmp_id_desc);
    } else if (sort_by && strcasecmp(sort_by, "MARK") == 0) {
        qsort(arr, db->size, sizeof(Student), asc ? cmp_mark_asc : cmp_mark_desc);
    }
    printf("ID | Name | Programme | Mark\n");
    printf("-----------------------------------------------\n");
    for (size_t i=0;i<db->size;i++) {
        Student *s = &arr[i];
        printf("%d | %s | %s | %.2f\n", s->id, s->name, s->programme, s->mark);
    }
    free(arr);
}

/* Print summary statistics: total, average, highest and lowest (with names). */
void db_stats(DB *db) {
    if (db->size == 0) { printf("No records.\n"); return; }
    int total = (int)db->size;
    double sum = 0.0;
    float hi = db->data[0].mark, lo = db->data[0].mark;
    size_t hi_idx = 0, lo_idx = 0;
    for (size_t i=0;i<db->size;i++) {
        float m = db->data[i].mark; sum += m;
        if (m > hi) { hi = m; hi_idx = i; }
        if (m < lo) { lo = m; lo_idx = i; }
    }
    printf("Total students: %d\n", total);
    printf("Average mark: %.2f\n", sum/total);
    printf("Highest mark: %.2f (ID: %d, Name: %s)\n", hi, db->data[hi_idx].id, db->data[hi_idx].name);
    printf("Lowest mark: %.2f (ID: %d, Name: %s)\n", lo, db->data[lo_idx].id, db->data[lo_idx].name);
}

/* Team feature: show top N students by mark (descending). */
void db_show_top_n(DB *db, int n) {
    if (db->size == 0) { printf("No records.\n"); return; }
    if (n <= 0) { printf("N must be positive.\n"); return; }
    Student *arr = malloc(db->size * sizeof(Student));
    memcpy(arr, db->data, db->size * sizeof(Student));
    qsort(arr, db->size, sizeof(Student), cmp_mark_desc);
    if ((size_t)n > db->size) n = (int)db->size;
    printf("Top %d students by mark:\n", n);
    for (int i=0;i<n;i++) {
        Student *s = &arr[i];
        printf("%d. %s (ID: %d) - %.2f\n", i+1, s->name, s->id, s->mark);
    }
    free(arr);
}

