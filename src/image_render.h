#pragma once
// Decoder output is scaled directly into the scratch framebuffer, avoiding a full source bitmap.
#include <new>
static constexpr int MAX_SOURCE_WIDTH=1024, MAX_SOURCE_HEIGHT=4096;
static int sourceW,sourceH, dstX,dstY,dstW,dstH,clipL,clipT,clipR,clipB,rowsDecoded;
static uint16_t scanline[MAX_SOURCE_WIDTH];
static uint8_t alphaLine[MAX_SOURCE_WIDTH];
static uint8_t pngDepth,pngType,pngTransparency[256];static size_t pngTransparencyLength;
static uint16_t packRGB(unsigned r,unsigned g,unsigned b){return ((r>>3)<<11)|((g>>2)<<5)|(b>>3);}
static void fillImageBackground(){unsigned c=strtoul(cfg.imageBackground.c_str()+1,nullptr,16);uint16_t bg=packRGB((c>>16)&255,(c>>8)&255,c&255);for(size_t i=0;i<PIXELS;i++)frame[i]=bg;}
static uint16_t composite565(uint16_t fg,uint16_t bg,unsigned a){if(!a)return bg;if(a==255)return fg;unsigned r=(((fg>>11)*a+(bg>>11)*(255-a)+127)/255);unsigned g=((((fg>>5)&63)*a+((bg>>5)&63)*(255-a)+127)/255);unsigned b=(((fg&31)*a+(bg&31)*(255-a)+127)/255);return (r<<11)|(g<<5)|b;}
static unsigned pngSample(const uint8_t *p,int x){unsigned bit=x*pngDepth;return (p[bit/8]>>(8-pngDepth-(bit%8)))&((1u<<pngDepth)-1);}
static unsigned trans16(int offset){return (unsigned(pngTransparency[offset])<<8)|pngTransparency[offset+1];}

static bool imageBounds(int sw,int sh,int x,int y,int w,int h,const String &fit){
 if(sw<1||sh<1||sw>4096||sh>MAX_SOURCE_HEIGHT||int64_t(sw)*sh>12000000)return false;
 sourceW=sw;sourceH=sh;if(!w)w=sw;if(!h)h=sh;
 if(w<1||h<1||w>4096||h>4096)return false;
 clipL=max(0,x);clipT=max(0,y);clipR=min(LCD_W,x+w);clipB=min(LCD_H,y+h);
 dstW=w;dstH=h;
 if(fit!="stretch") {bool widthLimited=(int64_t(w)*sh<=int64_t(h)*sw);if(fit=="cover")widthLimited=!widthLimited;
 if(widthLimited)dstH=max(1,int((int64_t(w)*sh+sw/2)/sw));else dstW=max(1,int((int64_t(h)*sw+sh/2)/sh));}
 dstX=x+(w-dstW)/2;dstY=y+(h-dstH)/2;return true;
}
static void blitScaled(int sx,int sy,int w,int h,const uint16_t *pixels,int stride,const uint8_t *alpha=nullptr){
 int left=max(clipL,dstX+int((int64_t(sx)*dstW+sourceW-1)/sourceW));
 int right=min(clipR,dstX+int((int64_t(sx+w)*dstW+sourceW-1)/sourceW));
 int top=max(clipT,dstY+int((int64_t(sy)*dstH+sourceH-1)/sourceH));
 int bottom=min(clipB,dstY+int((int64_t(sy+h)*dstH+sourceH-1)/sourceH));
 for(int y=top;y<bottom;y++){int iy=int(int64_t(y-dstY)*sourceH/dstH)-sy;for(int x=left;x<right;x++){int ix=int(int64_t(x-dstX)*sourceW/dstW)-sx;if(ix>=0&&ix<w&&iy>=0&&iy<h){auto &dest=frame[y*LCD_W+x];uint16_t fg=pixels[iy*stride+ix];dest=alpha?composite565(fg,dest,alpha[iy*stride+ix]):fg;}}}
}
static int pngRow(PNGDRAW *d){
 if(d->iWidth!=sourceW||d->y!=rowsDecoded||d->y>=sourceH)return 0;
 const uint8_t *p=d->pPixels;
 for(int x=0;x<sourceW;x++){unsigned r=0,g=0,b=0,a=255;
  switch(pngType){
   case 6:r=p[4*x];g=p[4*x+1];b=p[4*x+2];a=p[4*x+3];break;
   case 4:r=g=b=p[2*x];a=p[2*x+1];break;
   case 2:r=p[3*x];g=p[3*x+1];b=p[3*x+2];if(pngTransparencyLength==6&&r==trans16(0)&&g==trans16(2)&&b==trans16(4))a=0;break;
   case 3:{unsigned index=pngSample(p,x);r=d->pPalette[index*3];g=d->pPalette[index*3+1];b=d->pPalette[index*3+2];if(index<pngTransparencyLength)a=pngTransparency[index];break;}
   case 0:{unsigned v=pngSample(p,x);r=g=b=v*255/((1u<<pngDepth)-1);if(pngTransparencyLength==2&&v==trans16(0))a=0;break;}
   default:return 0;
  }scanline[x]=packRGB(r,g,b);alphaLine[x]=a;
 }
 blitScaled(0,d->y,sourceW,1,scanline,sourceW,alphaLine);rowsDecoded++;return 1;
}
static int jpegBlock(JPEGDRAW *d){if(d->x<0||d->y<0||d->x>=sourceW||d->y>=sourceH||d->iWidth<=0||d->iHeight<=0||d->iBpp!=16)return 0;int w=min(d->iWidthUsed,min(d->iWidth,sourceW-d->x));int h=min(d->iHeight,sourceH-d->y);if(w>0&&h>0)blitScaled(d->x,d->y,w,h,d->pPixels,d->iWidth);return 1;}
static bool decodeImage(uint8_t *b,size_t n,int x,int y,int w,int h,const String &fit){
 if(n>=33&&!memcmp(b,"\x89PNG\r\n\x1a\n",8)&&!memcmp(b+12,"IHDR",4)){
 auto be=[](const uint8_t *p){return (uint32_t(p[0])<<24)|(uint32_t(p[1])<<16)|(uint32_t(p[2])<<8)|p[3];};uint32_t sw=be(b+16),sh=be(b+20);
 if(!sw||sw>MAX_SOURCE_WIDTH||!sh||sh>MAX_SOURCE_HEIGHT||b[28]||b[24]>8||!imageBounds(sw,sh,x,y,w,h,fit)){lastError="PNG exceeds decoder limits (1024px wide, 4096px high, non-interlaced, <=8 bits/channel); use browser conversion or JPEG";return false;}
 pngDepth=b[24];pngType=b[25];pngTransparencyLength=0;
 if(!((pngType==0||pngType==3)&&(pngDepth==1||pngDepth==2||pngDepth==4||pngDepth==8))&&!((pngType==2||pngType==4||pngType==6)&&pngDepth==8)){lastError="Unsupported PNG color type/depth";return false;}
 for(size_t pos=8;pos+12<=n;){uint32_t len=be(b+pos);if(len>n-pos-12){lastError="Invalid PNG chunk length";return false;}if(!memcmp(b+pos+4,"tRNS",4)){if(len>256){lastError="Invalid PNG transparency";return false;}memcpy(pngTransparency,b+pos+8,len);pngTransparencyLength=len;}if(!memcmp(b+pos+4,"IDAT",4))break;pos+=size_t(len)+12;}
 int rc=png.openRAM(b,n,pngRow);if(rc!=PNG_SUCCESS){lastError="PNG openRAM: "+String(rc);return false;}rowsDecoded=0;rc=png.decode(nullptr,PNG_CHECK_CRC);png.close();if(rc!=PNG_SUCCESS||rowsDecoded!=sourceH){lastError="PNG decode: "+String(rc)+"; rows="+String(rowsDecoded);return false;}
 }else if(n>=4&&b[0]==0xff&&b[1]==0xd8){
 void *mem=heap_caps_malloc(sizeof(JPEGDEC),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);if(!mem){lastError="JPEG decoder allocation failed";return false;}JPEGDEC &jpegDecoder=*new(mem) JPEGDEC();
 if(!jpegDecoder.openRAM(b,n,jpegBlock)){lastError="JPEG open: "+String(jpegDecoder.getLastError());jpegDecoder.~JPEGDEC();free(mem);return false;}
 if(!imageBounds(jpegDecoder.getWidth(),jpegDecoder.getHeight(),x,y,w,h,fit)){jpegDecoder.close();jpegDecoder.~JPEGDEC();free(mem);lastError="JPEG dimensions exceed 4096px or 12 megapixels";return false;}
 jpegDecoder.setPixelType(RGB565_LITTLE_ENDIAN);int rc=jpegDecoder.decode(0,0,0);int err=jpegDecoder.getLastError();jpegDecoder.close();jpegDecoder.~JPEGDEC();free(mem);if(!rc){lastError="JPEG decode: "+String(err)+" (baseline JPEG required)";return false;}
 }else{lastError="Unknown image format";return false;}lastError="";return true;
}
