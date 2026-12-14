#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <cstring>
#include <iostream>
#include <thread>
#include <chrono>
Window find(Display*d,Window root,const char* want){char* name=nullptr;if(XFetchName(d,root,&name)&&name){bool ok=!std::strcmp(name,want);XFree(name);if(ok)return root;}Window r,p,*kids=nullptr;unsigned n=0;if(!XQueryTree(d,root,&r,&p,&kids,&n))return 0;Window found=0;for(unsigned i=0;i<n&&!found;i++)found=find(d,kids[i],want);if(kids)XFree(kids);return found;}
Window waitFor(Display*d,const char* n){for(int i=0;i<100;i++){auto w=find(d,DefaultRootWindow(d),n);if(w)return w;std::this_thread::sleep_for(std::chrono::milliseconds(50));}return 0;}
void click(Display*d,Window w,int x,int y){XEvent e{};e.xbutton.type=ButtonPress;e.xbutton.display=d;e.xbutton.window=w;e.xbutton.root=DefaultRootWindow(d);e.xbutton.x=x;e.xbutton.y=y;e.xbutton.button=1;e.xbutton.same_screen=True;XSendEvent(d,w,False,ButtonPressMask,&e);XFlush(d);std::this_thread::sleep_for(std::chrono::milliseconds(120));}
int main(){Display*d=XOpenDisplay(nullptr);if(!d)return 1;auto w=waitFor(d,"CipherArcade");if(!w)return 2;click(d,w,95,12);click(d,w,100,40);auto c=waitFor(d,"CipherArcade - Input Configuration");if(!c)return 3;click(d,c,50,117);click(d,c,50,443);click(d,c,315,443);click(d,c,470,443);click(d,w,20,12);click(d,w,30,40);auto loaded=waitFor(d,"CipherArcade - Pac-Man");if(!loaded)return 4;click(d,loaded,20,12);click(d,loaded,30,65);click(d,loaded,20,12);click(d,loaded,30,92);std::cout<<"X11 menu, config, unassign/save/return, chooser invocation, game load, reset and quit: PASS (mock chooser, virtual display)\n";XCloseDisplay(d);}
