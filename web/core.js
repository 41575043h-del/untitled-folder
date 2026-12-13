const $=id=>document.getElementById(id);
const esc=v=>String(v??'').replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
const pages=['home','course','expense','food','lost','group','bus'];
let state={user:null,rows:[]},month,cat='',day,term='',noticeStatus='',noticeType='',mine=false;
const page=()=>pages.includes(location.hash.slice(1).split('?')[0])?location.hash.slice(1).split('?')[0]:'home';
async function requestData(payload,signal){
 const res=await fetch('/api',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(payload),signal});
 const result=await res.json();
 if(!res.ok)throw Error(result.error||'無法完成操作');
 return result;
}
let revision=0,formRevision=0;
async function api(payload={}){
 const version=++revision;
 const route=page();
 const result=await requestData({page:route,projectId,invite:inviteCode(),foodMode,meal,budget,walk,selected,radius,day,month,cat,term,mine,noticeType,noticeStatus,...payload});
 if(version!==revision)return;
 state=result;
 state.route=route;
 month??=state.month;
 day??=state.day;
}
async function reloadView(){
 try{await api();render()}catch(error){alert(error.message)}
}
function show(title,html,submit,label='儲存'){
 $('formTitle').textContent=title;$('fields').innerHTML=html;$('error').textContent='';const btn=$('form').querySelector('.primary');btn.textContent=label;
 $('form').onsubmit=async e=>{e.preventDefault();btn.disabled=true;try{await submit(Object.fromEntries(new FormData(e.target)));$('modal').close();render()}catch(err){$('error').textContent=err.message}finally{btn.disabled=false}};
 if(!$('modal').open)$('modal').showModal();
}
async function openForm(title,kind,id,submit,label){
 const current=state,pid=projectId,version=++formRevision;
 try{
  const html=await requestData({op:'form',kind,id,day,pid});
  if(version===formRevision&&current===state&&pid===projectId&&page()===state.route)show(title,html,submit,label);
 }catch(e){alert(e.message)}
}
function edit(id=0){
 if(!state.user)return auth();
 const kind=page(),d=state.rows.find(r=>r.id===id)?.data||{};
 openForm((id?'編輯':'新增')+document.querySelector('.pagehead h1').textContent,kind,id,async data=>{
  if(kind==='lost')await prepareLost(data,d);
  await api({op:'save',id,kind,data});
 });
}
async function removeRow(id){if(confirm('確定刪除這筆資料？'))try{await api({op:'delete',kind:page(),id});$('modal').close();render()}catch(e){$('error').textContent=e.message}}
