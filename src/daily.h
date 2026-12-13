#ifndef NTNU_DAILY_H
#define NTNU_DAILY_H
#include <sqlite3.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
extern sqlite3 *db;
extern char *body;
extern int user;
void fail(int status,const char *message);
char *value(const char *sql);
void write_sql(const char *sql);
void auth(int signup);
void group_action(const char *op);
void record_action(const char *op);
#include <time.h>
#define JSON_HEADER "Content-Type: application/json; charset=utf-8\r\nCache-Control: no-store\r\n\r\n"
sqlite3_stmt *query(const char *sql);
void validate_expense(void);
void validate_course(void);
char *expense_summary(void);
char *matching_notices(void);
char *next_course(void);
void print_bus(time_t now);
void print_dining(void);
void print_nearby(void);
void print_views(const char *result,const char *summary,const char *next,const char *ids);
void print_notices(const char *ids);
#endif
