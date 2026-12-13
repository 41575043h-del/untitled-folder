#include "daily.h"

sqlite3 *db;
char *body;
int user;
void fail(int status, const char *msg){
    printf("Status: %d Error\r\nContent-Type: application/json\r\nCache-Control: no-store\r\n\r\n{\"error\":\"%s\"}",status,msg);
    exit(0);
}
sqlite3_stmt *query(const char *sql){
    sqlite3_stmt *s;
    if(sqlite3_prepare_v2(db,sql,-1,&s,NULL)!=SQLITE_OK) fail(500,"資料庫讀取失敗");
    sqlite3_bind_text(s,sqlite3_bind_parameter_index(s,"$j"),body,-1,SQLITE_STATIC);
    sqlite3_bind_int(s,sqlite3_bind_parameter_index(s,"$u"),user);
    return s;
}
char *value(const char *sql){
    sqlite3_stmt *s=query(sql);
    int rc=sqlite3_step(s);
    if(rc!=SQLITE_ROW && rc!=SQLITE_DONE)fail(400,"資料格式或欄位有誤");
    const unsigned char *v=rc==SQLITE_ROW?sqlite3_column_text(s,0):NULL;
    char *result=strdup(v?(const char*)v:"");
    sqlite3_finalize(s);
    return result;
}
void write_sql(const char *sql){
    sqlite3_stmt *s=query(sql);
    if(sqlite3_step(s)!=SQLITE_DONE)fail(400,"無法儲存，請確認資料或電子郵件是否重複");
    sqlite3_finalize(s);
}
