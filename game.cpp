#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "game.h"
#include "assets.h"
enum {FLOWER,HEART,LISA,BEE};
struct Thing{int kind;float x,y,vx,vy,t;bool on;};
static Thing things[256]; static int count;
static unsigned char cells[100*32];
static const Level* L; static int level,life,score,state; // 0 story,1 play,2 lost,3 won
static float px,py,pvx,pvy,ptime; static const Img* pimg; static bool flip;

static bool wall(int tx,int ty){ return tx<0||ty<0||tx>=L->w||ty>=L->h||(cells[ty*L->w+tx]&128); }
static void box(const Img& s,int& x0,int& y0,int& x1,int& y1){
  x0=s.w;y0=s.h;x1=0;y1=0;
  for(int y=0;y<s.h;y++)for(int x=0;x<s.w;x++)if(s.p[y*s.w+x]){
    if(x<x0)x0=x; if(y<y0)y0=y; if(x>=x1)x1=x+1; if(y>=y1)y1=y+1;}
}
static bool solidAt(const Img& s,float x,float y){ // x,y = sprite centre
  int a,b,c,d; box(s,a,b,c,d); int l=(int)floorf(x)-s.w/2, t=(int)floorf(y)-s.h/2;
  for(int ty=(t+b)>>4;ty<=(t+d-1)>>4;ty++)for(int tx=(l+a)>>4;tx<=(l+c-1)>>4;tx++)if(wall(tx,ty))return true;
  return false;
}
// move in steps of at most 1px; returns true if blocked
static bool slide(const Img& s,float& x,float& y,float dx,float dy){
  int n=(int)(fabsf(dx)+fabsf(dy))+1;
  for(int i=0;i<n;i++){
    if(solidAt(s,x+dx/n,y+dy/n))return true;
    x+=dx/n; y+=dy/n;
  }
  return false;
}
static bool touch(const Img& a,float ax,float ay,const Img& b,float bx,float by){
  int al=(int)ax-a.w/2,at=(int)ay-a.h/2,bl=(int)bx-b.w/2,bt=(int)by-b.h/2;
  for(int y=0;y<a.h;y++)for(int x=0;x<a.w;x++){
    int u=al+x-bl,v=at+y-bt;
    if(a.p[y*a.w+x]&&u>=0&&v>=0&&u<b.w&&v<b.h&&b.p[v*b.w+u])return true;}
  return false;
}
static const Img& frame(const Thing& t){
  static const Img* h[]={&spr2,&spr3,&spr4,&spr5,&spr6,&spr7,&spr8,&spr9,&spr10,&spr11,&spr12,&spr13};
  static const Img* b[]={&spr16,&spr17,&spr18,&spr19};
  if(t.kind==HEART)return *h[(int)(t.t*10)%12];
  if(t.kind==BEE)return *b[(int)(t.t*5)%4];
  return t.kind==FLOWER?spr0:spr14;
}
static void add(int kind,float x,float y){
  if(count<256){Thing t={kind,x,y,0,0,0,true};things[count++]=t;}
}
static void loadLevel(){
  L=&LEVELS[level]; count=0; life=5; pvx=pvy=0; pimg=&spr20; flip=false;
  memcpy(cells,L->c,L->w*L->h);
  for(int i=0;i<L->w*L->h;i++){
    int id=cells[i]&127; float x=(i%L->w)*16+8.0f, y=(i/L->w)*16+8.0f;
    if(id==T_SPAWN){px=x;py=y;}
    else if(id==T_FLOWER)add(FLOWER,x,y);
    else if(id==T_HEART)add(HEART,x,y);
    else if(id==T_LISA)add(LISA,x,y);
    else continue;
    cells[i]&=128;
  }
}
void gameInit(){ level=0; score=0; state=0; loadLevel(); }

void gameUpdate(float stick,bool jump,float dt){
  if(state!=1){ if(jump){ if(state>1)gameInit(); state=1; } return; }
  if(jump&&pvy==0)pvy=-150;
  pvx=stick*100; pvy+=350*dt;
  if(slide(*pimg,px,py,pvx*dt,0)&&pvy>0)pvy=0; // wall cling, as in the original
  if(slide(*pimg,px,py,0,pvy*dt))pvy=0;
  flip=false;
  if(pvy<0)pimg=&spr21;
  else if(pvy>0){pimg=&spr22; flip=pvx<0;}
  else if(px!=floorf(px))pimg=&spr23;
  int a,b,c,d; box(*pimg,a,b,c,d); int l=(int)px-pimg->w/2,t=(int)py-pimg->h/2;
  for(int ty=(t+b)>>4;ty<=(t+d-1)>>4;ty++)for(int tx=(l+a)>>4;tx<=(l+c-1)>>4;tx++){
    if(tx<0||ty<0||tx>=L->w||ty>=L->h)continue;
    int id=cells[ty*L->w+tx]&127;
    if(id==T_LOSE)state=2; if(id==T_WIN)state=3;
  }
  for(int i=0;i<count;i++){
    Thing& o=things[i]; if(!o.on)continue; o.t+=dt;
    if(o.kind==BEE){
      float dx=px-o.x,dy=py-o.y,m=sqrtf(dx*dx+dy*dy); if(m<1)m=1;
      float k=dt*4; if(k>1)k=1;
      o.vx+=(dx/m*100-o.vx)*k; o.vy+=(dy/m*100-o.vy)*k;
      slide(frame(o),o.x,o.y,o.vx*dt,0); slide(frame(o),o.x,o.y,0,o.vy*dt);
    }
    if(!touch(*pimg,px,py,frame(o),o.x,o.y))continue;
    o.on=false;
    if(o.kind==FLOWER)add(BEE,px+80,py-80);
    else if(o.kind==HEART)life++;
    else if(o.kind==BEE){ if(py<o.y)score+=3; else {life--;score-=3;} }
    else { if(++level>=3){level=2;state=3;} else loadLevel(); return; }
  }
  if(life<=0)state=2;
}
static void blit(unsigned char* fb,const Img& s,int x,int y,bool f){
  for(int j=0;j<s.h;j++)for(int i=0;i<s.w;i++){
    int c=s.p[j*s.w+(f?s.w-1-i:i)],X=x+i,Y=y+j;
    if(c&&X>=0&&Y>=0&&X<SW&&Y<SH)fb[Y*SW+X]=(unsigned char)c;}
}
static void text(unsigned char* fb,const char* s,int x,int y){
  static const int AZ[]={025755,065656,034443,065556,074647,074644,034553,055755,072227,011152,055655,044447,057755,
    065555,025552,065644,025563,065655,034216,072222,055557,055552,055775,055255,055222,071247};
  static const int NUM[]={075557,026227,071747,071717,055711,074717,074757,071111,075757,075717};
  int left=x;
  for(;*s;s++){
    if(*s=='\n'){x=left;y+=8;continue;}
    int g=0; char c=*s;
    if(c>='A'&&c<='Z')g=AZ[c-'A']; else if(c>='0'&&c<='9')g=NUM[c-'0'];
    else if(c==',')g=024; else if(c=='-')g=00700;
    for(int k=0;k<15;k++)if(g&(1<<(14-k)))fb[(y+k/3)*SW+x+k%3]=1;
    x+=4;
  }
}
void gameDraw(unsigned char* fb){
  memset(fb,9,SW*SH);
  if(state!=1){
    memset(fb,15,SW*SH);
    if(state==0)text(fb,"ONCE UPON A TIME THERE IS A KID,\nHIS NAME IS AXXORA. AXXORA IS A\nFRIEND OF PRINCESS JACKLINE.\nONE DAY THERE COME SOME\nKIDNAPPER FROM ANOTHER KINGDOM\nAND YOU KNOW WHAT THEY DO\n\nPRESS A",12,24);
    else text(fb,state==2?"GAME OVER\n\nPRESS A":"YOU WIN\n\nPRESS A",62,48);
    return;
  }
  blit(fb,mountains,0,0,false);
  int cx=(int)px-SW/2,cy=(int)py-SH/2, mx=L->w*16-SW,my=L->h*16-SH;
  cx=cx<0?0:cx>mx?mx:cx; cy=cy<0?0:cy>my?my:cy;
  for(int ty=cy>>4;ty<=(cy+SH-1)>>4;ty++)for(int tx=cx>>4;tx<=(cx+SW-1)>>4;tx++){
    int id=cells[ty*L->w+tx]&127; if(id)blit(fb,*TILES[id],tx*16-cx,ty*16-cy,false);}
  for(int i=0;i<count;i++)if(things[i].on){const Img& s=frame(things[i]);
    blit(fb,s,(int)things[i].x-s.w/2-cx,(int)things[i].y-s.h/2-cy,false);}
  blit(fb,*pimg,(int)px-pimg->w/2-cx,(int)py-pimg->h/2-cy,flip);
  char hud[48]; sprintf(hud,"LIFE %d   SCORE %d",life,score); text(fb,hud,3,3);
}
