#include "ui.h"

// Field names, types, attributes and event handlers are application constants.
static void input(Html *out,const char *label,const char *name,const char *type,
                  const char *initial,const char *attributes){
    format_html(out,"<label>%s<input name='%s' type='%s' value='",label,name,type);
    text(out,initial);
    format_html(out,"' %s></label>",attributes?attributes:"required");
}

static void option(Html *out,const char *label,const char *selected){
    format_html(out,"<option%s>",!strcmp(label,selected)?" selected":"");
    text(out,label);
    append(out,"</option>");
}

static void category_options(Html *out,const char *selected){
    for(int i=0;i<6;i++)option(out,categories[i],selected);
}

static void notice_types(Html *out,const char *selected){
    option(out,"遺失",selected);
    option(out,"拾獲",selected);
}

void record_filters(Html *out,const char *page){
    if(!strcmp(page,"course")){
        heading(out,"個人課表","edit()","＋ 新增課程");
        return;
    }
    if(!strcmp(page,"expense")){
        heading(out,"個人記帳","edit()","＋ 記一筆");
        char *month=value("select coalesce($j->>'month',strftime('%Y-%m','now','+8 hours'))");
        char *cat=value("select $j->>'cat'");
        append(out,"<div class='filters'><input aria-label='月份' type='month' value='");
        text(out,month);
        append(out,"' onchange='month=this.value;reloadView()'><select aria-label='支出類別' "
            "onchange='cat=this.value;reloadView()'><option value=''>全部類別</option>");
        category_options(out,cat);
        append(out,"</select></div>");
        free(month);
        free(cat);
        return;
    }
    heading(out,"失物招領","edit()","＋ 發布公告");
    char *term=value("select $j->>'term'"),*type=value("select $j->>'noticeType'");
    char *status=value("select $j->>'noticeStatus'");
    append(out,"<div class='filters'><input aria-label='搜尋公告' placeholder='搜尋物品、類別或地點' value='");
    text(out,term);
    append(out,"' oninput='term=this.value;refreshNotices()'><select aria-label='公告類型' "
        "onchange='noticeType=this.value;if(noticeType &amp;&amp; noticeStatus!==&quot;處理中&quot;)noticeStatus=&quot;&quot;;reloadView()'>"
        "<option value=''>全部類型</option>");
    notice_types(out,type);
    append(out,"</select><select id='notice-status' aria-label='公告狀態' "
        "onchange='noticeStatus=this.value;refreshNotices()'><option value=''>全部狀態</option>");
    option(out,"處理中",status);
    if(strcmp(type,"拾獲"))option(out,"已找回",status);
    if(strcmp(type,"遺失"))option(out,"已領回",status);
    append(out,"</select>");
    if(user)format_html(out,"<label><span><input type='checkbox'%s onchange='mine=this.checked;refreshNotices()'> 我的公告</span></label>",
        atoi(value("select $j->>'mine'"))?" checked":"");
    append(out,"</div><div class='rows' id='list'>");
    free(term);
    free(type);
    free(status);
}

static void course_fields(Html *out,sqlite3_stmt *row){
    input(out,"課程名稱","title","text",col(row,0),NULL);
    append(out,"<label>上課日<select name='day'>");
    for(int i=0;i<7;i++)
        format_html(out,"<option value='%d'%s>週%s</option>",i,i==sqlite3_column_int(row,1)?" selected":"",weekdays[i]);
    append(out,"</select></label>");
    input(out,"開始時間","start","time",col(row,2),NULL);
    input(out,"結束時間","end","time",col(row,3),NULL);
    input(out,"教室","room","text",col(row,4),NULL);
}

static void expense_fields(Html *out,sqlite3_stmt *row){
    input(out,"消費項目","title","text",col(row,0),NULL);
    input(out,"金額（新台幣）","amount","number",col(row,1),"required min='1' step='1'");
    append(out,"<label>支出類別<select name='category'>");
    category_options(out,col(row,2));
    append(out,"</select></label>");
    input(out,"日期","date","date",col(row,3),NULL);
    input(out,"備註","note","text",col(row,4),"");
}

static void lost_fields(Html *out,sqlite3_stmt *row){
    input(out,"物品名稱","title","text",col(row,0),NULL);
    append(out,"<label>公告類型<select name='type'>");
    notice_types(out,col(row,1));
    append(out,"</select></label>");
    input(out,"物品類別","category","text",col(row,2),NULL);
    input(out,"地點","place","text",col(row,3),NULL);
    input(out,"日期","date","date",col(row,4),NULL);
    input(out,"描述及領取方式","note","text",col(row,5),NULL);
    append(out,"<label>處理進度<select name='status'>");
    const char *status=col(row,6);
    const char *selected=*status && strcmp(status,"處理中")?"已結案":"處理中";
    option(out,"處理中",selected);
    option(out,"已結案",selected);
    append(out,"</select></label>");
    input(out,"照片（選填，上限 900 KB）","image","file","","accept='image/png,image/jpeg,image/webp'");
}

static void record_form(Html *out,const char *kind,int id){
    const char *columns;
    void (*fields)(Html *,sqlite3_stmt *);
    if(!strcmp(kind,"course")){
        columns="coalesce(data->>'day',$j->>'day'),coalesce(data->>'start','09:00'),"
                "coalesce(data->>'end','10:00'),data->>'room'";
        fields=course_fields;
    }else if(!strcmp(kind,"expense")){
        columns="data->>'amount',data->>'category',coalesce(data->>'date',date('now','+8 hours')),data->>'note'";
        fields=expense_fields;
    }else if(!strcmp(kind,"lost")){
        columns="data->>'type',data->>'category',data->>'place',"
                "coalesce(data->>'date',date('now','+8 hours')),data->>'note',data->>'status'";
        fields=lost_fields;
    }else{fail(400,"找不到表單");return;}
    const char *source=id?"records where uid=$u and kind=$j->>'kind' and id=$j->>'id'":"(select '{}' as data)";
    char *sql=sqlite3_mprintf("select data->>'title',%s from %s",columns,source);
    sqlite3_stmt *row=query(sql);
    sqlite3_free(sql);
    if(sqlite3_step(row)!=SQLITE_ROW)fail(404,"找不到可編輯的紀錄");
    fields(out,row);
    sqlite3_finalize(row);
    if(id)format_html(out,"<button type='button' onclick='removeRow(%d)'>刪除</button>",id);
}

static void leave_fields(Html *out){
    append(out,"<p>退出後，你進行中的任務會回到待認領，已完成的紀錄會保留。</p>");
    if(!*value("select uid from project_owners where pid=$j->>'pid' and uid=$u"))return;
    sqlite3_stmt *members=query("select u.id,u.name from members m join users u on u.id=m.uid "
        "where m.pid=$j->>'pid' and m.uid!=$u order by u.name,u.id");
    append(out,"<label>接任專案負責人<select name='successor' required><option value=''>請選擇組員</option>");
    int count=0;
    while(sqlite3_step(members)==SQLITE_ROW){
        format_html(out,"<option value='%d'>",sqlite3_column_int(members,0));
        text(out,col(members,1));
        append(out,"</option>");
        count++;
    }
    sqlite3_finalize(members);
    if(!count)fail(409,"你是唯一成員。可邀請其他組員接手，或使用「刪除專案」結束這份報告。");
    append(out,"</select></label>");
}

static void group_fields(Html *out,const char *kind,int id){
    if(!strcmp(kind,"groupCreate")){
        input(out,"報告主題","title","text","","required maxlength='100'");
        return;
    }
    if(!*value("select uid from members where pid=$j->>'pid' and uid=$u"))fail(403,"需要專案成員權限");
    if(!strcmp(kind,"groupLeave"))leave_fields(out);
    else if(!strcmp(kind,"groupRename")){
        char *title=value("select title from projects where id=$j->>'pid'");
        input(out,"報告名稱","title","text",title,"required maxlength='100'");
        free(title);
    }else if(!strcmp(kind,"groupTask")){
        sqlite3_stmt *task=query(id?"select title,due from tasks where pid=$j->>'pid' and id=$j->>'id'":
            "select '',date('now','+8 hours')");
        if(sqlite3_step(task)!=SQLITE_ROW)fail(404,"找不到任務");
        input(out,"任務名稱","title","text",col(task,0),"required maxlength='150'");
        input(out,"截止日","due","date",col(task,1),NULL);
        sqlite3_finalize(task);
    }else fail(400,"找不到表單");
}

void print_form(void){
    if(!user)fail(401,"請先登入");
    write_sql("begin");
    char *kind=value("select $j->>'kind'");
    int id=atoi(value("select $j->>'id'"));
    Html *out=sqlite3_str_new(db);
    if(!strncmp(kind,"group",5))group_fields(out,kind,id);
    else record_form(out,kind,id);
    free(kind);
    write_sql("commit");
    fputs(JSON_HEADER,stdout);
    quote_html(out);
}
