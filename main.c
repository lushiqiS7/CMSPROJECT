/*
 * main.c - Simple command-line interface for the CMS project.
 * The CLI is intentionally minimal: it reads commands from stdin and invokes
 * the DB API in cms.c. Commands are case-insensitive. Interactive commands
 * (INSERT, UPDATE, DELETE) prompt the user for fields.
 */

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include "cms.h"

/* Print prompt */
static void prompt(void) { printf("CMS> "); }

/* Trim leading and trailing whitespace in-place. */
static void trim(char *s) {
    char *p = s;
    while (isspace((unsigned char)*p)) p++;                      /* leading */
    if (p != s) memmove(s, p, strlen(p)+1);
    p = s + strlen(s) - 1;                                        /* trailing */
    while (p >= s && isspace((unsigned char)*p)) { *p = '\0'; p--; }
}

/* Convert string to uppercase in-place (ASCII). */
static void to_upper(char *s) { for (; *s; ++s) *s = (char)toupper((unsigned char)*s); }

int main(void) {
    DB db;
    db_init(&db);
    char line[512];
    printf("Class Management System (CMS) - simple CLI\n");
    printf("Type HELP for a list of commands.\n");

    while (1) {
        prompt();
        if (!fgets(line, sizeof(line), stdin)) break;
        trim(line);
        if (strlen(line) == 0) continue;

        /* Tokenize the input to identify the command and its arguments. */
        char work[512]; strncpy(work, line, sizeof(work)-1); work[sizeof(work)-1] = '\0';
        char *token = strtok(work, " ");
        if (!token) continue;
        char cmd_upper[128]; strncpy(cmd_upper, token, sizeof(cmd_upper)-1); cmd_upper[sizeof(cmd_upper)-1] = '\0';
        to_upper(cmd_upper);

        if (strcmp(cmd_upper, "HELP") == 0) {
            printf("Available commands:\n");
            printf("OPEN <filename>          - open database file\n");
            printf("SHOW ALL [SORT BY ID|MARK] [ASC|DESC] - display records\n");
            printf("SHOW TOP <N>            - show top N students by mark\n");
            printf("INSERT                  - add a new student\n");
            printf("QUERY <id>              - find student by ID\n");
            printf("UPDATE <id>             - update existing student\n");
            printf("DELETE <id>             - delete student (asks confirmation)\n");
            printf("SAVE [filename]         - save to file (defaults to opened file)\n");
            printf("STATS                   - show summary statistics\n");
            printf("EXIT                    - exit program\n");
            continue;
        }

        if (strcmp(cmd_upper, "OPEN") == 0) {
            /* Use the remainder of `line` as filename so spaces work in names. */
            char *fname = line + strlen(token);
            trim(fname);
            if (!fname || !*fname) { printf("Usage: OPEN <filename>\n"); continue; }
            if (db_load(&db, fname) == 0) printf("Opened '%s' with %zu records.\n", fname, db.size);
            else printf("Failed to open '%s'.\n", fname);
            continue;
        }

        if (strcmp(cmd_upper, "SHOW") == 0) {
            char *second = strtok(NULL, " ");
            if (second && strcasecmp(second, "ALL") == 0) {
                /* parse optional: SORT BY <ID|MARK> [ASC|DESC] */
                char sort_by[32] = "";
                char order[32] = "ASC";
                char *tok = strtok(NULL, " ");
                if (tok && strcasecmp(tok, "SORT") == 0) {
                    tok = strtok(NULL, " "); /* BY */
                    if (tok && strcasecmp(tok, "BY") == 0) {
                        tok = strtok(NULL, " "); /* ID or MARK */
                        if (tok) strncpy(sort_by, tok, sizeof(sort_by)-1);
                        tok = strtok(NULL, " "); /* optional ASC/DESC */
                        if (tok) strncpy(order, tok, sizeof(order)-1);
                    }
                }
                db_show_all(&db, sort_by, order);
                continue;
            }
            if (second && strcasecmp(second, "TOP") == 0) {
                char *nstr = strtok(NULL, " ");
                if (!nstr) { printf("Usage: SHOW TOP <N>\n"); continue; }
                int n = atoi(nstr);
                db_show_top_n(&db, n);
                continue;
            }
            printf("Usage: SHOW ALL [SORT BY ID|MARK] [ASC|DESC] or SHOW TOP <N>\n");
            continue;
        }

        if (strcmp(cmd_upper, "INSERT") == 0) {
            Student s = {0};
            char buf[256];
            printf("Enter ID: "); if (!fgets(buf, sizeof(buf), stdin)) break; s.id = atoi(buf);
            if (db_has_id(&db, s.id)) { printf("Error: ID %d already exists.\n", s.id); continue; }
            printf("Enter Name: "); if (!fgets(buf, sizeof(buf), stdin)) break; trim(buf); strncpy(s.name, buf, NAME_LEN-1); s.name[NAME_LEN-1] = '\0';
            printf("Enter Programme: "); if (!fgets(buf, sizeof(buf), stdin)) break; trim(buf); strncpy(s.programme, buf, PROG_LEN-1); s.programme[PROG_LEN-1] = '\0';
            printf("Enter Mark: "); if (!fgets(buf, sizeof(buf), stdin)) break; s.mark = (float)atof(buf);
            if (db_insert(&db, &s) == 0) printf("Inserted student %d.\n", s.id); else printf("Insert failed.\n");
            continue;
        }

        if (strcmp(cmd_upper, "QUERY") == 0) {
            char *idstr = strtok(NULL, " "); if (!idstr) { printf("Usage: QUERY <id>\n"); continue; }
            int id = atoi(idstr);
            Student *s = db_find(&db, id);
            if (!s) printf("Student with ID %d not found.\n", id);
            else printf("Found: %d | %s | %s | %.2f\n", s->id, s->name, s->programme, s->mark);
            continue;
        }

        if (strcmp(cmd_upper, "UPDATE") == 0) {
            char *idstr = strtok(NULL, " "); if (!idstr) { printf("Usage: UPDATE <id>\n"); continue; }
            int id = atoi(idstr);
            Student *old = db_find(&db, id);
            if (!old) { printf("Student %d not found.\n", id); continue; }
            Student s = *old;
            char buf[256];
            printf("Current name: %s\nNew name (leave blank to keep): ", old->name);
            if (!fgets(buf,sizeof(buf),stdin)) break; trim(buf); if (strlen(buf)) { strncpy(s.name, buf, NAME_LEN-1); s.name[NAME_LEN-1] = '\0'; }
            printf("Current programme: %s\nNew programme (leave blank to keep): ", old->programme);
            if (!fgets(buf,sizeof(buf),stdin)) break; trim(buf); if (strlen(buf)) { strncpy(s.programme, buf, PROG_LEN-1); s.programme[PROG_LEN-1] = '\0'; }
            printf("Current mark: %.2f\nNew mark (leave blank to keep): ", old->mark);
            if (!fgets(buf,sizeof(buf),stdin)) break; trim(buf); if (strlen(buf)) s.mark = (float)atof(buf);
            if (db_update(&db, id, &s) == 0) printf("Updated student %d.\n", id); else printf("Update failed.\n");
            continue;
        }

        if (strcmp(cmd_upper, "DELETE") == 0) {
            char *idstr = strtok(NULL, " "); if (!idstr) { printf("Usage: DELETE <id>\n"); continue; }
            int id = atoi(idstr);
            Student *s = db_find(&db, id);
            if (!s) { printf("Student %d not found.\n", id); continue; }
            printf("Are you sure you want to delete %d | %s ? (yes/no): ", s->id, s->name);
            char ans[32]; if (!fgets(ans, sizeof(ans), stdin)) break; trim(ans); to_upper(ans);
            if (strcmp(ans, "YES") == 0 || strcmp(ans, "Y") == 0) {
                if (db_delete(&db, id) == 0) printf("Deleted %d.\n", id); else printf("Delete failed.\n");
            } else printf("Delete cancelled.\n");
            continue;
        }

        if (strcmp(cmd_upper, "SAVE") == 0) {
            char *fname = strtok(NULL, "");
            if (fname) { trim(fname); if (db_save(&db, fname) == 0) printf("Saved to '%s'.\n", fname); else printf("Save failed.\n"); }
            else { if (db_save(&db, NULL) == 0) printf("Saved to '%s'.\n", db.filename); else printf("Save failed. No filename known.\n"); }
            continue;
        }

        if (strcmp(cmd_upper, "STATS") == 0) { db_stats(&db); continue; }

        if (strcmp(cmd_upper, "EXIT") == 0 || strcmp(cmd_upper, "QUIT") == 0) {
            if (db.modified) {
                printf("You have unsaved changes. Save before exit? (yes/no): "); char a[32]; if (!fgets(a,sizeof(a),stdin)) break; trim(a); to_upper(a);
                if (strcmp(a, "YES") == 0 || strcmp(a, "Y") == 0) { if (db_save(&db, NULL) == 0) printf("Saved.\n"); else printf("Save failed.\n"); }
            }
            break;
        }

        printf("Unknown command. Type HELP for commands.\n");
    }

    db_free(&db);
    printf("Bye.\n");
    return 0;
}
