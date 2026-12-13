#include "daily.h"

char *next_course(void){
    return value(
        "SELECT coalesce((SELECT data FROM records WHERE uid=$u AND kind='course'"
        " AND CAST(data->>'day' AS INTEGER)=(strftime('%w','now','+8 hours')+6)%7"
        " AND data->>'start'>=strftime('%H:%M','now','+8 hours')"
        " ORDER BY data->>'start' LIMIT 1),'null')");
}

void validate_course(void){
    if(strcmp(value("select $j->>'$.data.start'"),value("select $j->>'$.data.end'"))>=0)fail(400,"結束時間須晚於開始時間");
    if(*value("select id from records where uid=$u and kind='course' and id!=coalesce($j->>'id',0) and data->>'day'=$j->>'$.data.day' and data->>'start'<$j->>'$.data.end' and data->>'end'>$j->>'$.data.start' limit 1"))fail(409,"課程時間重疊");
}
