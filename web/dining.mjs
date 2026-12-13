import Pbf from './vendor/pbf.mjs';
import {VectorTile} from './vendor/vector-tile.mjs';

const kinds={restaurant:'餐廳',fast_food:'速食',cafe:'咖啡館',food_court:'美食廣場',ice_cream:'冰品',bakery:'烘焙',bar:'酒吧',pub:'餐酒館'};
const zoom=14;
export function decodePlaces(bytes,x,y){
 const layer=new VectorTile(new Pbf(bytes)).layers.poi;
 const places=[];
 for(let i=0;i<(layer?.length||0);i++){
  const feature=layer.feature(i),p=feature.properties;
  const type=kinds[p.subclass]||kinds[p.class], name=p['name:zh-Hant']||p['name:zh']||p.name;
  if(!type||!name||feature.type!==1)continue;
  const geom=feature.toGeoJSON(x,y,zoom).geometry;
  if(geom.type!=='Point')continue;
  const [lon,lat]=geom.coordinates;
  places.push({name,type,lat,lon});
 }
 return places;
}
const cache=new Map();
let template='';
export async function fetchDining(tiles,signal){
 if(!template){
  const response=await fetch('https://tiles.openfreemap.org/planet',{signal});
  if(!response.ok)throw Error('圖區索引載入失敗');
  template=(await response.json()).tiles[0];
 }
 const groups=await Promise.allSettled(tiles.map(async ([x,y])=>{
  const key=x+'/'+y;
  if(cache.has(key))return cache.get(key);
  const url=template.replace('{z}',zoom).replace('{x}',x).replace('{y}',y);
  const response=await fetch(url,{signal});
  if(!response.ok)throw Error('圖區載入失敗');
  const records=decodePlaces(new Uint8Array(await response.arrayBuffer()),x,y);
  if(cache.size>=100)cache.delete(cache.keys().next().value);
  cache.set(key,records);return records;
 }));
 return {records:groups.flatMap(g=>g.status==='fulfilled'?g.value:[]),partial:groups.some(g=>g.status==='rejected')};
}
