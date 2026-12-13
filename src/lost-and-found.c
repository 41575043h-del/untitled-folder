#include "daily.h"

char *matching_notices(void){
    return value(
        "SELECT json_group_array(id) FROM (SELECT id FROM records WHERE kind='lost'"
        " AND (NOT coalesce($j->>'mine',0) OR uid=$u)"
        " AND (coalesce($j->>'noticeType','')='' OR data->>'type'=$j->>'noticeType')"
        " AND (coalesce($j->>'noticeStatus','')='' OR data->>'status'=$j->>'noticeStatus')"
        " AND (coalesce($j->>'term','')='' OR instr(data->>'title',$j->>'term')"
        " OR instr(data->>'place',$j->>'term') OR instr(data->>'category',$j->>'term'))"
        " ORDER BY id DESC)");
}
