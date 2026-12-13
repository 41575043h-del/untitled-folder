let projectId=0;
const inviteCode=()=>new URLSearchParams(location.hash.split('?')[1]).get('invite');
function createProject(){
 openForm('建立分組專案','groupCreate',0,d=>api({...d,op:'groupCreate'}));
}
async function boardAction(payload){
 try{await api(payload);render()}catch(e){alert(e.message)}
}
async function refreshBoard(trigger){
 const id=projectId;
 const previous=JSON.stringify(state.projects.find(p=>p.id===id));
 const notice=$('board-notice');
 trigger.disabled=true;
 notice.textContent='正在取得組員的最新進度…';
 try{
  await api();
  if(page()!=='group'||projectId!==id)return;
  render();
  const current=state.projects?.find(p=>p.id===id);
  const updated=$('board-notice');
  if(!current||!updated)return;
  updated.textContent=(previous===JSON.stringify(current)?'已是最新，成員與任務沒有異動':'已更新成員名單與任務進度')+' · '+state.clock;
 }catch{
  notice.textContent='更新失敗，目前顯示上次載入的資料。請檢查連線後重試。';
 }finally{trigger.disabled=false}
}
function addTask(id=0){
 const pid=projectId;
 openForm(id?'編輯任務':'新增分工任務','groupTask',id,d=>api({...d,op:id?'groupTaskEdit':'groupTask',pid,id}));
}
function deleteTask(id){
 const p=state.projects.find(p=>p.id===projectId);
 const task=p?.tasks.find(t=>t.id===id);
 if(task&&confirm('確定刪除任務「'+task.title+'」？刪除後無法復原。'))return boardAction({op:'groupTaskDelete',pid:p.id,id});
}
function renameProject(){
 const p=state.projects.find(p=>p.id===projectId);
 if(p?.canDelete)openForm('編輯報告名稱','groupRename',0,d=>api({...d,op:'groupRename',pid:p.id}));
}
async function deleteProject(){
 const project=state.projects.find(p=>p.id===projectId);
 if(!project?.canDelete)return;
 if(!confirm('確定刪除「'+project.title+'」？所有任務與成員名單都會移除，邀請連結也會失效。此操作無法復原。'))return;
 await boardAction({op:'groupDelete',pid:project.id,code:project.code});
}
function leaveProject(){
 const p=state.projects.find(project=>project.id===projectId);
 if(!p)return;
 openForm('退出「'+p.title+'」','groupLeave',0,
  d=>api({op:'groupLeave',pid:p.id,code:p.code,successor:Number(d.successor)||null}),'確認退出');
}
async function joinProject(){await boardAction({op:'groupJoin',code:inviteCode()})}
function shareProject(){
 const project=state.projects.find(p=>p.id===projectId);
 prompt('將邀請連結分享給組員',location.origin+location.pathname+'#group?invite='+project.code);
}

