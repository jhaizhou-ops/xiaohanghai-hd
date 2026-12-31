// 片子、声音经我们自己的 open、pread 读：素材可能在资源包里（port/win/pack.cpp），FFmpeg 自己开不着
#pragma once
#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
struct AvIn{int fd;int64_t at,size;};
static inline void avShut(AVFormatContext **f){if(!*f)return;AVIOContext *b=(*f)->pb;avformat_close_input(f);AvIn *i=(AvIn*)b->opaque;close(i->fd);delete i;av_freep(&b->buffer);avio_context_free(&b);}
static inline int avOpen(AVFormatContext **f,const char *path,AVDictionary **d){
 *f=0;const int fd=open(path,O_RDONLY|O_CLOEXEC);struct stat s;if(fd<0)return AVERROR(ENOENT);if(fstat(fd,&s)){close(fd);return AVERROR(EIO);}AvIn *i=new AvIn{fd,0,int64_t(s.st_size)};
 AVIOContext *b=avio_alloc_context((uint8_t*)av_malloc(65536),65536,0,i,[](void *o,uint8_t *p,int n)->int{AvIn *i=(AvIn*)o;const int64_t r=pread(i->fd,p,n,i->at);if(r<0)return AVERROR(EIO);if(!r)return AVERROR_EOF;i->at+=r;return int(r);},0,
  [](void *o,int64_t a,int w)->int64_t{AvIn *i=(AvIn*)o;if(w&AVSEEK_SIZE)return i->size;const int64_t to=(w&3)==SEEK_SET?a:(w&3)==SEEK_CUR?i->at+a:i->size+a;if(to<0)return AVERROR(EINVAL);return i->at=to;});
 *f=avformat_alloc_context();(*f)->pb=b;const int e=avformat_open_input(f,path,0,d);if(e<0){close(fd);delete i;av_freep(&b->buffer);avio_context_free(&b);}return e;}
