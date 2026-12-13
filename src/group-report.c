#include "daily.h"

void group_action(const char *op){
    if(!user)fail(401,"請先登入");
    write_sql("begin immediate");
    if(!strcmp(op,"groupCreate")){
        if(!atoi(value("select length(trim($j->>'title')) between 1 and 100")))fail(400,"請輸入專案名稱（最多 100 字）");
        write_sql("insert into projects(title,code) values(trim($j->>'title'),lower(hex(randomblob(16))))");
        int pid=(int)sqlite3_last_insert_rowid(db);
        write_sql(sqlite3_mprintf("insert into members values(%d,$u)",pid));
        write_sql(sqlite3_mprintf("insert into project_owners values(%d,$u)",pid));
    }else if(!strcmp(op,"groupLeave")){
        if(!*value("select m.uid from members m join projects p on p.id=m.pid where m.pid=$j->>'pid' and m.uid=$u and p.code=$j->>'code'"))fail(403,"目前不是此專案的成員");
        if(*value("select uid from project_owners where pid=$j->>'pid' and uid=$u")){
            write_sql("update project_owners set uid=$j->>'successor' where pid=$j->>'pid' and exists(select 1 from members where pid=$j->>'pid' and uid=$j->>'successor' and uid!=$u)");
            if(!sqlite3_changes(db))fail(409,"請選擇仍在專案中的其他成員接手");
        }
        write_sql("update tasks set owner=null,stage=0 where pid=$j->>'pid' and owner=$u and stage=1");
        write_sql("delete from members where pid=$j->>'pid' and uid=$u");
    }else if(!strcmp(op,"groupDelete")){
        if(!*value("select p.id from projects p join project_owners o on o.pid=p.id where p.id=$j->>'pid' and p.code=$j->>'code' and o.uid=$u"))fail(403,"只有專案負責人可以刪除此報告");
        write_sql("delete from tasks where pid=$j->>'pid'");
        write_sql("delete from members where pid=$j->>'pid'");
        write_sql("delete from project_owners where pid=$j->>'pid'");
        write_sql("delete from projects where id=$j->>'pid'");
    }else if(!strcmp(op,"groupJoin")){
        if(!*value("select id from projects where code=$j->>'code'"))fail(404,"邀請連結無效");
        write_sql("insert or ignore into members select id,$u from projects where code=$j->>'code'");
    }else{
        if(!*value("select pid from members where pid=$j->>'pid' and uid=$u"))fail(403,"需要專案成員權限");
        if(!strcmp(op,"groupRename")){
            if(!*value("select uid from project_owners where pid=$j->>'pid' and uid=$u"))fail(403,"只有專案負責人可以更名");
            if(!atoi(value("select length(trim($j->>'title')) between 1 and 100")))fail(400,"請輸入報告名稱（最多 100 字）");
            write_sql("update projects set title=trim($j->>'title') where id=$j->>'pid'");
        }else if(!strcmp(op,"groupTaskDelete")){
            write_sql("delete from tasks where pid=$j->>'pid' and id=$j->>'id'");
        }else if(!strcmp(op,"groupTask")||!strcmp(op,"groupTaskEdit")){
            if(!atoi(value("select length(trim($j->>'title')) between 1 and 150 and date($j->>'due','+0 days')=$j->>'due'")))fail(400,"請確認任務名稱與截止日期");
            if(!strcmp(op,"groupTaskEdit"))
                write_sql("update tasks set title=trim($j->>'title'),due=$j->>'due' where pid=$j->>'pid' and id=$j->>'id'");
            else write_sql("insert into tasks(pid,title,due) values($j->>'pid',trim($j->>'title'),$j->>'due')");
        }else if(!strcmp(op,"groupClaim")){
            write_sql("update tasks set owner=$u,stage=1 where pid=$j->>'pid' and id=$j->>'id' and owner is null");
        }else if(!strcmp(op,"groupStage")){
            write_sql("update tasks set stage=$j->>'stage',owner=case when $j->>'stage'=0 then null else owner end where pid=$j->>'pid' and id=$j->>'id' and owner=$u and $j->>'stage' in (0,1,2)");
        }else fail(400,"未知操作");
        if(!sqlite3_changes(db))fail(409,"任務已變更，請更新看板");
    }
    write_sql("commit");
}
