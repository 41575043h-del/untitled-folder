#include <sys/wait.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <limits.h>

static void error_response(FILE *out,int status){
    fprintf(out,"HTTP/1.0 %d Error\r\nContent-Length: 0\r\n\r\n",status);
}
static void copy(FILE *from,FILE *to){
    char buf[16384];size_t n;
    while((n=fread(buf,1,sizeof buf,from)))fwrite(buf,1,n,to);
}
static void serve(int fd){
    struct timeval timeout={10,0};
    setsockopt(fd,SOL_SOCKET,SO_RCVTIMEO,&timeout,sizeof timeout);
    FILE *in=fdopen(dup(fd),"r"),*out=fdopen(fd,"w");
    char line[8192],method[10],path[256],cookie[2048]="",type[128]="";
    long len=0;
    if(!fgets(line,sizeof line,in)||sscanf(line,"%9s %255s",method,path)!=2)return;
    size_t headers=0;
    while(fgets(line,sizeof line,in)&&strcmp(line,"\r\n")){
        headers+=strlen(line);if(headers>32768){error_response(out,431);goto done;}
        line[strcspn(line,"\r\n")]=0;
        if(!strncasecmp(line,"Content-Length:",15))len=strtol(line+15,NULL,10);
        if(!strncasecmp(line,"Content-Type: ",14))strlcpy(type,line+14,sizeof type);
        if(!strncasecmp(line,"Cookie: ",8))strlcpy(cookie,line+8,sizeof cookie);
    }
    if(!strcmp(path,"/api")&&(!strcmp(method,"GET")||!strcmp(method,"POST"))){
        if(len<0||len>1500000){error_response(out,413);goto done;}
        FILE *request=tmpfile(),*reply=tmpfile();
        if(!request||!reply){error_response(out,500);goto done;}
        for(long i=0;i<len;i++){int c=fgetc(in);if(c==EOF){error_response(out,400);goto done;}fputc(c,request);}
        rewind(request);pid_t child=fork();
        if(child==0){
            char size[32],script[PATH_MAX];realpath("api/daily",script);snprintf(size,sizeof size,"%ld",len);
            setenv("CONTENT_LENGTH",size,1);setenv("CONTENT_TYPE",type,1);setenv("HTTP_COOKIE",cookie,1);setenv("SCRIPT_FILENAME",script,1);
            dup2(fileno(request),0);dup2(fileno(reply),1);execl(script,script,(char*)NULL);_exit(1);
        }
        int status;if(child<0||waitpid(child,&status,0)<0||status!=0){error_response(out,500);goto done;}
        rewind(reply);if(!fgets(line,sizeof line,reply)){error_response(out,500);goto done;}
        if(!strncmp(line,"Status: ",8))fprintf(out,"HTTP/1.0 %s",line+8);
        else fprintf(out,"HTTP/1.0 200 OK\r\n%s",line);
        copy(reply,out);fclose(request);fclose(reply);
    }else{
        const char *name=NULL,*mime="text/html";
        if(!strcmp(path,"/"))name="web/index.html";
        if(!strcmp(path,"/features/assistant.js")){name="web/features/assistant.js";mime="text/javascript";}
        if(!strcmp(path,"/app.js")){name="web/app.js";mime="text/javascript";}
        if(!strcmp(path,"/style.css")){name="web/style.css";mime="text/css";}
        if(!strcmp(path,"/vendor/leaflet.js")){name="web/vendor/leaflet.js";mime="text/javascript";}
        if(!strcmp(path,"/vendor/leaflet.css")){name="web/vendor/leaflet.css";mime="text/css";}
        if(!strcmp(path,"/dining.mjs")){name="web/dining.mjs";mime="text/javascript";}
        if(!strcmp(path,"/vendor/vector-tile.mjs")){name="web/vendor/vector-tile.mjs";mime="text/javascript";}
        if(!strcmp(path,"/vendor/pbf.mjs")){name="web/vendor/pbf.mjs";mime="text/javascript";}
        if(!strcmp(path,"/campus-dining.json")){name="web/campus-dining.json";mime="application/json";}
        if(!strcmp(path,"/core.js")){name="web/core.js";mime="text/javascript";}
        if(!strcmp(path,"/features/auth.js")){name="web/features/auth.js";mime="text/javascript";}
        if(!strcmp(path,"/features/campus-bus.js")){name="web/features/campus-bus.js";mime="text/javascript";}
        if(!strcmp(path,"/features/food-map.js")){name="web/features/food-map.js";mime="text/javascript";}
        if(!strcmp(path,"/features/group-report.js")){name="web/features/group-report.js";mime="text/javascript";}
        if(!strcmp(path,"/features/lost-and-found.js")){name="web/features/lost-and-found.js";mime="text/javascript";}
        FILE *file=name?fopen(name,"rb"):NULL;
        if(!file){error_response(out,404);goto done;}
        fprintf(out,"HTTP/1.0 200 OK\r\nContent-Type: %s; charset=utf-8\r\n\r\n",mime);copy(file,out);fclose(file);
    }
done: fclose(out);fclose(in);
}
int main(void){
    signal(SIGCHLD,SIG_IGN);signal(SIGPIPE,SIG_IGN);
    int listener=socket(AF_INET,SOCK_STREAM,0),on=1;
    setsockopt(listener,SOL_SOCKET,SO_REUSEADDR,&on,sizeof on);
    struct sockaddr_in addr={.sin_family=AF_INET,.sin_port=htons(8787),.sin_addr.s_addr=htonl(INADDR_LOOPBACK)};
    if(bind(listener,(struct sockaddr*)&addr,sizeof addr)||listen(listener,32)){perror("本機伺服器啟動失敗");return 1;}
    puts("師大日常 http://127.0.0.1:8787  （Ctrl+C 停止）");fflush(stdout);
    for(;;){int fd=accept(listener,NULL,NULL);if(fd<0)continue;if(fork()==0){signal(SIGCHLD,SIG_DFL);close(listener);serve(fd);_exit(0);}close(fd);}
}
