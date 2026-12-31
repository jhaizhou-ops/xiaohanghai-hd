#include "book.h"
#include "../../app/sidebook.h"
#include <string.h>
enum{CASINO_VERSION=1};static const GamblerBook casinoNone={.version=CASINO_VERSION};static GamblerBook casinoBk={.version=CASINO_VERSION};
int casino_on(void){static int on=-1;if(on<0){const char *s=getenv("CASINO");on=!(s&&*s=='0');}return on;}
GamblerBook *casino_book(void){return &casinoBk;}
unsigned casino_have(void){return casino_on()?gambler_heirlooms(&casinoBk):0;}
int casino_due(int met){return !met&&casino_have()==(1u<<GAMBLERS)-1;}
static int fair(const GamblerBook *b){if(b->version!=CASINO_VERSION)return 0;for(int i=0;i<GAMBLERS;i++){const Gambler *g=b->who+i;if(g->purse<0||g->month<-1||(g->state!=GB_BETTING&&g->state!=GB_FRIEND))return 0;}return 1;}
void casino_slot_saved(int slot){if(casino_on())side_save("casino",slot,&casinoBk,memcmp(&casinoBk,&casinoNone,sizeof casinoBk)?sizeof casinoBk:0);}      // 跟着存档走（app/sidebook.h）。没赌过就不留前一位的
void casino_slot_none(void){casinoBk=casinoNone;}
void casino_slot_loaded(int slot){
    GamblerBook b;casino_slot_none();const long n=casino_on()?side_load("casino",slot,&b,sizeof b):-1;
    if(n==sizeof b&&fair(&b))casinoBk=b;else if(n>=0)fprintf(stderr,"[赌场] 第 %d 格的记录坏了，当作没赌过\n",slot+1);
}
