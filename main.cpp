// Xbox 360 layer for xsdk. Back quits.
#include <stdint.h>
#include "xsdk/gpu.h"
#include "xsdk/kernel.h"
#include "xsdk/log.h"
#include "xsdk/present.h"
#include "xsdk/texture.h"
#include "game.h"

static const uint32_t PAL[16]={0xff000000,0xffffffff,0xffff2121,0xffff93c4,0xffff8135,0xfffff609,0xff249ca3,0xff78dc52,
  0xff003fad,0xff87f2ff,0xff8e2ec4,0xffa4839f,0xff5c406c,0xffe5cdc4,0xff91463d,0xff000000};
static uint8_t fb[SW*SH];
static uint32_t row[1280];

// Scales the 160x120 picture 6x into the middle of the 1280x720 front buffer.
static bool show(uint32_t address,uint32_t width,uint32_t height){
  XsdkTexture screen;
  if(!NT_SUCCESS(xsdk_texture_init(&screen,XSDK_FORMAT_A8R8G8B8,width,height,1,true)))return false;
  xsdk_texture_attach(&screen,xsdk_present_pixels(address));
  const uint32_t left=(width-SW*6)/2;
  for(uint32_t x=0;x<width;x++)row[x]=__builtin_bswap32(0xff000000);
  for(uint32_t y=0;y<SH;y++){
    for(uint32_t x=0;x<SW*6;x++)row[left+x]=__builtin_bswap32(PAL[fb[y*SW+x/6]]);
    for(uint32_t k=0;k<6;k++)xsdk_texture_upload_rows(&screen,0,y*6+k,1,row,sizeof row);
  }
  return true;
}

int main(){
  if(!NT_SUCCESS(xsdk_gpu_open())){xsdk_log_write("axxora: gpu open failed");return 1;}
  uint32_t width=0,height=0;
  if(!NT_SUCCESS(xsdk_present_open(XSDK_DISPLAY_720P,2,1,&width,&height))||width!=1280||height!=720){
    xsdk_log_write("axxora: no 720p display");return 1;}
  gameInit();
  uint32_t last=0;
  uint64_t then=__builtin_ppc_get_timebase();
  for(;;){
    INPUT_STATE in={};
    if(XamInputGetState(0,0,&in)!=ERROR_SUCCESS)in=INPUT_STATE();
    const uint32_t b=in.gamepad.buttons;
    if(b&INPUT_GAMEPAD_BACK)break;
    const bool jump=(b&~last&INPUT_GAMEPAD_A)!=0; last=b;
    float x=in.gamepad.thumb_lx/32767.0f; if(x>-0.25f&&x<0.25f)x=0;
    if(b&INPUT_GAMEPAD_DPAD_LEFT)x=-1;
    if(b&INPUT_GAMEPAD_DPAD_RIGHT)x=1;
    const uint64_t now=__builtin_ppc_get_timebase();
    float dt=(float)(now-then)/49875000.0f; then=now;
    if(dt>0.033f)dt=0.033f;
    gameUpdate(x,jump,dt); gameDraw(fb);
    uint32_t address;
    if(!NT_SUCCESS(xsdk_present_begin(&address,5000))||!show(address,width,height))break;
    xsdk_present_end();
  }
  xsdk_present_close();
  xsdk_gpu_close();
  return 0;
}
