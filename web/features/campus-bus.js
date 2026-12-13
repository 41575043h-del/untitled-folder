let shuttleDirection=0;
async function refreshShuttle(){
 const panel=$('next-shuttle');
 if(!panel||document.hidden)return;
 try{
  const bus=await requestData({op:'bus'});
  if(panel.isConnected){state.bus=bus;panel.innerHTML=bus.routes[shuttleDirection].panel}
 }catch{panel.textContent='無法更新班次，請參考下方時刻表。'}
}
function scheduleBusUpdate(){
 setTimeout(()=>{refreshShuttle();scheduleBusUpdate()},60100-Date.now()%60000);
}
scheduleBusUpdate();
document.addEventListener('visibilitychange',refreshShuttle);
function shuttle(){
 const route=state.bus.routes[shuttleDirection];
 $('direction').selectedIndex=shuttleDirection;
 $('next-shuttle').innerHTML=route.panel;
 $('bus-source').insertAdjacentHTML('beforebegin',route.schedule);
}
