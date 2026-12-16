// Small SDL2 runtime binding. Only public functions, no SDL build dependency.
#include <dlfcn.h>
#include <stdint.h>
typedef struct {int x,y,w,h;} Rect;
typedef void *P;
typedef uint32_t U;
#define API(X) \
 X(int,Init,U) X(P,CreateWindow,const char*,int,int,int,int,U) X(P,CreateRenderer,P,int,U) \
 X(int,RenderSetLogicalSize,P,int,int) X(int,SetRenderDrawColor,P,int,int,int,int) \
 X(int,SetRenderDrawBlendMode,P,int) X(int,RenderFillRect,P,Rect*) X(int,RenderCopy,P,P,Rect*,Rect*) X(void,RenderPresent,P) \
 X(P,RWFromFile,const char*,const char*) X(P,LoadBMP_RW,P,int) X(P,CreateTextureFromSurface,P,P) \
 X(void,FreeSurface,P) X(P,CreateTexture,P,U,int,int,int) X(int,UpdateTexture,P,P,P,int) \
 X(int,SetTextureColorMod,P,int,int,int) X(int,SetTextureBlendMode,P,int) \
 X(int,PollEvent,P) X(U,GetTicks,void) X(void,Delay,U) X(int,NumJoysticks,void) \
 X(P,JoystickOpen,int) X(int,IsGameController,int) X(P,GameControllerOpen,int) \
 X(int,ShowCursor,int) X(int,SetHint,const char*,const char*) X(void,Quit,void) \
 X(int,RenderReadPixels,P,P,U,P,int) X(const char*,GetError,void)
#define DECL(t,n,...) static t (*n)(__VA_ARGS__);
API(DECL)
static void bind_sdl(void){
 P lib=dlopen("libSDL2-2.0.so.0",RTLD_NOW);
 if(!lib){fprintf(stderr,"%s\n",dlerror());exit(1);}
#define LOAD(t,n,...) if(!(n=dlsym(lib,"SDL_" #n))){fprintf(stderr,"Missing SDL_" #n "\n");exit(1);}
 API(LOAD)
}
