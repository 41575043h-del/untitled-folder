#include "ui.h"

// Only application-owned markup goes into format strings. Escape all database text.
void text(sqlite3_str *out,const char *s){
    if(!s)return;
    for(;*s;s++){
        switch(*s){
            case '&': sqlite3_str_appendall(out,"&amp;");break;
            case '<': sqlite3_str_appendall(out,"&lt;");break;
            case '>': sqlite3_str_appendall(out,"&gt;");break;
            case '"': sqlite3_str_appendall(out,"&quot;");break;
            case 39: sqlite3_str_appendall(out,"&#39;");break;
            default: sqlite3_str_appendchar(out,1,*s);
        }
    }
}
const char *col(sqlite3_stmt *s,int i){
    const unsigned char *v=sqlite3_column_text(s,i);
    return v?(const char*)v:"";
}
static sqlite3_stmt *read_json(const char *sql,const char *json){
    sqlite3_stmt *s=query(sql);
    sqlite3_bind_text(s,sqlite3_bind_parameter_index(s,"$model"),json,-1,SQLITE_STATIC);
    return s;
}
static void money(sqlite3_str *out,double amount){
    char digits[64];
    snprintf(digits,sizeof digits,"%.3f",amount);
    char *end=digits+strlen(digits);
    while(end>digits && end[-1]=='0')*--end=0;
    if(end>digits && end[-1]=='.')*--end=0;
    size_t whole=strcspn(digits,".");
    sqlite3_str_appendall(out,"NT$ ");
    for(size_t i=0;digits[i];i++){
        if(i && i<whole && (whole-i)%3==0)sqlite3_str_appendchar(out,1,',');
        sqlite3_str_appendchar(out,1,digits[i]);
    }
}
const char *weekdays[]={"一","二","三","四","五","六","日"};
static const struct {const char *key,*icon,*name,*description;} tools[]={
        {"home","⌂","今日總覽",""},
        {"course","▦","個人課表","安排每週的課程與教室"},
        {"expense","▤","個人記帳","查看消費與每月支出"},
        {"food","⌖","美食地圖","探索校園周邊的好滋味"},
        {"lost","◎","失物招領","尋找遺失物與拾獲公告"},
        {"group","▧","分組報告","規劃分工與追蹤報告進度"},
        {"bus","⇄","校車查詢","查詢跨校區班次與乘車地點"}
    };

void heading(Html *out,const char *title,const char *action,const char *label){
    format_html(out,"<div class='bar pagehead'><h1>%s</h1>",title);
    if(action)format_html(out,"<button type='button' onclick='%s'>%s</button>",action,label);
    append(out,"</div>");
}

static void navigation(Html *out,const char *page){
    for(size_t i=0;i<sizeof tools/sizeof tools[0];i++)
        format_html(out,"<a class='%s' href='#%s'><span>%s</span>%s</a>",
            !strcmp(tools[i].key,page)?"active":"",tools[i].key,tools[i].icon,tools[i].name);
}

static void bus_page(Html *out){
    heading(out,"校車查詢",NULL,NULL);
    append(out,"<label>乘車方向<select id='direction' onchange='shuttleDirection=this.selectedIndex;render()'>"
        "<option>和平 → 公館</option><option>公館 → 和平</option></select></label>"
        "<article id='next-shuttle'></article>"
        "<p id='bus-source'>依 2026 年 8 月 4 日起適用的公告班表整理。臨時異動、低底盤班次及三校路線詳見 "
        "<a href='https://www.ga.ntnu.edu.tw/bus.html' target='_blank' rel='noopener'>臺師大總務處校車公告</a>。</p>");
}

static void home(sqlite3_str *out,const char *summary,const char *next){
    time_t local=time(NULL)+28800;
    struct tm date=*gmtime(&local);
    sqlite3_str_appendf(out,"<div class='hero'><div><small>%d月%d日星期%s</small>"
        "<h1>今日生活手帳</h1><p>",date.tm_mon+1,date.tm_mday,weekdays[(date.tm_wday+6)%7]);
    if(user){
        sqlite3_str_appendall(out,"<strong>");
        char *name=value("select name from users where id=$u");
        text(out,name);
        free(name);
        sqlite3_str_appendall(out,"</strong><br>歡迎回來");
    }else sqlite3_str_appendall(out,"歡迎來到師大日常。");
    sqlite3_str_appendall(out,"</p></div><div class='courtyard' aria-hidden='true'><i></i><div class='arcade'>");
    for(int i=0;i<7;i++)sqlite3_str_appendall(out,"<b></b>");
    sqlite3_str_appendall(out,"</div></div></div><h2>校園生活工具</h2><div class='grid'>");
    for(int i=1;i<=6;i++){
        sqlite3_str_appendf(out,"<a class='card' href='#%s'><span class='icon i%d'>%s</span>"
            "<h3>%s</h3><small>%s</small></a>",tools[i].key,i-1,tools[i].icon,tools[i].name,tools[i].description);
    }
    sqlite3_str_appendall(out,"</div><h2>今天的安排</h2><div class='pair'><article><small>下一堂課</small><h2>");
    if(strcmp(next,"null")){
        sqlite3_stmt *s=read_json("select $model->>'title',$model->>'start',$model->>'room'",next);
        sqlite3_step(s);
        text(out,col(s,0));
        sqlite3_str_appendall(out,"</h2>");
        text(out,col(s,1));
        sqlite3_str_appendall(out," · ");
        text(out,col(s,2));
        sqlite3_finalize(s);
    }else sqlite3_str_appendall(out,user?"今天沒有待上課程</h2>":"登入查看課表</h2>");
    sqlite3_str_appendall(out,"</article><article><small>今日支出</small><h2>");
    if(user){
        sqlite3_stmt *s=read_json("select $model->>'today'",summary);
        sqlite3_step(s);
        money(out,sqlite3_column_double(s,0));
        sqlite3_finalize(s);
    }else sqlite3_str_appendall(out,"登入查看支出");
    sqlite3_str_appendall(out,"</h2></article></div>");
}
static void timetable(sqlite3_str *out){
    sqlite3_str_appendall(out,"<label class='mobileday'>檢視日期 <select onchange='day=this.selectedIndex.toString();reloadView()'>");
    int day=atoi(value("select coalesce($j->>'day',(strftime('%w','now','+8 hours')+6)%7)"));
    for(int i=0;i<7;i++)sqlite3_str_appendf(out,"<option%s>週%s</option>",day==i?" selected":"",weekdays[i]);
    sqlite3_str_appendall(out,"</select></label><div class='week'>");
    sqlite3_stmt *s=query("select id,data->>'title',data->>'start',data->>'end',data->>'room' from records "
        "where uid=$u and kind='course' and data->>'day'=$day order by data->>'start',id desc");
    for(int i=0;i<7;i++){
        sqlite3_str_appendf(out,"<section class='day %s'><strong>週%s</strong>",i==day?"shown":"",weekdays[i]);
        sqlite3_bind_text(s,sqlite3_bind_parameter_index(s,"$day"),(char[]){'0'+i,0},1,SQLITE_TRANSIENT);
        while(sqlite3_step(s)==SQLITE_ROW){
            sqlite3_str_appendf(out,"<button type='button' onclick='edit(%d)'>",sqlite3_column_int(s,0));
            text(out,col(s,1));
            sqlite3_str_appendall(out,"<br><small>");
            text(out,col(s,2));
            sqlite3_str_appendall(out,"–");
            text(out,col(s,3));
            sqlite3_str_appendall(out,"<br>");
            text(out,col(s,4));
            sqlite3_str_appendall(out,"</small></button>");
        }
        sqlite3_reset(s);
        sqlite3_str_appendall(out,"</section>");
    }
    sqlite3_finalize(s);
    sqlite3_str_appendall(out,"</div>");
}
static void expense_view(sqlite3_str *out,const char *summary,const char *result){
    sqlite3_stmt *s=read_json("select $model->>'total'",summary);
    sqlite3_step(s);
    double total=sqlite3_column_double(s,0);
    sqlite3_finalize(s);
    sqlite3_str_appendall(out,"<article><small>本月總支出</small><div class='total'>");
    money(out,total);
    sqlite3_str_appendall(out,"</div><div class='breakdown'>");
    s=read_json("select key,value from json_each($model,'$.categories')",summary);
    while(sqlite3_step(s)==SQLITE_ROW){
        sqlite3_str_appendall(out,"<div><span>");
        text(out,col(s,0));
        sqlite3_str_appendall(out,"</span><meter aria-label='");
        text(out,col(s,0));
        double amount=sqlite3_column_double(s,1);
        sqlite3_str_appendf(out,"占比' min='0' max='%.17g' value='%.17g'></meter><b>",total,amount);
        money(out,amount);
        sqlite3_str_appendall(out,"</b></div>");
    }
    sqlite3_finalize(s);
    sqlite3_str_appendall(out,"</div></article><div class='rows'>");
    s=read_json("select value->>'id',value->>'$.data.date',value->>'$.data.category',value->>'$.data.title',"
        "value->>'$.data.note',value->>'$.data.amount' from json_each($model,'$.rows') where value->>'kind'='expense'",result);
    int count=0;
    while(sqlite3_step(s)==SQLITE_ROW){
        count++;
        sqlite3_str_appendall(out,"<article class='bar'><div><small>");
        text(out,col(s,1));
        sqlite3_str_appendall(out," · ");
        text(out,col(s,2));
        sqlite3_str_appendall(out,"</small><h3>");
        text(out,col(s,3));
        sqlite3_str_appendall(out,"</h3>");
        text(out,col(s,4));
        sqlite3_str_appendall(out,"</div><div>");
        money(out,sqlite3_column_double(s,5));
        sqlite3_str_appendf(out," <button type='button' onclick='edit(%d)'>編輯</button></div></article>",sqlite3_column_int(s,0));
    }
    sqlite3_finalize(s);
    if(!count)sqlite3_str_appendall(out,"<p class='empty'>這個月份還沒有符合的支出。</p>");
    sqlite3_str_appendall(out,"</div>");
}

static void notices(sqlite3_str *out,const char *ids){
    sqlite3_stmt *s=read_json(
        "select r.id,r.uid=$u,data->>'type',data->>'status',data->>'date',data->>'title',"
        "data->>'category',data->>'place',data->>'note',data->>'photo' "
        "from json_each($model) j join records r on r.id=j.value where r.kind='lost' order by j.key",ids);
    int count=0;
    while(sqlite3_step(s)==SQLITE_ROW){
        count++;
        sqlite3_str_appendall(out,"<article><div class='notice-meta'><span class='tag'>");
        text(out,col(s,2));
        sqlite3_str_appendall(out,"</span><span>");
        text(out,col(s,3));
        sqlite3_str_appendall(out,"</span><time>");
        text(out,col(s,4));
        sqlite3_str_appendall(out,"</time></div><h3>");
        text(out,col(s,5));
        sqlite3_str_appendall(out,"</h3><p>");
        text(out,col(s,6));
        sqlite3_str_appendall(out," · ");
        text(out,col(s,7));
        sqlite3_str_appendall(out,"</p><p>");
        text(out,col(s,8));
        sqlite3_str_appendall(out,"</p>");
        const char *photo=col(s,9);
        if(!strncmp(photo,"data:image/jpeg;base64,",23)||!strncmp(photo,"data:image/png;base64,",22)
           ||!strncmp(photo,"data:image/webp;base64,",23)){
            sqlite3_str_appendall(out,"<img class='photo' alt='物品照片' src='");
            text(out,photo);
            sqlite3_str_appendall(out,"'>");
        }
        if(sqlite3_column_int(s,1))
            sqlite3_str_appendf(out,"<div><button type='button' onclick='edit(%d)'>管理公告</button></div>",sqlite3_column_int(s,0));
        sqlite3_str_appendall(out,"</article>");
    }
    sqlite3_finalize(s);
    if(!count)sqlite3_str_appendall(out,"<p class='empty'>目前沒有符合的公告。</p>");
}

static void task_button(sqlite3_str *out,const char *label,const char *action,int pid,int id,int stage){
    sqlite3_str_appendf(out,"<button type='button' onclick='boardAction({op:&quot;%s&quot;,pid:%d,id:%d,stage:%d})'>%s</button>",
        action,pid,id,stage,label);
}

void board(sqlite3_str *out,int pid){
    sqlite3_stmt *members=query("select u.name,u.id=$u,count(*) over() from members m join users u on u.id=m.uid "
                                "where m.pid=$pid order by u.name,u.id");
    sqlite3_bind_int(members,sqlite3_bind_parameter_index(members,"$pid"),pid);
    int first=1;
    while(sqlite3_step(members)==SQLITE_ROW){
        if(first)sqlite3_str_appendf(out,"<section class='member-roster'><h3>成員名單 · %d 人</h3><ul>",sqlite3_column_int(members,2));
        first=0;
        sqlite3_str_appendall(out,"<li>");
        text(out,col(members,0));
        sqlite3_str_appendall(out,sqlite3_column_int(members,1)?"（你）</li>":"</li>");
    }
    sqlite3_finalize(members);
    sqlite3_str_appendall(out,"</ul></section></article><div class='taskboard'>");
    static const char *stages[]={"待認領","進行中","已完成"};
    sqlite3_stmt *tasks=query("select t.id,t.title,t.due,t.owner=$u,coalesce(u.name,'尚無負責人') from tasks t "
        "left join users u on u.id=t.owner where t.pid=$pid and t.stage=$stage order by t.due,t.id");
    sqlite3_bind_int(tasks,sqlite3_bind_parameter_index(tasks,"$pid"),pid);
    for(int stage=0;stage<3;stage++){
        sqlite3_str_appendf(out,"<section><h3>%s</h3>",stages[stage]);
        sqlite3_bind_int(tasks,sqlite3_bind_parameter_index(tasks,"$stage"),stage);
        while(sqlite3_step(tasks)==SQLITE_ROW){
            int id=sqlite3_column_int(tasks,0);
            sqlite3_str_appendall(out,"<article><small>");
            text(out,col(tasks,2));
            sqlite3_str_appendall(out," 截止</small><h3>");
            text(out,col(tasks,1));
            sqlite3_str_appendall(out,"</h3><p>");
            text(out,col(tasks,4));
            sqlite3_str_appendall(out,"</p><div class='actions'>");
            if(stage==0)task_button(out,"認領任務","groupClaim",pid,id,1);
            else if(sqlite3_column_int(tasks,3)){
                if(stage==1){
                    task_button(out,"完成","groupStage",pid,id,2);
                    task_button(out,"釋出","groupStage",pid,id,0);
                }else task_button(out,"繼續處理","groupStage",pid,id,1);
            }
            sqlite3_str_appendf(out,"<button type='button' onclick='addTask(%d)'>編輯任務</button>"
                "<button type='button' onclick='deleteTask(%d)'>刪除任務</button></div></article>",id,id);
        }
        sqlite3_reset(tasks);
        sqlite3_str_appendall(out,"</section>");
    }
    sqlite3_finalize(tasks);
    sqlite3_str_appendall(out,"</div>");
}

void quote_html(sqlite3_str *html){
    char *markup=sqlite3_str_finish(html);
    sqlite3_stmt *s=read_json("select json_quote($model)",markup?markup:"");
    if(sqlite3_step(s)!=SQLITE_ROW)fail(500,"頁面產生失敗");
    fputs(col(s,0),stdout);
    sqlite3_finalize(s);
    sqlite3_free(markup);
}

void print_notices(const char *ids){
    sqlite3_str *out=sqlite3_str_new(db);
    notices(out,ids);
    quote_html(out);
}

static void login_gate(sqlite3_str *out,const char *page){
    static const struct {const char *key,*title,*icon,*headline,*description;} gates[]={
        {"course","個人課表","▦","建立自己的每週課表","登入後可安排上課時間、教室，並查看衝堂提醒。"},
        {"expense","個人記帳","▤","開始記錄每一筆消費","登入後可依月份整理支出，查看各類別的消費金額。"},
        {"group","分組報告","▧","與組員一起規劃報告","登入後可加入專案、認領任務並更新進度。"}
    };
    for(size_t i=0;i<sizeof gates/sizeof gates[0];i++){
        if(strcmp(page,gates[i].key))continue;
        sqlite3_str_appendf(out,"<div class='bar pagehead'><h1>%s</h1></div>"
            "<article class='gate'><span aria-hidden='true' class='icon'>%s</span>"
            "<h2>%s</h2><p>%s</p><button type='button' onclick='auth()'>登入／註冊</button></article>",
            gates[i].title,gates[i].icon,gates[i].headline,gates[i].description);
    }
}

void print_views(const char *result,const char *summary,const char *next,const char *ids){
    char *page=value("select coalesce($j->>'page','home')");
    sqlite3_str *out=sqlite3_str_new(db);
    time_t taipei=time(NULL)+28800;
    struct tm local=*gmtime(&taipei);
    printf("\"clock\":\"%02d:%02d:%02d\",\"month\":\"%04d-%02d\",\"day\":\"%d\",",
           local.tm_hour,local.tm_min,local.tm_sec,local.tm_year+1900,local.tm_mon+1,(local.tm_wday+6)%7);
    Html *nav=sqlite3_str_new(db);
    navigation(nav,page);
    printf("\"nav\":");
    quote_html(nav);
    putchar(',');
    if(!user)login_gate(out,page);
    if(!strcmp(page,"home"))home(out,summary,next);
    if(user && !strcmp(page,"course")){
        record_filters(out,page);
        timetable(out);
    }
    if(user && !strcmp(page,"expense")){
        record_filters(out,page);
        expense_view(out,summary,result);
    }
    if(!strcmp(page,"lost")){
        record_filters(out,page);
        notices(out,ids);
        append(out,"</div>");
    }
    if(user && !strcmp(page,"group"))group_page(out,result);
    if(!strcmp(page,"food"))food_page(out);
    if(!strcmp(page,"bus"))bus_page(out);
    printf("\"markup\":");
    quote_html(out);
    printf(",\"authForms\":[");
    for(int signup=0;signup<=1;signup++){
        if(signup)putchar(',');
        sqlite3_str *form=sqlite3_str_new(db);
        if(signup)sqlite3_str_appendall(form,"<label>暱稱<input name='name' type='text' value='' required></label>");
        sqlite3_str_appendall(form,"<label>電子郵件<input name='email' type='email' value='' required></label>"
            "<label>密碼<input name='password' type='password' value='' required minlength='8' maxlength='256'></label>");
        if(signup)sqlite3_str_appendall(form,"<label>確認密碼<input name='confirm' type='password' value='' required></label>");
        sqlite3_str_appendf(form,"<button type='button' onclick='auth(%s)'>%s</button>",
            signup?"false":"true",signup?"已有帳號？登入":"第一次使用？建立帳號");
        quote_html(form);
    }
    putchar(']');
    free(page);
}
