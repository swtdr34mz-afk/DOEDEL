#include "../dsp/pipes.h"
using namespace dp;
extern "C" { void *mk(float sr){auto*p=new Pipes;p->prepare(sr);return p;}
void st(void*q,int i,float x){auto&p=*(Pipes*)q;auto&s=p.s;float*a[]={&s.drones,&s.reed,&s.warm,&s.life,&s.beat,&s.wood,&s.room,&s.size,&s.volume,&s.sloppy};if(i==20)s.root=(int)x;else if(i==21)p.bag.want=x;else if(i==23)s.kind=(int)x;else if(i==24)s.juice=x;else if(i==22)p.ch.gate=x>.5f;else *a[i]=x;}
void set(void*q){((Pipes*)q)->setup();} void on(void*q,int st){auto&p=*(Pipes*)q;p.ch.finger(st,p.s);}
void rn(void*q,float*l,float*r,int n){((Pipes*)q)->render(l,r,n);} }
