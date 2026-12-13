#include "ui.h"
#include <ctype.h>

typedef struct {
    const char *name,*address,*type;
    int budget,walk;
} Shop;

static const Shop shops[]={
    {"許記生煎包","龍泉街19號","小吃",80,6},
    {"師園鹽酥雞","師大路39巷14號","小吃",120,5},
    {"燈籠滷味創始店","師大路49巷9號","小吃",120,6},
    {"台南鮮魚意麵","師大路45號","正餐",150,5},
    {"寶島牛肉麵","龍泉街32號","正餐",200,7},
    {"阿諾可麗餅","師大路39巷1號","甜點",100,4},
    {"好好味冰火菠蘿油","龍泉街19-1號","甜點",80,6},
    {"牛魔王牛排館一店","師大路49巷8號","正餐",250,6}
};

static void number_filter(Html *out,const char *key,const char *title,int current,
                          int unlimited,const int choices[3],const char *unit){
    format_html(out,"<select aria-label='%s' onchange='%s=Number(this.value);reloadView()'>"
                    "<option value='%d'>%s不限</option>",title,key,unlimited,title);
    for(int i=0;i<3;i++)
        format_html(out,"<option value='%d'%s>%d %s</option>",choices[i],
                    choices[i]==current?" selected":"",choices[i],unit);
    append(out,"</select>");
}

static void shop_details(Html *out,const Shop *shop){
    char *address=sqlite3_mprintf("台北市大安區%s %s",shop->address,shop->name);
    Html *encoded=sqlite3_str_new(db);
    for(const unsigned char *p=(unsigned char *)address;*p;p++){
        if(isalnum(*p)||strchr("-._~",*p))sqlite3_str_appendchar(encoded,1,*p);
        else format_html(encoded,"%%%02X",(unsigned)*p);
    }
    char *q=sqlite3_str_finish(encoded);
    format_html(out,"<article><h2>%s</h2><p>%s</p>"
        "<iframe title='店家位置' src='https://maps.google.com/maps?q=%s&amp;output=embed'></iframe>"
        "<a class='link' target='_blank' rel='noopener' href='https://www.google.com/maps/dir/?api=1&amp;destination=%s&amp;travelmode=walking'>"
        "開啟步行導航</a></article>",shop->name,shop->address,q,q);
    sqlite3_free(q);
    sqlite3_free(address);
}

static void campus(Html *out){
    char *meal=value("select $j->>'meal'");
    int budget=atoi(value("select coalesce($j->>'budget',999)"));
    int walk=atoi(value("select coalesce($j->>'walk',99)"));
    int selected=atoi(value("select $j->>'selected'"));
    static const char *types[]={"正餐","小吃","甜點"};
    append(out,"<p>以師大校本部和平東路校門為起點。預算與步行分鐘為展示估算。</p>"
        "<div class='filters'><select aria-label='餐點' onchange='meal=this.value;reloadView()'>"
        "<option value=''>全部餐點</option>");
    for(int i=0;i<3;i++)
        format_html(out,"<option%s>%s</option>",!strcmp(types[i],meal)?" selected":"",types[i]);
    append(out,"</select>");
    number_filter(out,"budget","預算",budget,999,(int[]){100,150,200},"元內");
    number_filter(out,"walk","步行",walk,99,(int[]){5,7,10},"分鐘內");
    append(out,"</div>");

    enum { SHOP_COUNT=sizeof shops/sizeof shops[0] };
    int ids[SHOP_COUNT],count=0,picked=-1;
    for(int i=0;i<SHOP_COUNT;i++){
        const Shop *s=&shops[i];
        if(s->budget>budget || s->walk>walk || (*meal && strcmp(s->type,meal)))continue;
        ids[count++]=i;
        if(picked<0 || i==selected)picked=i;
    }
    free(meal);
    printf("\"selected\":%d,",picked);
    if(!count)append(out,"<p class='empty'>沒有符合條件的店家，請調整篩選。</p>");
    else{
        append(out,"<div class='mapgrid'><div>");
        for(int n=0;n<count;n++){
            int i=ids[n];
            const Shop *s=&shops[i];
            format_html(out,"<button class='shop %s' onclick='selected=%d;reloadView()'>"
                "<b>%s</b><br><small>%s · NT$ %d · 約 %d 分鐘</small></button>",
                i==picked?"picked":"",i,s->name,s->type,s->budget,s->walk);
        }
        append(out,"</div>");
        shop_details(out,&shops[picked]);
        append(out,"</div>");
    }
    append(out,"<small><a href='https://www-ws.gov.taipei/001/Upload/409/relfile/10162/9492232/b748dd21-6e8e-4c34-84ff-c67692aae2ac.pdf'"
        " target='_blank' rel='noopener'>店址資料來源 · 臺北市政府商圈店家名單</a></small>");
}

static void nearby_controls(Html *out){
    static const int choices[]={300,500,1000,2000};
    int radius=atoi(value("select coalesce($j->>'radius',500)"));
    append(out,"<article><h2>探索附近餐廳</h2><p>允許定位後，會向 OpenFreeMap 下載附近圖區，並將座標送至本站計算附近店家距離。</p>"
        "<div class='filters'><button id='locate' class='primary' onclick='locate()'>使用裝置位置</button>"
        "<fieldset class='radius-picker'><legend>搜尋半徑</legend><div>");
    for(int i=0;i<4;i++){
        int n=choices[i];
        format_html(out,"<label><input type='radio' name='near-radius' value='%d'%s "
            "onchange='radius=Number(this.value);searchNearby()'><span>%d %s</span></label>",
            n,n==radius?" checked":"",n<1000?n:n/1000,n<1000?"公尺":"公里");
    }
    append(out,"</div></fieldset></div><small id='location-message'></small></article>");
    Html *results=sqlite3_str_new(db);
    append(results,"<p class='filters'><span id='search-message'></span> "
        "<button id='retry' type='button' onclick='searchNearby()'>重新搜尋</button></p>"
        "<div class='mapgrid'><div class='near-list' id='places'></div><div>"
        "<div id='near-map' aria-label='附近餐廳地圖'></div><small>圖資 OpenFreeMap · OpenMapTiles · © "
        "<a href='https://www.openstreetmap.org/copyright' target='_blank' rel='noopener'>OpenStreetMap 貢獻者 · ODbL</a>"
        "</small><br><small id='tile-note'></small><p id='directions'></p></div></div>");
    printf("\"nearby\":");
    quote_html(results);
    putchar(',');
}

void food_page(Html *out){
    heading(out,"美食地圖",NULL,NULL);
    append(out,"<div class='filters'><button type='button' onclick='foodMode=&quot;nearby&quot;;reloadView()'>我的附近</button>"
        "<button type='button' onclick='foodMode=&quot;campus&quot;;reloadView()'>師大推薦</button></div>");
    if(!strcmp(value("select $j->>'foodMode'"),"campus"))campus(out);
    else nearby_controls(out);
}
