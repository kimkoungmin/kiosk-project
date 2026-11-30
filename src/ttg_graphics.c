#include "ttg_graphics.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
static const uint8_t font[][5]={
{0x3e,0x51,0x49,0x45,0x3e},{0,0x42,0x7f,0x40,0},{0x42,0x61,0x51,0x49,0x46},{0x21,0x41,0x45,0x4b,0x31},{0x18,0x14,0x12,0x7f,0x10},{0x27,0x45,0x45,0x45,0x39},{0x3c,0x4a,0x49,0x49,0x30},{1,0x71,9,5,3},{0x36,0x49,0x49,0x49,0x36},{6,0x49,0x49,0x29,0x1e},
{0x7e,9,9,9,0x7e},{0x7f,0x49,0x49,0x49,0x36},{0x3e,0x41,0x41,0x41,0x22},{0x7f,0x41,0x41,0x22,0x1c},{0x7f,0x49,0x49,0x49,0x41},{0x7f,9,9,9,1},{0x3e,0x41,0x49,0x49,0x7a},{0x7f,8,8,8,0x7f},{0,0x41,0x7f,0x41,0},{0x20,0x40,0x41,0x3f,1},{0x7f,8,0x14,0x22,0x41},{0x7f,0x40,0x40,0x40,0x40},{0x7f,2,0x0c,2,0x7f},{0x7f,4,8,0x10,0x7f},{0x3e,0x41,0x41,0x41,0x3e},{0x7f,9,9,9,6},{0x3e,0x41,0x51,0x21,0x5e},{0x7f,9,0x19,0x29,0x46},{0x46,0x49,0x49,0x49,0x31},{1,1,0x7f,1,1},{0x3f,0x40,0x40,0x40,0x3f},{0x1f,0x20,0x40,0x20,0x1f},{0x3f,0x40,0x38,0x40,0x3f},{0x63,0x14,8,0x14,0x63},{7,8,0x70,8,7},{0x61,0x51,0x49,0x45,0x43}};
static unsigned glyph(char c,unsigned j){if(c>='a'&&c<='z')c-=32;if(c>='0'&&c<='9')return font[c-'0'][j];if(c>='A'&&c<='Z')return font[10+c-'A'][j];if(c=='-')return 8;if(c==':')return j==2?0x24:0;if(c=='/')return 0x40u>>(j+1);if(c=='*')return j==2?0x3e:(j==1||j==3?0x14:8);if(c=='#')return j==1||j==3?0x7f:0x14;if(c=='+')return j==2?0x3e:8;return 0;}

static void pixel(uint8_t *b,unsigned x,unsigned y){if(x<128&&y<64)b[(y/8)*128+x]|=1u<<(y%8);}
#include "ttg_font_ko.h"
/* UTF-8 text: ASCII 6 pixels, Korean 12 pixels. Never wrap across cells. */
void ttg_text_ko(uint8_t *b,unsigned x,unsigned y,const char *s){
 const unsigned char *p=(const unsigned char*)s;unsigned c,j,k,n;
 while(*p){if(*p<128){c=*p++;if(x+6>128)break;for(j=0;j<5;j++){unsigned g=glyph((char)c,j);for(k=0;k<7;k++)if(g&(1u<<k))pixel(b,x+j,y+2+k);}x+=6;}
 else if(p[0]>=0xE0&&p[0]<=0xEF&&p[1]&&p[2]&&(p[1]&0xC0)==0x80&&(p[2]&0xC0)==0x80){c=((p[0]&15)<<12)|((p[1]&63)<<6)|(p[2]&63);p+=3;if(x+12>128)break;for(n=0;n<TTG_KO_COUNT;n++)if(ttg_ko_font[n].code==c){for(k=0;k<12;k++)for(j=0;j<12;j++)if(ttg_ko_font[n].rows[k]&(1u<<j))pixel(b,x+j,y+k);break;}x+=12;}
 else p++;
 }
}
static void cup(uint8_t *b,unsigned x,unsigned y,unsigned hot,unsigned selected){unsigned i;for(i=0;i<12;i++){pixel(b,x+i,y+4);pixel(b,x+i,y+17);}for(i=4;i<=17;i++){pixel(b,x,y+i);pixel(b,x+11,y+i);}for(i=7;i<=13;i++)pixel(b,x+15,y+i);for(i=12;i<16;i++){pixel(b,x+i,y+7);pixel(b,x+i,y+13);}if(hot){for(i=0;i<3;i++){pixel(b,x+3+i*3,y+1);pixel(b,x+4+i*3,y+2);}}else{pixel(b,x+3,y+7);pixel(b,x+4,y+8);pixel(b,x+7,y+10);pixel(b,x+8,y+11);}if(selected){pixel(b,x+20,y+12);pixel(b,x+21,y+13);pixel(b,x+22,y+14);pixel(b,x+23,y+13);pixel(b,x+24,y+12);}}
/* Small drink-specific markings: milk layers, fruit seeds, bubbles and leaves. */
static void drink(uint8_t *b,unsigned menu,unsigned variant){unsigned i;
 cup(b,8,19,menu==5||(menu<3&&variant==1),1);
 if(menu==1||menu==2)for(i=0;i<8;i++)pixel(b,10+i,menu==1?31:33);
 if(menu==3)for(i=0;i<8;i++){pixel(b,45+i,24+i/2);pixel(b,52-i,24+i/2);if(variant)pixel(b,45+i,33);}
 if(menu==4)for(i=0;i<12;i++){pixel(b,46+i,24);pixel(b,46+i,34);pixel(b,46,24+i%11);pixel(b,57,24+i%11);if(variant)pixel(b,49+i%6,28+i/6);}
 if(menu==5)for(i=0;i<12;i++){pixel(b,44+i,25+i/2);pixel(b,44+i,31-i/2);if(variant)pixel(b,50+i,25+i/2);}
}
static const char *const ko_names[]={"아메리카노","카페라테","바닐라라테","스무디","에이드","차"};
static const char *const ko_types[6][2]={{"아이스","핫"},{"아이스","핫"},{"아이스","핫"},{"딸기","초콜릿"},{"레몬","청포도"},{"캐모마일","페퍼민트"}};
void ttg_render(const TTG_Frame *f,uint8_t out[1024]){
 unsigned i,x,y,m;char line[80];memset(out,0,1024);
 switch(f->view){
 case VIEW_HOME:
  ttg_text_ko(out,4,0,"타임 투 고");ttg_text_ko(out,4,18,"S19 일반 주문");ttg_text_ko(out,4,34,"S20 시간 제한");
  if(strstr(f->glcd[6],"LIMIT"))ttg_text_ko(out,4,50,"주문 10건 마감");
  break;
 case VIEW_TIME:
  snprintf(line,sizeof(line),"대기 시간 %u분",f->minutes);ttg_text_ko(out,0,0,line);
  ttg_text_ko(out,0,16,"S11-14:5/10/15/20");ttg_text_ko(out,0,32,"S9 +1 / S10 -1");ttg_text_ko(out,0,48,"S6 확인 1-30분");break;
 case VIEW_MENU:
  for(i=0;i<128;i++)pixel(out,i,31);
  for(i=0;i<64;i++)pixel(out,63,i);
  ttg_text_ko(out,1,0,f->page?"기타 음료":"커피");cup(out,2,12,!f->page,0);ttg_text_ko(out,27,16,"17/18");
  for(i=0;i<3;i++){x=i==1?1:65;y=i==0?0:33;m=f->page*3+i;
   snprintf(line,sizeof(line),"S%u %s",i+3,f->timed&&f->estimate[m]>f->minutes*60000u?"X":"");ttg_text_ko(out,x,y,line);
   ttg_text_ko(out,x,y+9,ko_names[m]);snprintf(line,sizeof(line),"%lu:%02lu",(unsigned long)((f->estimate[m]+999)/60000),(unsigned long)(((f->estimate[m]+999)/1000)%60));ttg_text_ko(out,x,y+21,line);
  }break;
 case VIEW_TYPE:
  ttg_text_ko(out,0,0,ko_names[f->menu]);ttg_text_ko(out,0,16,"종류 선택");
  snprintf(line,sizeof(line),"S15 %s",ko_types[f->menu][0]);ttg_text_ko(out,0,32,line);
  snprintf(line,sizeof(line),"S16 %s",ko_types[f->menu][1]);ttg_text_ko(out,0,48,line);break;
 case VIEW_CONFIRM:
  ttg_text_ko(out,0,0,ko_names[f->menu]);drink(out,f->menu,f->variant);ttg_text_ko(out,66,16,ko_types[f->menu][f->variant]);
  snprintf(line,sizeof(line),"예상 %lu:%02lu",(unsigned long)((f->estimate[f->menu]+999)/60000),(unsigned long)(((f->estimate[f->menu]+999)/1000)%60));ttg_text_ko(out,0,39,line);ttg_text_ko(out,0,52,"S6 주문 확정");break;
 case VIEW_RESULT:
  if(strstr(f->glcd[3],"ACCEPTED")){ttg_text_ko(out,0,8,"주문 완료되었습니다");unsigned id=(unsigned)strtoul(f->glcd[3]+6,0,10);snprintf(line,sizeof(line),"주문 번호 %03u",id);ttg_text_ko(out,0,28,line);}
  else if(strstr(f->glcd[3],"NO AVAILABLE")){ttg_text_ko(out,0,8,"주문 가능한 메뉴가");ttg_text_ko(out,0,28,"없습니다");}
  else if(strstr(f->glcd[3],"LIMIT")){ttg_text_ko(out,0,8,"주문 10건 마감");ttg_text_ko(out,0,28,"다시 시작해 주세요");}
  else ttg_text_ko(out,0,16,"입력을 확인하세요");
  ttg_text_ko(out,0,48,"3초 후 처음 화면");break;
 }
}
void ttg_setup_ko(uint8_t out[1024],const char *a){char line[80];unsigned n=0;memset(out,0,1024);ttg_text_ko(out,0,0,"보드 초기 설정");
 if(!strncmp(a,"PRESS S",7)&&(n=(unsigned)strtoul(a+7,0,10))!=0){snprintf(line,sizeof(line),"S%u 누르고 떼세요",n);ttg_text_ko(out,0,20,line);}
 else if(strstr(a,"TOGGLE"))ttg_text_ko(out,0,20,"SW2만 움직이세요");
 else if(strstr(a,"S19 SAVE")){snprintf(line,sizeof(line),"SW2 %.4s",a+4);ttg_text_ko(out,0,18,line);ttg_text_ko(out,0,32,"S19 저장");}
 else if(strstr(a,"SAVED"))ttg_text_ko(out,0,20,"저장 완료");
 else ttg_text_ko(out,0,20,"저장 실패 재시작");
 ttg_text_ko(out,0,50,"S20 건너뛰기");
}
