#include "daily.h"
#include <time.h>

static const char *departures[][17] = {
    {"08:30","09:00","09:30","10:00","10:05","10:30","12:15","12:30","12:40","13:15","14:25","15:35","16:35","17:35","18:30",NULL},
    {"07:50","08:45","08:50","09:45","10:00","10:05","10:20","12:00","12:15","12:30","13:00","14:00","15:15","16:10","17:10","18:10",NULL}
};

static int service_day(const struct tm *day){
    static const int holidays[]={20260925,20260928,20261009,20261026,20261225,
        20270301,20270405,20270406,20270430,20270609};
    int date=(day->tm_year+1900)*10000+(day->tm_mon+1)*100+day->tm_mday;
    if(day->tm_wday==0 || day->tm_wday==6)return 0;
    for(size_t i=0;i<sizeof holidays/sizeof holidays[0];i++)
        if(date==holidays[i])return 0;
    return (date>=20260907 && date<20261228)||(date>=20270222 && date<20270614);
}

static const char *note(int route,const char *t){
    if(route==0){
        if(!strcmp(t,"10:00"))return "三校・華夏校區線";
        if(!strcmp(t,"08:30")||!strcmp(t,"12:40"))return "三校";
    }else{
        if(!strcmp(t,"12:15"))return "三校＋校車";
        if(!strcmp(t,"08:50")||!strcmp(t,"10:20"))return "三校";
    }
    return "校區接駁";
}

void print_bus(time_t now){
    time_t local=now+8*3600;
    struct tm day=*gmtime(&local);
    int minutes=day.tm_hour*60+day.tm_min;
    printf("{\"clock\":\"%02d:%02d\",\"routes\":[",day.tm_hour,day.tm_min);
    int offset=0;
    while(offset<365 && !service_day(&day)){
        offset++;
        local+=86400;
        day=*gmtime(&local);
    }
    for(int route=0;route<2;route++){
        if(route)putchar(',');
        printf("{\"times\":[");
        const char *next=NULL;
        int wait=0;
        for(int i=0;departures[route][i];i++){
            const char *t=departures[route][i];
            printf("%s\"%s\"",i?",":"",t);
            int delta=atoi(t)*60+atoi(t+3)-minutes;
            if(!next && (offset || delta>=0)){next=t;wait=delta;}
        }
        time_t departure=local;
        struct tm travel=day;
        if(!next){
            next=departures[route][0];
            do{
                departure+=86400;
                travel=*gmtime(&departure);
            }while(travel.tm_year<=127 && !service_day(&travel));
        }
        printf("]");
        if(service_day(&travel)){
            printf(",\"next\":\"%s\"",next);
            if(offset || departure!=local)printf(",\"date\":\"%02d/%02d\"",travel.tm_mon+1,travel.tm_mday);
            else printf(",\"wait\":%d",wait);
        }
        printf(",\"panel\":\"");
        if(service_day(&travel)){
            printf("<small>下一班校車 · 台灣時間 %02d:%02d</small><h2>%s · ",minutes/60,minutes%60,next);
            if(offset || departure!=local)printf("%02d/%02d 發車",travel.tm_mon+1,travel.tm_mday);
            else if(wait)printf("還有 %d 分鐘",wait);
            else printf("本分鐘表定發車");
            printf("</h2><p>%s　%s</p>",route?"公館 → 和平":"和平 → 公館",note(route,next));
        }else printf("<p>目前沒有已確認的後續班次，請查看校方公告。</p>");
        printf("\",\"schedule\":\"<article><small>上車地點</small><h2>%s</h2><p>下車地點・%s</p></article>"
            "<h2 class='bus-heading'>平日發車時刻</h2><p>例假日、國定假日及寒暑假停駛。</p><ul class='bus-times'>",
            route?"公館校區綜合館前":"和平校區 II 進修推廣學院大樓前",
            route?"和平校區 II 綜合大樓前":"公館校區中正堂前");
        for(int i=0;departures[route][i];i++){
            const char *t=departures[route][i];
            printf("<li><strong>%s</strong><small>%s</small></li>",t,note(route,t));
        }
        printf("</ul>\"}");
    }
    printf("]}");
}
