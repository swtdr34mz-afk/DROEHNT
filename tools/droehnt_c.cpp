#include "../dsp/droehnt.h"
using namespace dr::alive;
extern "C" {
void *mk(float sr){auto*e=new Twin;e->prepare(sr);e->a.s.sneeze=e->b.s.sneeze=0;return e;}
void st(void*q,int i,float x){auto&t=*(Twin*)q;for(auto*p:{&t.a,&t.b}){auto&s=p->s;switch(i){case 0:s.inst=(int)x;break;case 1:s.air=x;break;case 2:s.vib=x;break;case 3:s.vibHz=x;break;case 4:s.wood=x;break;case 6:s.warm=x;break;case 7:s.life=x;break;case 9:s.room=x;break;case 10:s.size=x;break;case 11:s.volume=x;break;case 16:s.reed=x;break;}}
 if(i==20)t.level=x;if(i==21)t.beat=x;if(i==22)t.a.warble=x;if(i==23)t.wide=x;}
void on(void*q,int d,int k,float v){auto&t=*(Twin*)q;(d?t.b:t.a).noteOn(k,v);} void off(void*q,int d,int k){auto&t=*(Twin*)q;(d?t.b:t.a).noteOff(k);}
void steps(void*q,const float*x,int n){auto&p=((Twin*)q)->a;p.nSteps=n;for(int i=0;i<n;++i)p.steps[i]=x[i];}
void rn(void*q,float*l,float*r,int n){((Twin*)q)->render(l,r,n);} }
