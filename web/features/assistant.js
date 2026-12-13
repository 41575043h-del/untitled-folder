// Nearest example by cosine similarity over character bigrams.
const campusTopics={
 bus:['下一班校車幾點','公館到和平','和平到公館','接駁車','搭車','班次','公館校區','校車時刻表'],
 course:['下一堂課','下堂課','今天有什麼課','明天有課嗎','課表','今天上什麼','教室在哪','幾點上課','今天的課'],
 lost:['失物招領','撿到東西','遺失','弄丟','不見了','學生證','錢包','丟了','找不到手機'],
 food:['午餐吃什麼','晚餐推薦','早餐','美食地圖','附近餐廳','咖啡','飲料','吃飯','肚子餓','甜點'],
 group:['分組報告','小組任務','我的專案','分工','作業進度','邀請組員']
};
function campusIntent(question){
 function grams(s){
  const pairs=new Set();
  for(let i=1;i<s.length;i++)pairs.add(s.slice(i-1,i+1));
  return pairs;
 }
 const query=grams(question.replace(/[\s，。？！?]/g,''));
 let best=0,topic;
 for(const [name,examples] of Object.entries(campusTopics)){
  for(const example of examples){
   const features=grams(example);
   const hits=[...features].filter(pair=>query.has(pair)).length;
   const score=hits/Math.sqrt(features.size*query.size);
   if(score>best){best=score;topic=name}
  }
 }
 return topic;
}

async function campusAnswer(q){
 const topic=campusIntent(q);
 if(topic==='bus'){
  const {routes}=await requestData({op:'bus'});
  const direction=/往公館|到公館|去公館|和平.*公館|^從和平/.test(q)?0:/往和平|到和平|去和平|公館/.test(q)?1:null;
  return [routes.map((r,i)=>{
   const from=i?'公館 → 和平':'和平 → 公館';
   return from+'　'+(r.next?(r.date||'今天')+' '+r.next:'暫無已確認班次');
  }).filter((_,i)=>direction===null||direction===i).join('\n')+'\n依校車時刻表，異動請以校方公告為準。','bus','查看站點與班表'];
 }
 if(topic==='course'){
  if(!state.user)return ['請先登入，我就能查你的個人課表。','course','前往個人課表'];
  const {rows,day,clock}=await requestData({page:'ai'});
  const weekday=q.match(/(?:週|星期|禮拜)([一二三四五六日天])/);
  const d=weekday?'一二三四五六日天'.indexOf(weekday[1])%7:(Number(day)+(q.includes('明天')?1:0))%7;
  const next=/下堂|下一/.test(q);
  const classes=rows.filter(r=>r.kind==='course'&&Number(r.data.day)===d)
   .map(r=>r.data).filter(c=>!next||d!==Number(day)||c.start>=clock.slice(0,5))
   .sort((a,b)=>a.start.localeCompare(b.start));
  const lines=classes.slice(0,next?1:classes.length).map(c=>c.start+'–'+c.end+' '+c.title+' '+(c.room||'教室未填'));
  return ['週'+'一二三四五六日'[d]+'\n'+(lines.join('\n')||(next?'沒有待上課程。':'課表沒有排課。')),'course','開啟課表'];
 }
 if(topic==='lost'){
  const found=state.rows.filter(r=>r.kind==='lost'&&!['已領回','已找回','已結案'].includes(r.data.status))
   .map(r=>r.data).filter(item=>[item.title,item.category].some(s=>s&&s.length>=2&&q.includes(s)));
  return [found.length?found.slice(0,4).map(i=>[i.date,i.type,i.title,i.place].join(' ')).join('\n'):'可以到失物招領搜尋物品名稱、核對地點，或發布遺失與拾獲公告。','lost','查看失物招領'];
 }
 if(topic==='food'){
  const places=await (await fetch('/campus-dining.json')).json();
  const keyword=q.match(/咖啡|甜點|飲料|早餐/)?.[0]||'餐廳';
  const names=places.filter(p=>(p.type+p.name).includes(keyword)).slice(0,4).map(p=>p.name);
  return [names.length?'校園餐飲清單裡有這幾個選擇：\n'+names.join('、'):'試試美食地圖的餐點和預算篩選。','food','打開美食地圖'];
 }
 if(topic==='group')return ['進入分組報告，建立專案或輸入邀請碼加入小組，再從看板查看任務與分工。','group','前往分組報告'];
 return ['我目前能查校車、課表、失物、餐飲和分組報告。試試問「從和平到公館怎麼搭車？」'];
}

function campusAssistant(cloud=Boolean(state.user&&state.aiReady)){
 const history=[];
 const enabled=state.user&&state.aiReady;
 const root=$('assistant');
 root.innerHTML=`<div class="bar"><h2>✦ 師大專屬 AI</h2><button id="clear-chat">清除對話</button></div>
 <article>
 <div id="ai-mode"><button aria-pressed="${!cloud}">校園快查</button>
 <button aria-pressed="${cloud}">ChatGPT</button></div>
 <small id="ai-help">${cloud?'問題與最近 3 輪對話會送至 OpenAI。請勿輸入個資。回答可能有誤，校務資訊請以校方公告為準。':!state.aiReady?'ChatGPT 尚待管理員設定 API 金鑰，目前可使用校園快查。':!state.user?'登入後可使用 ChatGPT。校園快查免登入。':'校園快查使用站內資料，不會將問題送至 OpenAI。'} 切換模式或離開會清除對話。</small>
 <div role="log" id="chat-log"><p>${cloud?'嗨，我是師大日常的 AI 助理。想規劃選課、準備報告，還是安排讀書進度？':'嗨！我可以幫你查校車、課表、餐飲、失物和分組報告。'}</p></div>
 <div id="prompts">${cloud?'<button>怎麼安排大一選課？</button><button>幫我規劃分組報告</button><button>期中考怎麼準備？</button>':'<button>下一班校車幾點？</button><button>今天有什麼課？</button><button>午餐吃什麼？</button><button>學生證不見了</button>'}</div>
 <form id="ask-campus"><input aria-label="校園問題" maxlength="800" placeholder="輸入校園問題…" required autocomplete="off"><button class="primary">送出</button></form></article>`;
 const form=$('ask-campus'),input=form.querySelector('input'),log=$('chat-log');
 $('clear-chat').onclick=()=>campusAssistant(cloud);
 const [localButton,chatButton]=$('ai-mode').querySelectorAll('button');
 localButton.onclick=()=>{if(cloud)campusAssistant(false)};
 chatButton.disabled=!state.aiReady;
 chatButton.onclick=()=>{
  if(!enabled)return auth();
  if(!cloud)campusAssistant(true);
 };
 $('prompts').onclick=e=>{if(e.target.matches('button')&&!input.disabled){input.value=e.target.textContent;form.requestSubmit()}};
 form.onsubmit=async e=>{
  e.preventDefault();
  const q=input.value.trim();
  if(!q||input.disabled)return;
  const mine=document.createElement('p'),reply=document.createElement('p');
  mine.className='question';mine.textContent=q;reply.textContent='查詢中…';
  log.append(mine,reply);log.scrollTop=log.scrollHeight;
  input.value='';input.disabled=form.querySelector('button').disabled=true;
  try{
   let answer,route,label;
   if(cloud){
    const context=history.slice(-3).join('\n').slice(-3000);
    ({answer}=await requestData({op:'chat',question:q,history:context}));
    history.push('學生：'+q+'\n助理：'+answer);
   }else [answer,route,label]=await campusAnswer(q);
   reply.textContent=answer;
   if(route){
    const link=document.createElement('a');
    link.href='#'+route;link.textContent=label;
    reply.append(document.createElement('br'),link);
   }
  }catch(error){
   reply.textContent=cloud&&error.message&&!/fetch|network|json/i.test(error.message)
    ?error.message:'暫時無法取得資料，請稍後重試。';
   input.value=q;
  }
  log.scrollTop=log.scrollHeight;
  input.disabled=form.querySelector('button').disabled=false;
  input.focus({preventScroll:true});
 };
}
