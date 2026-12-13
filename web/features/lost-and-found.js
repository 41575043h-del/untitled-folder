let noticeRequest=0;
async function refreshNotices(){
 const version=++noticeRequest;
 const current=state;
 try{
  const markup=await requestData({op:'notices',page:'lost',term,noticeType,noticeStatus,mine});
  if(version!==noticeRequest||state!==current||page()!=='lost')return;
  $('list').innerHTML=markup;
 }catch(error){if(page()==='lost')$('list').textContent=error.message}
}
async function prepareLost(data,d){
 data.photo=d.photo||'';if(data.image.size){if(data.image.size>900000||!['image/jpeg','image/png','image/webp'].includes(data.image.type))throw Error('請選擇 900 KB 以內的 PNG、JPEG 或 WebP 圖片');data.photo=await new Promise((resolve,reject)=>{const reader=new FileReader();reader.onload=()=>resolve(reader.result);reader.onerror=()=>reject(Error('照片讀取失敗'));reader.readAsDataURL(data.image)})}delete data.image
}
