#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>
#include <X11/keysym.h>
#include <chrono>
#include <thread>
#include <iostream>
#include <cstring>
#include <stdexcept>
#include <functional>
#include <dlfcn.h>
using namespace std::chrono_literals;
Window find(Display*d,Window root,const char* want){char* name=nullptr;if(XFetchName(d,root,&name)&&name){bool ok=!std::strcmp(name,want);XFree(name);if(ok)return root;}Window r,p,*kids=nullptr;unsigned n=0;if(!XQueryTree(d,root,&r,&p,&kids,&n))return 0;Window found=0;for(unsigned i=0;i<n&&!found;i++)found=find(d,kids[i],want);if(kids)XFree(kids);return found;}
void require(bool b,const char* msg){if(!b)throw std::runtime_error(msg);}
void wait(const std::function<bool()>& f,const char* msg){for(int i=0;i<100;i++){if(f())return;std::this_thread::sleep_for(40ms);}throw std::runtime_error(msg);}
void pause(){std::this_thread::sleep_for(180ms);}
void click(Display*d,Window w,int x,int y){XEvent e{};e.xbutton.type=ButtonPress;e.xbutton.display=d;e.xbutton.window=w;e.xbutton.root=DefaultRootWindow(d);e.xbutton.x=x;e.xbutton.y=y;e.xbutton.button=1;e.xbutton.same_screen=True;XSendEvent(d,w,False,ButtonPressMask,&e);XFlush(d);pause();}
void key(Display*d,Window w,bool down){using Fake=int(*)(Display*,unsigned int,Bool,unsigned long);static void* lib=dlopen("libXtst.so.6",RTLD_NOW);static auto fake=lib?reinterpret_cast<Fake>(dlsym(lib,"XTestFakeKeyEvent")):nullptr;require(fake,"libXtst.so.6 required for real X11 keyboard test");if(down){XSetInputFocus(d,w,RevertToPointerRoot,CurrentTime);XSync(d,False);}fake(d,XKeysymToKeycode(d,XK_Escape),down,CurrentTime);XSync(d,False);}
void warp(Display*d,Window w,int x,int y){XWarpPointer(d,None,w,0,0,0,0,x,y);XFlush(d);pause();}
unsigned long pixel(Display*d,Window w,int x,int y){XImage* im=XGetImage(d,w,x,y,1,1,AllPlanes,ZPixmap);if(!im)throw std::runtime_error("XGetImage failed");auto p=XGetPixel(im,0,0);XDestroyImage(im);return p;}
bool state(Display*d,Window w){Atom a;int fmt;unsigned long n,left;unsigned char* data=nullptr;bool found=false;auto fs=XInternAtom(d,"_NET_WM_STATE_FULLSCREEN",False);if(XGetWindowProperty(d,w,XInternAtom(d,"_NET_WM_STATE",False),0,100,False,XA_ATOM,&a,&fmt,&n,&left,&data)==Success&&a==XA_ATOM&&fmt==32&&data){auto* at=reinterpret_cast<Atom*>(data);for(unsigned long i=0;i<n;i++)found|=at[i]==fs;}if(data)XFree(data);return found;}
int main(int argc,char**argv){try{Display*d=XOpenDisplay(nullptr);require(d,"display");bool wm=argc>1&&std::string(argv[1])=="wm";auto root=DefaultRootWindow(d);bool load=argc>2&&std::string(argv[2])=="load";Window w=0;wait([&]{return (w=find(d,root,load?"CipherArcade":"CipherArcade - Pac-Man"));},"main window not found");pause();XWindowAttributes initial{};XGetWindowAttributes(d,w,&initial);int origx,origy;Window child;XTranslateCoordinates(d,w,root,0,0,&origx,&origy,&child);
 auto geometry=[&](bool full){XWindowAttributes a{};XGetWindowAttributes(d,w,&a);return full?(a.width==DisplayWidth(d,DefaultScreen(d))&&a.height==DisplayHeight(d,DefaultScreen(d))&&(!wm||state(d,w))):(a.width==initial.width&&a.height==initial.height&&(!wm||!state(d,w)));};
 auto expect=[&](bool full){wait([&]{return geometry(full);},full?"fullscreen geometry/state":"windowed geometry/state");pause();};
 expect(false);require(pixel(d,w,400,5)==0x303030,"startup menubar");
 if(load){require(pixel(d,w,400,100)==0,"startup game display black");key(d,w,true);expect(true);key(d,w,false);pause();warp(d,w,20,5);click(d,w,20,12);warp(d,w,30,40);click(d,w,30,40);wait([&]{return find(d,root,"CipherArcade - Pac-Man")==w;},"load ROM while fullscreen");expect(true);key(d,w,true);expect(false);key(d,w,false);pause();std::cout<<"Black startup, Escape before loading and native chooser bridge while fullscreen: PASS (mock chooser)\n";}

 for(int i=0;i<160;i++){require(pixel(d,w,400,5)==0x303030,"menubar flashed while ROM running");std::this_thread::sleep_for(3ms);}std::cout<<"160 running-frame menu samples: no visible black clears\n";
 click(d,w,175,12);click(d,w,180,40);expect(false); // active choice stays checked
 click(d,w,175,12);click(d,w,180,65);expect(true);
 warp(d,w,20,150);require(pixel(d,w,5,5)==0,"fullscreen menu must hide");
 warp(d,w,175,5);require(pixel(d,w,5,5)==0x303030,"hover menu appears");
 click(d,w,175,12);warp(d,w,180,65);require(pixel(d,w,155,65)==0x333333,"dropdown remains visible below hover strip");
 click(d,w,180,65);expect(true); // selecting active fullscreen never deselects
 warp(d,w,20,150);require(pixel(d,w,5,5)==0,"fullscreen menu hides after selection");
 warp(d,w,175,5);click(d,w,175,12);warp(d,w,180,40);click(d,w,180,40);expect(false);
 key(d,w,true);expect(true);std::this_thread::sleep_for(900ms);expect(true);key(d,w,false);pause();key(d,w,true);expect(false);key(d,w,false);pause();
 int x,y;XTranslateCoordinates(d,w,root,0,0,&x,&y,&child);require(x==origx&&y==origy,"windowed position restored");
 // Reserve Escape even while keyboard capture is active; ensure it changes mode, not binding.
 click(d,w,95,12);click(d,w,100,40);Window c=0;wait([&]{return (c=find(d,root,"CipherArcade - Input Configuration"));},"input config");click(d,c,50,117);key(d,c,true);expect(true);key(d,c,false);pause();key(d,c,true);expect(false);key(d,c,false);pause();click(d,c,470,443);
 std::cout<<"System selection, exclusive mode, hover/reveal/dropdown, Escape (including repeat and capture), window geometry restoration: PASS ("<<(wm?"EWMH WM":"bare X11")<<")\n";
 click(d,w,20,12);click(d,w,30,65);click(d,w,20,12);click(d,w,30,92);XCloseDisplay(d);return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
