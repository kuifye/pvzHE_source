#include <assert.h>
#include <string.h>
#include "victory_sequence.h"
int main(void){VictorySequence v;unsigned m;int credit;
 victory_start(&v,(1u<<0)|(1u<<2)|(1u<<4),5,"PlantFirenut",600,280);assert(v.kind==VICTORY_CARD&&!strcmp(v.plant,"PlantFirenut"));
 assert(!victory_update(&v,100,5,&m)&&!m);assert(victory_collect(&v,100)==0);assert(!victory_collect(&v,101));
 credit=victory_update(&v,101.99f,5,&m);assert(!credit&&!m);
 credit=victory_update(&v,102.01f,5,&m);assert(!credit&&m==(1u<<4));
 credit=victory_update(&v,102.81f,5,&m);assert(credit==10&&m==((1u<<2)|(1u<<0)));
 credit=victory_update(&v,105,5,&m);assert(credit==20&&!m);
 assert(victory_update(&v,106,5,&m)==0&&!m);
 victory_start(&v,0,5,0,600,280);assert(v.kind==VICTORY_BAG);assert(victory_collect(&v,1)==VICTORY_BAG_VALUE);assert(victory_collect(&v,1)==0);assert(victory_update(&v,20,5,&m)==0&&!m);
 return 0;}
