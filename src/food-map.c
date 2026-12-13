#include "ui.h"
#include <math.h>

typedef struct {int index; double distance;} Match;

static int nearest_first(const void *left,const void *right){
    const Match *a=left,*b=right;
    if(a->distance==b->distance)return a->index-b->index;
    return a->distance<b->distance?-1:1;
}

static double meters(double lat,double lon,double y,double x){
    const double rad=3.141592653589793/180;
    double dy=sin((y-lat)*rad/2),dx=sin((x-lon)*rad/2);
    double a=dy*dy+cos(lat*rad)*cos(y*rad)*dx*dx;
    return 12742000*asin(sqrt(fmin(1,a)));
}

void print_nearby(void){
    double lat=atof(value("select $j->>'lat'")),lon=atof(value("select $j->>'lon'"));
    int radius=atoi(value("select $j->>'radius'"));
    if(fabs(lat)>90 || fabs(lon)>180 || radius<1 || radius>2000)fail(400,"座標或半徑有誤");
    sqlite3_stmt *points=query("SELECT key,value->>0,value->>1 FROM json_each($j,'$.points')");
    int size=atoi(value("select json_array_length($j,'$.points')"));
    Match *matches=calloc(size+1,sizeof *matches);
    if(!matches)fail(500,"記憶體不足");
    int count=0,rc;
    while((rc=sqlite3_step(points))==SQLITE_ROW){
        int index=sqlite3_column_int(points,0);

        double d=meters(lat,lon,sqlite3_column_double(points,1),sqlite3_column_double(points,2));
        if(d<=radius)matches[count++]=(Match){index,d};
    }
    sqlite3_finalize(points);
    if(rc!=SQLITE_DONE)fail(400,"地點格式錯誤");
    qsort(matches,count,sizeof *matches,nearest_first);
    printf("%s[",JSON_HEADER);
    for(int i=0;i<count;i++)printf("%s[%d,%.9f]",i?",":"",matches[i].index,matches[i].distance);
    puts("]");
    free(matches);
}

// Web Mercator bounds for OpenFreeMap zoom 14. Wrap longitude at the date line.
static int tile_y(double latitude){
    double r=fmax(-85,fmin(85,latitude))*3.141592653589793/180;
    return (int)floor((1-asinh(tan(r))/3.141592653589793)*8192);
}

static void print_tiles(double lat,double lon,int radius){
    double dy=radius/110500.0;
    double dx=dy/fmax(0.08,cos(lat*3.141592653589793/180));
    int west=(int)floor((lon-dx+180)/360*16384);
    int east=(int)floor((lon+dx+180)/360*16384);
    int north=tile_y(lat+dy),south=tile_y(lat-dy);
    printf("[");
    for(int y=north;y<=south;y++){
        for(int x=west;x<=east;x++)
            printf("%s[%d,%d]",x==west && y==north?"":",",(x+16384)%16384,y);
    }
    printf("]");
}

static char *campus_data(void){
    FILE *file=fopen("web/campus-dining.json","rb");
    if(!file)return NULL;
    char buffer[8192];
    Html *json=sqlite3_str_new(db);
    size_t n;
    while((n=fread(buffer,1,sizeof buffer,file))>0)
        sqlite3_str_append(json,buffer,(int)n);
    fclose(file);
    return sqlite3_str_finish(json);
}

static void place_button(Html *out,int index,const char *name,const char *type,int distance){
    format_html(out,"<button class='shop near-place' onclick='selectPlace(%d)'><b>",index);
    text(out,name);
    append(out,"</b><br><small>");
    text(out,type);
    format_html(out," · %d 公尺</small></button>",distance);
}

void print_dining(void){
    double lat=atof(value("select $j->>'lat'")),lon=atof(value("select $j->>'lon'"));
    int radius=atoi(value("select $j->>'radius'"));
    if(!isfinite(lat)||!isfinite(lon)||fabs(lat)>90||fabs(lon)>180||radius<1||radius>2000)
        fail(400,"座標或半徑有誤");
    char *local=campus_data();
    // Local entries win ties when a tile contains the same shop.
    sqlite3_stmt *s=query(
        "with sources(priority,place) as (select 0,value from json_each($local) union all "
        "select 1,value from json_each($j,'$.records')), "
        "places as (select priority,place->>'name' as name,place->>'type' as type,"
        "place->>'lat' as lat,place->>'lon' as lon from sources), "
        "ranked as (select *,row_number() over(partition by name,round(lat,4),round(lon,4) order by priority) as rn "
        "from places where typeof(lat) in ('real','integer') and typeof(lon) in ('real','integer') "
        "and abs(lat)<=90 and abs(lon)<=180 and typeof(name)='text' and typeof(type)='text') "
        "select name,type,lat,lon,json_object('name',name,'lat',lat,'lon',lon) from ranked where rn=1");
    sqlite3_bind_text(s,sqlite3_bind_parameter_index(s,"$local"),local?local:"[]",-1,SQLITE_STATIC);
    typedef struct {char *name,*type,*json;} Place;
    int size=atoi(value("select coalesce(json_array_length($j,'$.records'),0)"));
    if(local){
        sqlite3_stmt *len=query("select json_array_length(?1)");
        sqlite3_bind_text(len,1,local,-1,SQLITE_STATIC);
        if(sqlite3_step(len)==SQLITE_ROW)size+=sqlite3_column_int(len,0);
        sqlite3_finalize(len);
    }
    Place *places=calloc(size+1,sizeof *places);
    Match *matches=calloc(size+1,sizeof *matches);
    if(!places||!matches)fail(500,"記憶體不足");
    int count=0,rc;
    while((rc=sqlite3_step(s))==SQLITE_ROW){
        double d=meters(lat,lon,sqlite3_column_double(s,2),sqlite3_column_double(s,3));
        if(d>radius)continue;
        if(count>=size)fail(400,"地點格式錯誤");
        places[count]=(Place){strdup(col(s,0)),strdup(col(s,1)),strdup(col(s,4))};
        matches[count]=(Match){count,d};
        count++;
    }
    sqlite3_finalize(s);
    sqlite3_free(local);
    if(rc!=SQLITE_DONE)fail(400,"地點格式錯誤");
    qsort(matches,count,sizeof *matches,nearest_first);
    Html *list=sqlite3_str_new(db);
    printf("%s{\"tiles\":",JSON_HEADER);
    print_tiles(lat,lon,radius);
    printf(",\"places\":[");
    for(int i=0;i<count;i++){
        Place p=places[matches[i].index];
        int distance=(int)round(matches[i].distance);
        place_button(list,i,p.name,p.type,distance);
        printf("%s{\"distance\":%d,%s",i?",":"",distance,p.json+1);
        free(p.name);
        free(p.type);
        free(p.json);
    }
    free(places);
    free(matches);
    printf("],\"list\":");
    quote_html(list);
    puts("}");
}
