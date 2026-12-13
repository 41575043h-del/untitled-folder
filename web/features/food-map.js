let selected=0,budget=999,walk=99,meal='';
let foodMode='nearby', radius=500, position=null, locating=false, searching=false;
let locationMessage='', searchMessage='', places=[], request=null, nearbyMap=null, mapLibrary=null;
let listHTML='';
function updateFood(){if(page()==='food')render()}
function locate(){
 if(locating)return;
 if(!navigator.geolocation){locationMessage='此瀏覽器無法定位，可切換至師大推薦。';updateFood();return}
 locating=true;locationMessage='正在取得裝置位置…';updateFood();
 navigator.geolocation.getCurrentPosition(({coords})=>{
  position={lat:coords.latitude,lon:coords.longitude,accuracy:Math.round(coords.accuracy)};
  locating=false;locationMessage='定位精度約 '+position.accuracy+' 公尺';searchNearby();
 },err=>{
  locating=false;locationMessage=err.code===1?'定位權限未開啟。請在瀏覽器網站設定允許定位後重試。':'無法取得位置，請確認裝置定位服務後重試。';updateFood();
 },{enableHighAccuracy:true,timeout:15000,maximumAge:30000});
}
async function searchNearby(){
 if(!position)return;
 request?.abort();
 const controller=new AbortController();request=controller;
 const timer=setTimeout(()=>controller.abort(),18000);
 places=[];listHTML='';searching=true;searchMessage='正在搜尋範圍內的餐飲店家…';updateFood();
 try{
  const lookup=records=>requestData({op:'dining',lat:position.lat,lon:position.lon,radius,records},controller.signal);
  const local=await lookup([]);
  if(request!==controller)return;
  places=local.places;listHTML=local.list;
  if(places.length){searchMessage='已找到 '+places.length+' 間，正在更新周邊圖資…';updateFood()}
  const {fetchDining}=await import('../dining.mjs');
  const {records,partial}=await fetchDining(local.tiles,controller.signal);
  if(request!==controller)return;
  const merged=await lookup(records);
  if(request!==controller)return;
  places=merged.places;listHTML=merged.list;
  searchMessage=(partial?'部分圖區尚未載入。':'')+(places.length?'半徑內共 '+places.length+' 間，依直線距離排序。':'目前沒有收錄的店家，可放大半徑或重新搜尋。');
 }catch{
  if(request===controller)searchMessage=places.length?'線上圖資未能更新，顯示本機收錄的 '+places.length+' 間。':'圖資未能載入，請重新搜尋。';
 }finally{clearTimeout(timer);if(request===controller){searching=false;updateFood()}}
}
function loadMapLibrary(){
 if(window.L)return Promise.resolve();
 if(!mapLibrary)mapLibrary=new Promise((resolve,reject)=>{
  const link=document.createElement('link');link.rel='stylesheet';link.href='/vendor/leaflet.css';document.head.append(link);
  const script=document.createElement('script');script.src='/vendor/leaflet.js';script.onload=resolve;script.onerror=()=>{mapLibrary=null;reject(Error())};document.head.append(script);
 });
 return mapLibrary;
}
let dots=[];
function selectPlace(i){
 dots[i]?.openPopup();
 document.querySelectorAll('.near-place').forEach((el,n)=>el.classList.toggle('picked',n===i));
 $('directions').innerHTML=navigation(i);
}
function navigation(i){
 if(i<0)return '';
 const p=places[i];return '<a class="link" target="_blank" rel="noopener" href="https://www.google.com/maps/dir/?api=1&origin='+position.lat+','+position.lon+'&destination='+p.lat+','+p.lon+'&travelmode=walking">步行前往 '+esc(p.name)+'</a>';
}
async function drawNearby(el){
 try{
  await loadMapLibrary();if(!el.isConnected)return;
  const center=[position.lat,position.lon], L=window.L;
  nearbyMap=L.map(el,{scrollWheelZoom:false,preferCanvas:true}).setView(center,16);L.tileLayer('https://tile.openstreetmap.org/{z}/{x}/{y}.png',{attribution:'© <a href="https://www.openstreetmap.org/copyright">OpenStreetMap</a>'}).on('tileerror',()=>{const note=$('tile-note');if(note)note.textContent='街道底圖未能完整載入，定位點與搜尋範圍仍可查看。'}).addTo(nearbyMap);
  const circle=L.circle(center,{radius,color:'#315986',weight:2,fillOpacity:0.06}).addTo(nearbyMap);
  nearbyMap.fitBounds(circle.getBounds(),{padding:[10,10]});
  L.circleMarker(center,{radius:8,color:'white',weight:3,fillColor:'#305da6',fillOpacity:1}).addTo(nearbyMap).bindTooltip('裝置位置');
  dots=places.map((p,i)=>L.circleMarker([p.lat,p.lon],{radius:6,color:'#fff',fillColor:'#861d36',fillOpacity:1,weight:1}).addTo(nearbyMap).bindPopup(esc(p.name)+' · '+Math.round(p.distance)+' 公尺',{autoPan:false}).on('click',()=>selectPlace(i)));
 }catch{if(el.isConnected)el.textContent='地圖載入失敗，可使用下方店家清單與導航。'}
}
function food(){
 if(!state.nearby){selected=state.selected;return}
 $('locate').disabled=locating;
 if(position)$('locate').textContent='重新定位';
 $('location-message').textContent=locationMessage;
 document.querySelectorAll('[name=near-radius]').forEach(el=>el.checked=Number(el.value)===radius);
 if(!position)return;
 $('view').insertAdjacentHTML('beforeend',state.nearby);
 $('search-message').textContent=searchMessage;
 if(searching)$('retry').remove();
 $('places').innerHTML=listHTML;
 drawNearby($('near-map'));
}
