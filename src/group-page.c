#include "ui.h"

static void project_actions(Html *out,int owner){
    append(out,"<div class='actions'>"
        "<button type='button' onclick='shareProject()'>邀請組員</button>"
        "<button type='button' onclick='addTask()'>新增任務</button>"
        "<button type='button' onclick='refreshBoard(this)'>更新看板</button>"
        "<button type='button' onclick='leaveProject()'>退出專案</button>");
    if(owner)append(out,
        "<button type='button' onclick='renameProject()'>編輯報告名稱</button>"
        "<button type='button' onclick='deleteProject()'>刪除專案</button>");
    append(out,"</div><p id='board-notice' role='status'></p>");
}

static void project_selector(Html *out,int current){
    sqlite3_stmt *projects=query("select p.id,p.title from projects p join members m on m.pid=p.id "
                                 "where m.uid=$u order by p.id");
    append(out,"<label>目前專案<select onchange='projectId=Number(this.value);reloadView()'>");
    while(sqlite3_step(projects)==SQLITE_ROW){
        int id=sqlite3_column_int(projects,0);
        format_html(out,"<option value='%d'%s>",id,current==id?" selected":"");
        text(out,col(projects,1));
        append(out,"</option>");
    }
    sqlite3_finalize(projects);
    append(out,"</select></label>");
}

// Select only a project in the authenticated user's snapshot. An invite to
// another project must be accepted before its title or tasks can be displayed.
void group_page(Html *out,const char *model){
    sqlite3_stmt *s=query("select value->>'id',value->>'title',value->>'completed',"
        "json_array_length(value,'$.tasks'),value->>'canDelete' from json_each($model,'$.projects') "
        "where coalesce($j->>'invite','')='' or value->>'code'=$j->>'invite' "
        "order by case when coalesce($j->>'op','')!='groupCreate' and value->>'id'=$j->>'projectId' "
        "then 1 else 0 end desc,value->>'id' desc limit 1");
    sqlite3_bind_text(s,sqlite3_bind_parameter_index(s,"$model"),model,-1,SQLITE_STATIC);
    int found=sqlite3_step(s)==SQLITE_ROW;
    int pid=found?sqlite3_column_int(s,0):0;
    printf("\"projectId\":%d,",pid);
    if(!found && *value("select $j->>'invite'")){
        heading(out,"分組專案邀請",NULL,NULL);
        append(out,"<article><button type='button' onclick='joinProject()'>接受邀請並加入</button></article>");
    }else{
        heading(out,"分組報告","createProject()","＋ 建立專案");
        if(!found)append(out,"<p class='empty'>建立第一個報告專案，或開啟組員分享的邀請連結。</p>");
        else{
            project_selector(out,pid);
            append(out,"<article><h2>");
            text(out,col(s,1));
            format_html(out,"</h2><p>已完成 %d / %d 項任務</p>",sqlite3_column_int(s,2),sqlite3_column_int(s,3));
            project_actions(out,sqlite3_column_int(s,4));
            board(out,pid);
        }
    }
    sqlite3_finalize(s);
}
