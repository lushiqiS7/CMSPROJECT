/*
 * cms.h - Header for Class Management System (CMS)
 *
 * Data model: single table StudentRecords stored in a text file with the format:
 *    ID|Name|Programme|Mark
 *
 * This header exposes a tiny in-memory DB API used by the CLI in main.c.
 */

#ifndef CMS_H
#define CMS_H

#include <stdio.h>
#include <stddef.h>

#define NAME_LEN 100
#define PROG_LEN 100

/* Student record (single row in the DB) */
typedef struct {
    int id;                       /* numeric student ID */
    char name[NAME_LEN];          /* student name (null-terminated) */
    char programme[PROG_LEN];     /* programme name (null-terminated) */
    float mark;                   /* numeric mark */
} Student;

/* In-memory DB container */
typedef struct {
    Student *data;                /* dynamic array of students */
    size_t size;                  /* number of records currently stored */
    size_t capacity;              /* allocated capacity */
    char filename[260];           /* last opened filename (may be empty) */
    int modified;                 /* non-zero if there are unsaved changes */
} DB;

/* Lifecycle */
void db_init(DB *db);             /* initialize an empty DB */
void db_free(DB *db);             /* release memory used by DB */

/* File IO */
/*
 * db_load: read records from `filename` into `db`.
 * Returns 0 on success, -1 on file open/read error.
 */
int db_load(DB *db, const char *filename);

/*
 * db_save: write `db` contents to `filename` if provided, otherwise to db->filename.
 * Returns 0 on success, -1 on file open/write error, -2 if no filename known.
 */
int db_save(DB *db, const char *filename);

/* CRUD */
int db_insert(DB *db, const Student *s);   /* insert new record; returns 0 on success, -2 if duplicate id */
Student* db_find(DB *db, int id);           /* find record by id, NULL if not found */
int db_update(DB *db, int id, const Student *newv); /* update record with id */
int db_delete(DB *db, int id);             /* delete record with id */

/* Utilities */
void db_show_all(DB *db, const char *sort_by, const char *order); /* print table, optional sorting */
void db_stats(DB *db);                      /* print total, avg, high/low */
void db_show_top_n(DB *db, int n);         /* team feature: show top N by mark */

/* Helpers */
int db_has_id(DB *db, int id);             /* returns 1 if id exists, 0 otherwise */

#endif /* CMS_H */
