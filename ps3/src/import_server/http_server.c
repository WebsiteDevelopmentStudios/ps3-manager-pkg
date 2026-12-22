/* Bounded local inbox receiver. Uploads are staged and never write to game/save paths. */
#include "http_server.h"
#include "path_policy.h"
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/stat.h>
#include <fcntl.h>
#define MAX_UPLOAD (32u*1024u*1024u)
static int server_fd=-1, running=0; static char inbox[256];
static void response(int fd,int code,const char *reason,const char *body){char h[512];int n=snprintf(h,sizeof(h),"HTTP/1.1 %d %s\r\nContent-Type: application/json\r\nAccess-Control-Allow-Origin: *\r\nAccess-Control-Allow-Headers: Authorization, Content-Type\r\nAccess-Control-Allow-Methods: GET, POST, OPTIONS\r\nContent-Length: %lu\r\nConnection: close\r\n\r\n",code,reason,(unsigned long)strlen(body));send(fd,h,(size_t)n,0);send(fd,body,strlen(body),0);}
static int headers(int fd,char *b,size_t cap){size_t n=0;while(n+1<cap){if(recv(fd,b+n,1,0)<=0)return 0;n++;if(n>=4&&!memcmp(b+n-4,"\r\n\r\n",4))break;}b[n]=0;return n>=4;}
static int request(int fd){char h[8192],method[8],path[512],name[256]="",tmp[512],final[512];unsigned long len=0,got=0;char *p,*e;int out;unsigned char b[8192];if(!headers(fd,h,sizeof(h))){response(fd,400,"Bad Request","{\"error\":\"bad headers\"}");return 0;}if(sscanf(h,"%7s %511s",method,path)!=2){response(fd,400,"Bad Request","{}");return 0;}if(!strcmp(method,"OPTIONS")){response(fd,204,"No Content","");return 1;}if(!strcmp(method,"GET")&&!strcmp(path,"/api/v1/status")){response(fd,200,"OK","{\"ready\":true,\"service\":\"ps3-toolkit-inbox\",\"maxBytes\":33554432}");return 1;}if(strcmp(method,"POST")||strcmp(path,"/api/v1/files")){response(fd,404,"Not Found","{\"error\":\"not found\"}");return 0;}p=strstr(h,"Content-Length:");if(!p)p=strstr(h,"content-length:");if(!p||sscanf(p,"%*[^:]: %lu",&len)!=1||!len||len>MAX_UPLOAD){response(fd,413,"Payload Too Large","{\"error\":\"invalid upload size\"}");return 0;}p=strstr(h,"filename=\"");if(p){p+=10;e=strchr(p,'\"');if(e&&(size_t)(e-p)<sizeof(name)){memcpy(name,p,(size_t)(e-p));name[e-p]=0;}}if(!name[0]||!toolkit_validate_relative_path(name)||strchr(name,'/')){response(fd,400,"Bad Request","{\"error\":\"invalid filename\"}");return 0;}snprintf(tmp,sizeof(tmp),"%s/%s.part",inbox,name);snprintf(final,sizeof(final),"%s/%s",inbox,name);out=open(tmp,O_WRONLY|O_CREAT|O_EXCL,0600);if(out<0){response(fd,409,"Conflict","{\"error\":\"file exists or cannot be created\"}");return 0;}while(got<len){size_t want=(len-got)>sizeof(b)?sizeof(b):(size_t)(len-got);ssize_t n=recv(fd,b,want,0);if(n<=0)break;if(write(out,b,(size_t)n)!=n)break;got+=(unsigned long)n;}close(out);if(got!=len||rename(tmp,final)){unlink(tmp);response(fd,400,"Bad Request","{\"error\":\"incomplete upload\"}");return 0;}response(fd,201,"Created","{\"ok\":true,\"destination\":\"inbox\"}");return 1;}
int toolkit_http_server_start(unsigned short port,const char *path){struct sockaddr_in a;int yes=1;if(running)return 1;if(!path||strlen(path)>=sizeof(inbox))return 0;strcpy(inbox,path);mkdir(inbox,0700);server_fd=socket(AF_INET,SOCK_STREAM,0);if(server_fd<0)return 0;setsockopt(server_fd,SOL_SOCKET,SO_REUSEADDR,&yes,sizeof(yes));memset(&a,0,sizeof(a));a.sin_family=AF_INET;a.sin_addr.s_addr=htonl(INADDR_ANY);a.sin_port=htons(port);if(bind(server_fd,(struct sockaddr*)&a,sizeof(a))<0||listen(server_fd,3)<0){close(server_fd);server_fd=-1;return 0;}running=1;return 1;}
void toolkit_http_server_stop(void){if(server_fd>=0)close(server_fd);server_fd=-1;running=0;}
int toolkit_http_server_is_running(void){return running;}
