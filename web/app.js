function render(){
 if(state.route&&state.route!==page())return;
 if(nearbyMap){nearbyMap.remove();nearbyMap=null}dots=[];
 const p=page();document.body.dataset.page=p;$('account').textContent=state.user?state.user+' · 登出':'登入／註冊';
 $('nav').innerHTML=state.nav;
 $('view').innerHTML=state.markup;
 if(p==='ai')campusAssistant();
 if(p==='group'){
  projectId=state.projectId||0;
  if(projectId&&inviteCode())history.replaceState(null,'','#group');
 }
 if(p==='bus'&&$('direction'))shuttle();
 if(p==='food')food();
}
window.addEventListener('hashchange',reloadView);api().then(render).catch(e=>{$('view').textContent='無法載入本機資料。請以 start.command 啟動網站。'});
