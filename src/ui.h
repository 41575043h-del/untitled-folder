#ifndef DAILY_UI_H
#define DAILY_UI_H
#include "daily.h"

typedef sqlite3_str Html;
#define append sqlite3_str_appendall
#define format_html sqlite3_str_appendf
void text(Html *out,const char *s);
const char *col(sqlite3_stmt *s,int index);
void quote_html(Html *html);
void heading(Html *out,const char *title,const char *action,const char *label);
void board(Html *out,int pid);
void group_page(Html *out,const char *model);
void food_page(Html *out);
void record_filters(Html *out,const char *page);
void print_form(void);
extern const char *categories[6];
extern const char *weekdays[7];
#endif
