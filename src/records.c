#include "daily.h"

void record_action(const char *op){
    if(!user)fail(401,"請先登入");
    write_sql("begin immediate");
    char *kind=value("select $j->>'kind'");
    if(strcmp(kind,"expense")&&strcmp(kind,"course")&&strcmp(kind,"lost"))fail(400,"分類錯誤");
    if(!strcmp(op,"delete"))write_sql("delete from records where id=$j->>'id' and uid=$u");
    else if(!strcmp(op,"save")){
        if(!*value("select trim($j->>'$.data.title')"))fail(400,"請填寫名稱");
        if(!strcmp(kind,"expense"))validate_expense();
        if(!strcmp(kind,"course"))validate_course();
        if(!strcmp(kind,"lost")&&!strcmp(value("select $j->>'$.data.status'"),"已結案")){
            char *normalized=value("select json_set($j,'$.data.status',case when $j->>'$.data.type'='拾獲' "
                                   "then '已領回' else '已找回' end)");
            free(body);
            body=normalized;
        }
        if(atoi(value("select $j->>'id'")))write_sql("update records set data=$j->'data' where uid=$u and kind=$j->>'kind' and id=$j->>'id'");
        else write_sql("insert into records values(null,$u,$j->>'kind',$j->'data')");
    }else fail(400,"未知操作");
    if(!sqlite3_changes(db))fail(404,"找不到可修改的資料");
    write_sql("commit");
}
