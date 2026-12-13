#include "daily.h"
#include <math.h>

const char *categories[]={"餐飲","交通","學習","娛樂","生活用品","其他"};
enum { CATEGORY_COUNT=sizeof categories/sizeof categories[0] };

void validate_expense(void){
    char *text=value("select $j->>'$.data.amount'");
    char *end;
    double amount=strtod(text,&end);
    if(*end || !isfinite(amount) || amount<=0 || amount>9007199254740991.0)
        fail(400,"請輸入有效的正數金額");
    free(text);
}

char *expense_summary(void){
    char *today=value("select date('now','+8 hours')");
    char *month=value("select coalesce($j->>'month',strftime('%Y-%m','now','+8 hours'))");
    double daily=0, monthly=0, totals[CATEGORY_COUNT]={0};
    sqlite3_stmt *expenses=query(
        "select data->>'date',data->>'category',data->>'amount' "
        "from records where uid=$u and kind='expense'");
    int rc;
    while((rc=sqlite3_step(expenses))==SQLITE_ROW){
        const char *date=(const char *)sqlite3_column_text(expenses,0);
        const char *category=(const char *)sqlite3_column_text(expenses,1);
        double amount=sqlite3_column_double(expenses,2);
        if(!date || !isfinite(amount))continue;
        if(!strcmp(date,today))daily+=amount;
        if(strncmp(date,month,strlen(month)))continue;
        monthly+=amount;
        for(int i=0;category && i<CATEGORY_COUNT;i++){
            if(!strcmp(category,categories[i])){
                totals[i]+=amount;
                break;
            }
        }
    }
    sqlite3_finalize(expenses);
    free(month);
    free(today);
    if(rc!=SQLITE_DONE)fail(500,"讀取支出失敗");

    sqlite3_str *json=sqlite3_str_new(db);
    sqlite3_str_appendf(json,"{\"today\":%.17g,\"total\":%.17g,\"categories\":{",daily,monthly);
    const char *separator="";
    for(int i=0;i<CATEGORY_COUNT;i++){
        if(totals[i]==0)continue;
        sqlite3_str_appendf(json,"%s\"%s\":%.17g",separator,categories[i],totals[i]);
        separator=",";
    }
    sqlite3_str_appendall(json,"}}");
    return sqlite3_str_finish(json);
}
