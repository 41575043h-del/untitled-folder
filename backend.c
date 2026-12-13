#include "src/ui.h"
#include <unistd.h>
#include <limits.h>

int main(void){
    char path[PATH_MAX]; const char *script=getenv("SCRIPT_FILENAME");
    if(!script || !realpath(script,path))return 1;
    *strrchr(path,'/')=0; *strrchr(path,'/')=0;
    if(chdir(path)||sqlite3_open("data/daily.sqlite",&db)!=SQLITE_OK)fail(500,"無法開啟資料庫");
    sqlite3_busy_timeout(db,5000);
    if(sqlite3_exec(db,"create table if not exists users(id integer primary key,email text unique collate nocase,name text,salt text,hash text);create table if not exists sessions(token text primary key,uid integer,expires integer);create table if not exists records(id integer primary key,uid integer,kind text,data text);",NULL,NULL,NULL))fail(500,"資料庫初始化失敗");
    long len=atol(getenv("CONTENT_LENGTH")?getenv("CONTENT_LENGTH"):"0");
    if(len<0||len>1500000)fail(413,"資料太大");
    body=calloc(len+1,1);
    if(!body||fread(body,1,len,stdin)!=(size_t)len)fail(400,"讀取失敗");
    if(!len)body="{}";
    if(strcmp(value("select json_valid($j)"),"1"))fail(400,"格式錯誤");
    char token[65]=""; const char *cookie=getenv("HTTP_COOKIE");
    if(cookie && (cookie=strstr(cookie,"sid=")))sscanf(cookie+4,"%64[0-9a-f]",token);
    user=atoi(value(sqlite3_mprintf("select uid from sessions where token=%Q and expires>unixepoch()",token)));
    write_sql("create table if not exists projects(id integer primary key,title text not null,code text unique not null)");
    write_sql("create table if not exists members(pid integer,uid integer,primary key(pid,uid))");
    write_sql("create table if not exists tasks(id integer primary key,pid integer,title text,due text,owner integer,stage integer default 0)");
    if(!*value("select name from sqlite_master where type='table' and name='project_owners'")){
        write_sql("begin immediate");
        write_sql("create table if not exists project_owners(pid integer primary key,uid integer not null)");
        // The creator was inserted as the first membership in the project creation transaction.
        write_sql("insert or ignore into project_owners select p.id,(select m.uid from members m where m.pid=p.id order by m.rowid limit 1) from projects p");
        write_sql("commit");
    }
    char *op=value("select $j->>'op'");
    if(*op && (!getenv("CONTENT_TYPE")||strncmp(getenv("CONTENT_TYPE"),"application/json",16)))fail(415,"需要 JSON 格式");
    if(!strcmp(op,"form")){print_form();return 0;}
    if(!strcmp(op,"dining")){print_dining();return 0;}
    if(!strcmp(op,"nearby")){
        if(strcmp(value("select json_type($j,'$.points')"),"array"))fail(400,"地點格式錯誤");
        print_nearby();
        return 0;
    }
    if(!strcmp(op,"bus")){
        printf("%s",JSON_HEADER);
        print_bus(time(NULL));
        return 0;
    }
    if(!strcmp(op,"notices")){
        char *ids=matching_notices();
        printf("%s",JSON_HEADER);
        if(!strcmp(value("select $j->>'page'"),"lost"))print_notices(ids);
        else fputs(ids,stdout);
        return 0;
    }
    if(!strcmp(op,"signup")||!strcmp(op,"login"))auth(!strcmp(op,"signup"));
    else if(!strcmp(op,"logout")){
        write_sql(sqlite3_mprintf("delete from sessions where token=%Q",token));
        puts("Set-Cookie: sid=; Path=/; Max-Age=0; HttpOnly; SameSite=Strict\r");
        user=0;
    }else if(!strncmp(op,"group",5))group_action(op);
    else if(*op)record_action(op);
    write_sql("begin");
    char *result=value("select json_object('projects',(select json_group_array(json_object('id',p.id,'title',p.title,'code',p.code,'canDelete',exists(select 1 from project_owners o where o.pid=p.id and o.uid=$u),'completed',(select count(*) from tasks where pid=p.id and stage=2),'members',"
        "(select json_group_array(json_object('id',member.id,'name',member.name,'mine',member.id=$u)) "
        "from (select u.id,u.name from members roster join users u on u.id=roster.uid "
        "where roster.pid=p.id order by u.name,u.id) member),'tasks',(select json_group_array(json_object('id',t.id,'title',t.title,'due',t.due,'stage',t.stage,'mine',t.owner=$u,'owner',(select name from users where id=t.owner))) from (select * from tasks where pid=p.id order by due,id) t))) from projects p join members m on m.pid=p.id where m.uid=$u),'user',(select name from users where id=$u),'rows',(select json_group_array(json_object('id',id,'mine',uid=$u,'kind',kind,'data',json(data))) from (select * from records where (uid=$u or kind='lost') and (kind!='expense' or ((data->>'date') like coalesce($j->>'month',strftime('%Y-%m','now','+8 hours'))||'%' and (coalesce($j->>'cat','')='' or data->>'category'=$j->>'cat'))) order by data->>'date' desc,data->>'start',id desc)))");
    char *summary=expense_summary(),*next=next_course(),*ids=matching_notices();
    printf("%s{\"expense\":%s,\"nextCourse\":%s,\"noticeIds\":%s,\"bus\":",JSON_HEADER,summary,next,ids);
    print_bus(time(NULL));
    putchar(',');
    print_views(result,summary,next,ids);
    printf(",%s",result+1);
    write_sql("commit");
    sqlite3_close(db);
}
