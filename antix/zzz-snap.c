#define _POSIX_C_SOURCE 200809L
#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include <X11/keysym.h>
#include <X11/Xutil.h>
#include <locale.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <time.h>
#include <fcntl.h>
#include <sys/file.h>
#include <sys/wait.h>
#include <string.h>

typedef struct {int x,y,w,h;} Rect;
static Display *d; static Window root; static Atom active,clients,extents,state,maxv,maxh,fullscreen,moveresize,interactive_move,normal_size; static volatile sig_atomic_t running=1; static int debug;
static Atom desktop,currentdesk,workarea,wtype,normaltype,skipbar,wmname,utf8;
static void stop(int s){(void)s;running=0;}
static int err(Display *a,XErrorEvent *b){(void)a;(void)b;return 0;}
static void nap(int ms){struct timespec t={ms/1000,(ms%1000)*1000000L};nanosleep(&t,NULL);}
static unsigned long *prop(Window w,Atom a,unsigned long *n){Atom type;int f;unsigned long rem;unsigned char *p=NULL;*n=0;if(XGetWindowProperty(d,w,a,0,4096,False,AnyPropertyType,&type,&f,n,&rem,&p)!=Success||f!=32){if(p)XFree(p);*n=0;return NULL;}return (unsigned long*)p;}
static Window focused(void){unsigned long n,*p=prop(root,active,&n);Window w=p&&n?p[0]:None;if(p)XFree(p);return w;}
static int geom(Window w,Rect *g){Window r,c;int x,y;unsigned int a,b,border,depth;if(!w||!XGetGeometry(d,w,&r,&x,&y,&a,&b,&border,&depth)||!XTranslateCoordinates(d,w,root,0,0,&x,&y,&c))return 0;*g=(Rect){x,y,(int)a,(int)b};return 1;}
static Window frame(Window w){for(int i=0;i<20&&w&&w!=root;i++){Window r,p,*ch=NULL;unsigned int n=0;if(!XQueryTree(d,w,&r,&p,&ch,&n))return None;if(ch)XFree(ch);if(p==root)return w;if(p==w)return None;w=p;}return None;}
static int hit(Window w,Window child,int x,int y,Rect *g){if(!geom(w,g))return 0;Window f=frame(w);if(child&&f==child)return 1;Rect r;if(f&&geom(f,&r)&&x>=r.x&&x<r.x+r.w&&y>=r.y&&y<r.y+r.h)return 1;unsigned long n,*p=prop(w,extents,&n);int l=8,t=40,rr=8,b=8;if(p&&n>=4){l=p[0];rr=p[1];t=p[2];b=p[3];}if(p)XFree(p);return x>=g->x-l&&x<g->x+g->w+rr&&y>=g->y-t&&y<g->y+g->h+b;}
static Window pick(Window child,int x,int y,Rect *g){Window a=focused();if(a&&hit(a,child,x,y,g))return a;unsigned long n,*p=prop(root,clients,&n);Window w=None;if(p){for(unsigned long i=n;i>0;i--)if(hit(p[i-1],child,x,y,g)){w=p[i-1];break;}XFree(p);}return w;}
static int zone(int x,int y){int sw=DisplayWidth(d,DefaultScreen(d)),sh=DisplayHeight(d,DefaultScreen(d));int l=x<30,r=x>=sw-30,t=y<30,b=y>=sh-30;if(l&&t)return 1;if(r&&t)return 2;if(l&&b)return 3;if(r&&b)return 4;if(l)return 5;if(r)return 6;if(t)return 7;return 0;}
static int ice(Window w,int z,int activate){
 char id[32];snprintf(id,sizeof id,"0x%lx",w);const char *h=z<=4?"50%":"100%";
 const char *vert=z==3||z==4?"bottom":"top",*side=z==2||z==4||z==6?"right":"left";
 fprintf(stderr,"snap window=%s zone=%d assist=%d\n",id,z,activate);
 pid_t p=fork();if(p==0){close(ConnectionNumber(d));
 if(z==7)execlp("icesh","icesh","-w",id,"maximize",(char*)NULL);
 else if(activate)execlp("icesh","icesh","-w",id,"restore","sizeto","50%",h,vert,side,"activate",(char*)NULL);
 else execlp("icesh","icesh","-w",id,"sizeto","50%",h,vert,side,(char*)NULL);
 perror("icesh");_exit(127);}
 if(p<0)return 0;int st;pid_t result;do{result=waitpid(p,&st,0);}while(result<0&&errno==EINTR);
 if(result<0||!WIFEXITED(st)||WEXITSTATUS(st)){fprintf(stderr,"icesh failed\n");return 0;}return 1;
}
static int max_flags(Window w){unsigned long n,*p=prop(w,state,&n);int v=0,h=0,f=0;for(unsigned long i=0;p&&i<n;i++){v|=p[i]==maxv;h|=p[i]==maxh;f|=p[i]==fullscreen;}if(p)XFree(p);return f?4:(v?1:0)|(h?2:0);}
static int maximized(Window w){return max_flags(w)==3;}
/* Return 1 for WM titlebar, 2 for a likely Firefox client-side drag strip. */
static int firefox(Window w){XClassHint c={0};int yes=0;if(XGetClassHint(d,w,&c)){const char *v[2]={c.res_name,c.res_class};for(int i=0;i<2;i++)if(v[i]){char b[128];snprintf(b,sizeof b,"%s",v[i]);for(char *q=b;*q;q++)if(*q>='A'&&*q<='Z')*q+=32;if(strstr(b,"firefox")||strstr(b,"iceweasel"))yes=1;}if(c.res_name)XFree(c.res_name);if(c.res_class)XFree(c.res_class);}return yes;}
static int title_hit(Window w,Rect g,int x,int y){unsigned long n,*p=prop(w,extents,&n);int t=p&&n>=4?(int)p[2]:28;if(p)XFree(p);if(x<g.x+24||x>=g.x+g.w-120)return 0;if(t>=8&&y>=g.y-t&&y<g.y)return 1;
 /* CSD has no native titlebar; limit fallback to the very top of browser chrome. */
 if(t<8&&firefox(w)&&y>=g.y&&y<g.y+32)return 2;return 0;}
static void sendmsg(Window w,Atom type,long a,long b,long c,long e,long f){XEvent ev={0};ev.xclient.type=ClientMessage;ev.xclient.display=d;ev.xclient.window=w;ev.xclient.message_type=type;ev.xclient.format=32;ev.xclient.data.l[0]=a;ev.xclient.data.l[1]=b;ev.xclient.data.l[2]=c;ev.xclient.data.l[3]=e;ev.xclient.data.l[4]=f;XSendEvent(d,root,False,SubstructureRedirectMask|SubstructureNotifyMask,&ev);XFlush(d);}
static void restore(Window w){sendmsg(w,state,0,maxv,maxh,2,0);}
static void follow(Window w,int x,int y,int offx,int offy){/* EWMH StaticGravity: client origin. */sendmsg(w,moveresize,StaticGravity|(1L<<8)|(1L<<9)|(2L<<12),x-offx,y-offy,0,0);}
static int has(Window w,Atom a,Atom v){unsigned long n,*p=prop(w,a,&n);int yes=0;for(unsigned long i=0;p&&i<n;i++)if(p[i]==v)yes=1;if(p)XFree(p);return yes;}
static unsigned long one(Window w,Atom a,unsigned long fallback){unsigned long n,*p=prop(w,a,&n);unsigned long v=p&&n?p[0]:fallback;if(p)XFree(p);return v;}
static Rect area(void){Rect g={0,0,DisplayWidth(d,DefaultScreen(d)),DisplayHeight(d,DefaultScreen(d))};unsigned long n,*p=prop(root,workarea,&n),desk=one(root,currentdesk,0);if(p&&desk<n/4){unsigned long i=desk*4;if(p[i+2]>0&&p[i+3]>0)g=(Rect){p[i],p[i+1],p[i+2],p[i+3]};}if(p)XFree(p);return g;}
static int eligible(Window w,Window exclude){if(!w||w==exclude)return 0;XWindowAttributes attr;if(!XGetWindowAttributes(d,w,&attr)||attr.override_redirect)return 0;unsigned long desk=one(root,currentdesk,0),wd=one(w,desktop,desk);if(wd!=desk&&wd!=0xffffffffUL)return 0;if(has(w,state,skipbar))return 0;unsigned long n,*p=prop(w,wtype,&n);int ok=!p||!n;for(unsigned long i=0;p&&i<n;i++)if(p[i]==normaltype)ok=1;if(p)XFree(p);return ok;}
static void name(Window w,char *out,size_t cap){Atom ty;int fmt;unsigned long n,rem;unsigned char *p=NULL;out[0]=0;if(XGetWindowProperty(d,w,wmname,0,256,False,utf8,&ty,&fmt,&n,&rem,&p)==Success&&fmt==8&&p&&n){size_t k=n<cap-1?n:cap-1;memcpy(out,p,k);out[k]=0;}if(p)XFree(p);if(!out[0]){char *v=NULL;if(XFetchName(d,w,&v)&&v){snprintf(out,cap,"%s",v);XFree(v);}}if(!out[0])snprintf(out,cap,"Window 0x%lx",w);for(size_t i=0;out[i];i++)if((unsigned char)out[i]<32)out[i]=' ';}
static unsigned long color(const char *hex,unsigned long fallback){XColor a,b;if(XAllocNamedColor(d,DefaultColormap(d,DefaultScreen(d)),hex,&a,&b))return a.pixel;return fallback;}
static void label(Window win,GC gc,XFontSet fs,int x,int y,const char *text,int maxw){char b[300];snprintf(b,sizeof b,"%s",text);size_t n=strlen(b);if(fs){while(n&&Xutf8TextEscapement(fs,b,(int)n)>maxw){do{n--;}while(n&&((unsigned char)b[n]&0xc0)==0x80);b[n]=0;}Xutf8DrawString(d,win,fs,gc,x,y,b,(int)n);}else{if(maxw/6<(int)n)n=maxw>0?maxw/6:0;XDrawString(d,win,gc,x,y,b,(int)n);}}
static int assist_enabled=1;
static Rect slot(Rect a,int z){int left=z==1||z==3||z==5,top=z==1||z==2;int x=left?a.x:a.x+a.w/2;int y=z<=4&&!top?a.y+a.h/2:a.y;return (Rect){x,y,left?a.w/2:a.w-a.w/2,z<=4?(top?a.h/2:a.h-a.h/2):a.h};}
static int outer_geom(Window w,Rect *g){if(!geom(w,g))return 0;unsigned long n,*p=prop(w,extents,&n);if(p&&n>=4&&p[0]<128&&p[1]<128&&p[2]<128&&p[3]<128){g->x-=(int)p[0];g->y-=(int)p[2];g->w+=(int)(p[0]+p[1]);g->h+=(int)(p[2]+p[3]);}else{Window f=frame(w);Rect r;if(f&&f!=w&&geom(f,&r))*g=r;}if(p)XFree(p);return 1;}
/* The target must contain a genuine tiled window (not a fullscreen or ordinary
   overlapping window). Four probes also allow two quarter windows to fill a half. */
static unsigned coverage(Rect a,Rect r){int tol=32;unsigned bits=0;if(r.x<a.x-tol||r.y<a.y-tol||r.x+r.w>a.x+a.w+tol||r.y+r.h>a.y+a.h+tol)return 0;if(r.w<a.w/2-tol||r.h<a.h/2-tol)return 0;
 for(int i=0;i<4;i++){int x0=a.x+a.w*(i%2)/2,x1=a.x+a.w*((i%2)+1)/2,y0=a.y+a.h*(i/2)/2,y1=a.y+a.h*((i/2)+1)/2;
 int l=r.x>x0?r.x:x0,t=r.y>y0?r.y:y0,rr=r.x+r.w<x1?r.x+r.w:x1,b=r.y+r.h<y1?r.y+r.h:y1;
 if(rr>l&&b>t&&10L*(rr-l)*(b-t)>=8L*(x1-x0)*(y1-y0))bits|=1u<<i;}return bits;}
static int occupied(Window exclude,Rect a){unsigned long n,*p=prop(root,clients,&n);unsigned bits=0;for(unsigned long i=0;p&&i<n;i++){Window w=p[i];XWindowAttributes at;Rect g;if(!eligible(w,exclude)||!XGetWindowAttributes(d,w,&at)||at.map_state!=IsViewable||max_flags(w)>=3||!outer_geom(w,&g))continue;bits|=coverage(a,g);if(bits==15)break;}if(p)XFree(p);return bits==15;}

/* Remember unsnapped client dimensions on the client itself. The X server
   discards this property when the window closes, avoiding stale XID entries. */
static int near_size(int value,int expected){
    return abs(value-expected)<=32;
}
static int tiled_size(Rect a,Rect outer){
    return near_size(outer.w,a.w/2)
        &&(near_size(outer.h,a.h)||near_size(outer.h,a.h/2));
}
static int fills_axis(int value,int span){
    return span>0&&value>=span*9/10;
}
static void remember_normal_size(Window w){
    Rect g,o,a=area();
    if(max_flags(w)!=0||!geom(w,&g)||!outer_geom(w,&o))return;
    if(tiled_size(a,o)||fills_axis(o.h,a.h)||fills_axis(o.w,a.w))return;
    if(g.w<1||g.h<1)return;
    unsigned long values[2]={(unsigned long)g.w,(unsigned long)g.h};
    XChangeProperty(d,w,normal_size,XA_CARDINAL,32,PropModeReplace,
                    (unsigned char*)values,2);
    XFlush(d);
    if(debug)fprintf(stderr,"normal: remember 0x%lx %dx%d\n",w,g.w,g.h);
}
/* Keep genuine normal sizes; when a prior half/quarter snap is the
   restored geometry, prefer the pre-snap dimensions if known.
   Limit an axis that still consumes almost the entire work area. */
static Rect restore_target(Rect a,Rect client,Rect outer,Rect saved){
    Rect target=client;
    int dw=outer.w-client.w,dh=outer.h-client.h;
    if(dw<0||dw>256)dw=0;
    if(dh<0||dh>256)dh=0;
    if(tiled_size(a,outer)&&saved.w>0&&saved.h>0){
        target.w=saved.w;target.h=saved.h;
    }
    if(fills_axis(target.w+dw,a.w))target.w=a.w*3/4-dw;
    if(fills_axis(target.h+dh,a.h))target.h=a.h*2/3-dh;
    if(target.w<1)target.w=client.w;
    if(target.h<1)target.h=client.h;
    return target;
}
static Rect restore_dimensions(Window w,Rect g){
    Rect o=g,a=area(),saved={0};
    outer_geom(w,&o);
    unsigned long n,*p=prop(w,normal_size,&n);
    if(p&&n==2&&p[0]>0&&p[0]<65536&&p[1]>0&&p[1]<65536){
        saved.w=(int)p[0];saved.h=(int)p[1];
    }
    if(p)XFree(p);
    Rect target=restore_target(a,g,o,saved);
    if(target.w==g.w&&target.h==g.h)return g;
    XSizeHints hints;long supplied;
    if(XGetWMNormalHints(d,w,&hints,&supplied)&&(hints.flags&PMinSize)){
        if(target.w<hints.min_width)target.w=hints.min_width;
        if(target.h<hints.min_height)target.h=hints.min_height;
    }
    if(target.w==g.w&&target.h==g.h)return g;
    fprintf(stderr,"restore: size %dx%d -> %dx%d (saved %dx%d)\n",
            g.w,g.h,target.w,target.h,saved.w,saved.h);
    /* Request only size; cursor placement happens after geometry settles. */
    sendmsg(w,moveresize,StaticGravity|(1L<<10)|(1L<<11)|(2L<<12),
            0,0,target.w,target.h);
    Rect actual=g;
    int stable=0;
    for(int i=0;i<24;i++){
        nap(5);
        Rect next;
        if(!geom(w,&next))break;
        if(next.w==target.w&&next.h==target.h){actual=next;break;}
        if(next.w!=g.w||next.h!=g.h){
            if(next.w==actual.w&&next.h==actual.h)stable++;else stable=0;
            if(stable>=2){actual=next;break;}
        }
        actual=next;
    }
    fprintf(stderr,"restore: actual size %dx%d\n",actual.w,actual.h);
    return actual;
}
static int tile(Window w,int z,int activate){
 remember_normal_size(w);
 if(z==7)return ice(w,z,activate);int flags=max_flags(w);if(flags&4)return 0;
 if(flags&3){restore(w);for(int i=0;i<30&&(max_flags(w)&3);i++)nap(15);if(max_flags(w)&3){fprintf(stderr,"snap: maximize state did not clear\n");return 0;}nap(35);remember_normal_size(w);}
 return ice(w,z,activate);
}
enum { ICON = 64, ROW_TOP = 38, ROW_HEIGHT = 72, ROW_STEP = 80 };

static int candidate_at(int x, int y, int width, int rows, int page, int count) {
    if (x < 12 || x >= width-12 || y < ROW_TOP) return -1;
    int offset = y-ROW_TOP, row = offset/ROW_STEP;
    int index = page*rows + row;
    return row < rows && offset%ROW_STEP < ROW_HEIGHT && index < count ? index : -1;
}

static unsigned long channel(unsigned value, unsigned long mask) {
    if (!mask) return 0;
    unsigned long unit = mask & -mask;
    return ((value*(mask/unit)+127)/255)*unit;
}

static Pixmap window_icon(Window client, Window panel, GC gc, unsigned long background) {
    int screen = DefaultScreen(d);
    Visual *visual = DefaultVisual(d,screen);
    if (visual->class != TrueColor) return None;
    static Atom icon_atom;
    if (!icon_atom) icon_atom = XInternAtom(d,"_NET_WM_ICON",False);
    Atom type;
    int format;
    unsigned long n, remaining;
    unsigned char *data = NULL;
    int status = XGetWindowProperty(d,client,icon_atom,0,1<<20,False,XA_CARDINAL,
                                    &type,&format,&n,&remaining,&data);
    unsigned long *words = (unsigned long *)data, *best = NULL, bw = 0, bh = 0;
    long score = 10000000;
    if (status == Success && data && type == XA_CARDINAL && format == 32) {
        for (unsigned long i=0; n-i>=2;) {
            unsigned long w=words[i++], h=words[i++];
            if (!w || !h || w > (n-i)/h) break;
            long size = w>h ? w : h;
            long cost = labs(size-ICON);
            if (cost < score) { best=words+i; bw=w; bh=h; score=cost; }
            i += w*h;
        }
    }
    Pixmap pixmap = None;
    if (best) {
        unsigned depth=DefaultDepth(d,screen);
        XImage *img=XCreateImage(d,visual,depth,ZPixmap,0,NULL,ICON,ICON,32,0);
        if (img && (img->data=calloc(ICON,img->bytes_per_line))) {
            unsigned long side=bw>bh?bw:bh;
            int w=(bw*ICON+side-1)/side, h=(bh*ICON+side-1)/side;
            for (int y=0;y<ICON;y++) for (int x=0;x<ICON;x++) {
                int ix=x-(ICON-w)/2, iy=y-(ICON-h)/2;
                unsigned long pixel=background;
                if (ix>=0 && ix<w && iy>=0 && iy<h) {
                    unsigned long argb=best[(iy*bh/h)*bw+ix*bw/w];
                    unsigned alpha=(argb>>24)&255;
                    unsigned r=(((argb>>16)&255)*alpha+53*(255-alpha)+127)/255;
                    unsigned g=(((argb>>8)&255)*alpha+68*(255-alpha)+127)/255;
                    unsigned b=((argb&255)*alpha+87*(255-alpha)+127)/255;
                    pixel=channel(r,visual->red_mask)|channel(g,visual->green_mask)|channel(b,visual->blue_mask);
                }
                XPutPixel(img,x,y,pixel);
            }
            pixmap=XCreatePixmap(d,panel,ICON,ICON,depth);
            XPutImage(d,pixmap,gc,img,0,0,0,0,ICON,ICON);
        }
        if (img) XDestroyImage(img);
    }
    if (data) XFree(data);
    return pixmap;
}

static void assist(Window exclude,int z){
 if(!assist_enabled||z<1||z>6)return;
 int target=z==1?2:z==2?1:z==3?4:z==4?3:z==5?6:5;Rect g=area(),a_slot=slot(g,target);
 if(occupied(exclude,a_slot)){fprintf(stderr,"assist: opposite slot occupied (zone=%d)\n",target);return;}
 unsigned long n,*p=prop(root,clients,&n);Window list[128];char names[128][256];int count=0;
 for(unsigned long i=n;p&&i>0&&count<128;i--){Window w=p[i-1];if(eligible(w,exclude)){list[count]=w;name(w,names[count],sizeof names[count]);count++;}}if(p)XFree(p);if(!count)return;
 int w=a_slot.w,h=a_slot.h,x=a_slot.x,y=a_slot.y;
 if(w<150||h<140)return;unsigned long black=BlackPixel(d,DefaultScreen(d)),white=WhitePixel(d,DefaultScreen(d));
 unsigned long bg=color("#202934",black),card=color("#354457",black),sel=color("#426b99",white),fg=color("#f0f4f8",white),muted=color("#b8c9d9",white);
 XSetWindowAttributes a={0};a.override_redirect=True;a.background_pixel=bg;a.event_mask=ExposureMask|ButtonPressMask|ButtonReleaseMask|PointerMotionMask|KeyPressMask;Window win=XCreateWindow(d,root,x,y,w,h,0,CopyFromParent,InputOutput,CopyFromParent,CWOverrideRedirect|CWBackPixel|CWEventMask,&a);XStoreName(d,win,"ZZZ Snap Assist");GC gc=XCreateGC(d,win,0,NULL);char **missing=NULL,*def=NULL;int miss=0;XFontSet fs=XCreateFontSet(d,"-*-sans-medium-r-normal--14-*-*-*-*-*-*-*,fixed",&missing,&miss,&def);if(missing)XFreeStringList(missing);
 XMapRaised(d,win);XSync(d,False);int pg=XGrabPointer(d,win,False,ButtonPressMask|ButtonReleaseMask|PointerMotionMask,GrabModeAsync,GrabModeAsync,None,None,CurrentTime);int kg=XGrabKeyboard(d,win,False,GrabModeAsync,GrabModeAsync,CurrentTime);int page=0,hover=-1,done=0,chosen=-1;Pixmap icons[128]={0}; int loaded[128]={0}; int rows=(h-ROW_TOP-30)/ROW_STEP;if(rows<1)rows=1;if(rows>10)rows=10;int redraw=1;struct timespec start,now;clock_gettime(CLOCK_MONOTONIC,&start);
 fprintf(stderr,"assist: %d windows zone=%d pointer=%d keyboard=%d\n",count,target,pg,kg);
 while(running&&!done){if(redraw){XSetForeground(d,gc,bg);XFillRectangle(d,win,gc,0,0,w,h);XSetForeground(d,gc,fg);label(win,gc,fs,14,24,"Bir pencere seç",w-28);
 for(int i=0;i<rows && page*rows+i<count;i++) {
     int k=page*rows+i, yy=ROW_TOP+ROW_STEP*i;
     XSetForeground(d,gc,k==hover?sel:card);
     XFillRectangle(d,win,gc,12,yy,w-24,ROW_HEIGHT);
     if (!loaded[k]) { icons[k]=window_icon(list[k],win,gc,card); loaded[k]=1; }
     XSetForeground(d,gc,fg);
     if (icons[k]) XCopyArea(d,icons[k],win,gc,0,0,ICON,ICON,18,yy+4);
     else {
         XDrawRectangle(d,win,gc,26,yy+17,46,36);
         XDrawLine(d,win,gc,26,yy+25,72,yy+25);
     }
     label(win,gc,fs,92,yy+41,names[k],w-110);
 }
 XSetForeground(d,gc,muted);
 if(page>0) label(win,gc,fs,12,h-10,"Önceki",60);
 if((page+1)*rows<count) label(win,gc,fs,w-70,h-10,"Sonraki",60);
 XFlush(d);redraw=0;}
 while(XPending(d)){XEvent e;XNextEvent(d,&e);if(e.type==Expose)redraw=1;else if(e.type==MotionNotify){int k=candidate_at(e.xmotion.x,e.xmotion.y,w,rows,page,count);if(k!=hover){hover=k;redraw=1;}}else if(e.type==ButtonPress){int ex=e.xbutton.x,ey=e.xbutton.y;unsigned int button=e.xbutton.button;if(button==4||button==5){if(button==4&&page>0)page--;if(button==5&&(page+1)*rows<count)page++;hover=-1;redraw=1;}else if(button==1){int k=candidate_at(ex,ey,w,rows,page,count);
 if (ey>=h-28 && ey<h-3 && ex>=12 && ex<72 && page>0) { page--; hover=-1; redraw=1; }
 else if (ey>=h-28 && ey<h-3 && ex>=w-70 && ex<w-10 && (page+1)*rows<count) { page++; hover=-1; redraw=1; }
 else { chosen=k; done=1; }
 }else if(button==3)done=1;}else if(e.type==KeyPress){KeySym key=XLookupKeysym(&e.xkey,0);if(key==XK_Escape)done=1;else if(key==XK_Down||key==XK_Up){if(hover<0)hover=page*rows;else if(key==XK_Down&&hover<count-1)hover++;else if(key==XK_Up&&hover>0)hover--;page=hover/rows;redraw=1;}else if(key==XK_Return&&hover>=0&&hover<count){chosen=hover;done=1;}}}
 clock_gettime(CLOCK_MONOTONIC,&now);if(now.tv_sec-start.tv_sec>=30)done=1;if(!done)nap(25);}
 /* Wait for selection click release before allowing the main drag loop to resume. */
 if(pg==GrabSuccess){for(int i=0;i<80;i++){Window rt,ch;int rx,ry,wx,wy;unsigned int mask;if(!XQueryPointer(d,root,&rt,&ch,&rx,&ry,&wx,&wy,&mask)||!(mask&Button1Mask))break;nap(15);}XUngrabPointer(d,CurrentTime);}if(kg==GrabSuccess)XUngrabKeyboard(d,CurrentTime);for(int i=0;i<count;i++)if(icons[i])XFreePixmap(d,icons[i]);if(fs)XFreeFontSet(d,fs);XFreeGC(d,gc);XDestroyWindow(d,win);XSync(d,False);while(XPending(d)){XEvent e;XNextEvent(d,&e);}if(chosen>=0&&running&&eligible(list[chosen],exclude))tile(list[chosen],target,1);
}
static void snap(Window w,int z){if(tile(w,z,0)){nap(150);assist(w,z);}}
/* EWMH _NET_WM_MOVERESIZE_CANCEL ends IceWM's interactive move.
   Never send a synthetic physical release: acquire the pointer only
   after the WM has relinquished its own grab. */
static int grab_drag(void){
    return XGrabPointer(d,root,False,ButtonReleaseMask|PointerMotionMask,
                       GrabModeAsync,GrabModeAsync,None,None,CurrentTime);
}
static int pointer_position(int *x,int *y,unsigned int *mask){
    Window rt,ch;int wx,wy;
    return XQueryPointer(d,root,&rt,&ch,x,y,&wx,&wy,mask);
}
static int button_down(void){
    int x,y;unsigned int mask;
    return pointer_position(&x,&y,&mask)&&(mask&Button1Mask);
}
static int busy_grab(int status){
    return status==AlreadyGrabbed||status==GrabFrozen;
}
static int grab_maximized_drag(Window w,int x,int y,int title_kind,int *had_grab){
    int status=grab_drag();
    *had_grab=busy_grab(status);
    fprintf(stderr,"restore: title=%d initial grab=%d\n",title_kind,status);
    if(status==GrabSuccess){
        /* For CSD, a free pointer is not proof of a window drag:
           a tab or toolbar interaction must not be intercepted. */
        if(title_kind==1&&button_down())return GrabSuccess;
        XUngrabPointer(d,CurrentTime);
        return AlreadyGrabbed;
    }
    if(!busy_grab(status)||!button_down()||focused()!=w||!maximized(w))
        return status;
    /* Direction 11 is EWMH CANCEL; button 1 and source 2 (pager). */
    sendmsg(w,interactive_move,x,y,11,Button1,2);
    fprintf(stderr,"restore: requested EWMH drag cancel\n");
    for(int i=0;i<(title_kind==2?8:20)&&running&&button_down();i++){
        status=grab_drag();
        if(status==GrabSuccess){
            if(button_down()){
                fprintf(stderr,"restore: drag handoff accepted\n");
                return status;
            }
            XUngrabPointer(d,CurrentTime);
            return AlreadyGrabbed;
        }
        if(!busy_grab(status))break;
        nap(5);
    }
    fprintf(stderr,"restore: handoff unavailable, grab=%d\n",status);
    return status;
}
static int restore_position(Window w,Rect start,int sx,int sy,int x,int y,
                            int live,int *offx,int *offy){
    restore(w);
    Rect g;int ok=0;
    for(int i=0;i<30;i++){
        nap(5);
        if(!maximized(w)&&geom(w,&g)){
            ok=1;
            if(g.w!=start.w||g.h!=start.h||i>=10)break;
        }
    }
    if(!ok)return 0;
    g=restore_dimensions(w,g);
    double ratio=(double)(sx-start.x)/(start.w>0?start.w:1);
    if(ratio<0.05)ratio=0.05;
    if(ratio>0.95)ratio=0.95;
    *offx=(int)(g.w*ratio);
    unsigned long n,*p=prop(w,extents,&n);
    int t=p&&n>=4?(int)p[2]:24;if(p)XFree(p);
    *offy=t>=8?-t/2:12;
    if(t>=8&&sy<start.y){
        int original=sy-start.y;
        if(original>=-t&&original<0)*offy=original;
    }
    if(live){unsigned int mask;pointer_position(&x,&y,&mask);}
    follow(w,x,y,*offx,*offy);
    return 1;
}
int main(int argc,char **argv){
 for(int i=1;i<argc;i++){if(!strcmp(argv[i],"--debug"))debug=1;else if(!strcmp(argv[i],"--no-assist"))assist_enabled=0;else{puts("ZZZ Snap 1.0 [--debug] [--no-assist]");return 0;}}
 setlocale(LC_CTYPE,"");d=XOpenDisplay(NULL);if(!d)return 1;root=DefaultRootWindow(d);XSetErrorHandler(err);
 active=XInternAtom(d,"_NET_ACTIVE_WINDOW",False);clients=XInternAtom(d,"_NET_CLIENT_LIST_STACKING",False);extents=XInternAtom(d,"_NET_FRAME_EXTENTS",False);
 state=XInternAtom(d,"_NET_WM_STATE",False);maxv=XInternAtom(d,"_NET_WM_STATE_MAXIMIZED_VERT",False);maxh=XInternAtom(d,"_NET_WM_STATE_MAXIMIZED_HORZ",False);fullscreen=XInternAtom(d,"_NET_WM_STATE_FULLSCREEN",False);moveresize=XInternAtom(d,"_NET_MOVERESIZE_WINDOW",False);interactive_move=XInternAtom(d,"_NET_WM_MOVERESIZE",False);normal_size=XInternAtom(d,"_ZZZ_SNAP_NORMAL_SIZE",False);
 desktop=XInternAtom(d,"_NET_WM_DESKTOP",False);currentdesk=XInternAtom(d,"_NET_CURRENT_DESKTOP",False);workarea=XInternAtom(d,"_NET_WORKAREA",False);wtype=XInternAtom(d,"_NET_WM_WINDOW_TYPE",False);normaltype=XInternAtom(d,"_NET_WM_WINDOW_TYPE_NORMAL",False);skipbar=XInternAtom(d,"_NET_WM_STATE_SKIP_TASKBAR",False);wmname=XInternAtom(d,"_NET_WM_NAME",False);utf8=XInternAtom(d,"UTF8_STRING",False);
 char lock[512];const char *r=getenv("XDG_RUNTIME_DIR");if(r&&*r)snprintf(lock,sizeof lock,"%s/zzz-snap.lock",r);else snprintf(lock,sizeof lock,"/tmp/zzz-snap-%lu.lock",(unsigned long)getuid());int fd=open(lock,O_CREAT|O_RDWR|O_NOFOLLOW,0600);if(fd<0||flock(fd,LOCK_EX|LOCK_NB))return 1;fcntl(fd,F_SETFD,FD_CLOEXEC);signal(SIGINT,stop);signal(SIGTERM,stop);fprintf(stderr,"ZZZ Snap 1.0 ready\n");
 int was=0,sx=0,sy=0,moved=0,px=0,py=0,can_restore=0,drag_title=0,restored=0,owned=0,tracking=0,deferred=0,offx=0,offy=0,lx=0,ly=0;Window w=None,hover=None;Rect start={0},prev={0};
 while(running){Window rt,child;int x,y,wx,wy;unsigned int mask;if(!XQueryPointer(d,root,&rt,&child,&x,&y,&wx,&wy,&mask)){nap(50);continue;}int down=!!(mask&Button1Mask);
 if(down&&!was){w=pick(child,x,y,&start);sx=x;sy=y;moved=0;restored=0;can_restore=0;drag_title=0;owned=0;tracking=0;deferred=0;
 if(hover&&w==hover&&abs(x-px)+abs(y-py)<24){start=prev;sx=px;sy=py;}if(!w&&hover&&abs(x-px)+abs(y-py)<24){w=hover;start=prev;sx=px;sy=py;}
 if(w){drag_title=title_hit(w,start,sx,sy);if(maximized(w))can_restore=drag_title;}
 if(debug)fprintf(stderr,"press x=%d y=%d window=0x%lx restore-candidate=%d\n",x,y,w,can_restore);
 }else if(down&&w){if(abs(x-sx)+abs(y-sy)>12)moved=1;
 /* Native bars use the existing handoff. Firefox's client-side
    title strip needs a stronger downward gesture before nonexclusive
    tracking, since its client can retain the pointer grab. */
 if(can_restore&&!restored&&!deferred&&y-sy>=(can_restore==2?30:14)){
 int had_grab=0;
 int grab=grab_maximized_drag(w,x,y,can_restore,&had_grab);
 int csd_track=can_restore==2&&had_grab&&busy_grab(grab)
     &&sy>=start.y&&sy-start.y<=12&&abs(x-sx)<=y-sy+20
     &&focused()==w&&maximized(w)&&button_down();
 if(grab==GrabSuccess||csd_track){
     owned=grab==GrabSuccess;
     restored=restore_position(w,start,sx,sy,x,y,1,&offx,&offy);
     if(!restored){
         if(owned)XUngrabPointer(d,CurrentTime);
         owned=0;tracking=0;deferred=1;
     }else{
         tracking=1;lx=x;ly=y;
         fprintf(stderr,"restore: live drag (%s)\n",owned?"exclusive":"CSD nonexclusive");
     }
 }else{deferred=1;fprintf(stderr,"restore: fallback until release (%d)\n",grab);}
 }
 if(owned){while(XPending(d)){XEvent e;XNextEvent(d,&e);}}
 if(tracking&&restored&&(x!=lx||y!=ly)){
     follow(w,x,y,offx,offy);lx=x;ly=y;
 }
 }else if(!down&&was){int z=zone(x,y);if(abs(x-sx)+abs(y-sy)>12)moved=1;if(debug)fprintf(stderr,"release x=%d y=%d zone=%d moved=%d window=0x%lx restored=%d\n",x,y,z,moved,w,restored);
 if(owned){XUngrabPointer(d,CurrentTime);XSync(d,False);owned=0;while(XPending(d)){XEvent e;XNextEvent(d,&e);}}
 if(w&&can_restore&&!restored&&(deferred||y-sy>=14)&& (can_restore!=2||(y-sy>=35&&focused()==w))){deferred=1;nap(140);if(maximized(w)){restored=restore_position(w,start,sx,sy,x,y,0,&offx,&offy);if(restored)fprintf(stderr,"restore: single move after release\n");}else restored=1;}
 if(debug&&tracking&&w){Rect end;XSync(d,False);if(geom(w,&end))fprintf(stderr,"restore: tracked end x=%d y=%d pointer=%d,%d\n",end.x,end.y,x,y);}
 if(restored&&w){if(z){nap(140);snap(w,z);}else if(!deferred&& (x!=lx||y!=ly))follow(w,x,y,offx,offy);}
 else if(z&&moved&&w){nap(140);Rect end;if(geom(w,&end)){int delta=abs(end.x-start.x)+abs(end.y-start.y);int resize=abs(end.w-start.w)+abs(end.h-start.h);if(debug)fprintf(stderr,"window movement=%d size change=%d\n",delta,resize);if((delta>8&&resize<12)||(drag_title==1&&abs(x-sx)+abs(y-sy)>24)||(delta>8&&resize>=12&&max_flags(w)==3&&drag_title==2&&focused()==w))snap(w,z);}}w=None;tracking=0;restored=0;can_restore=0;drag_title=0;hover=None;
 }
 if(!down){if(x!=px||y!=py||was||!hover)hover=pick(child,x,y,&prev);else if(hover)geom(hover,&prev);px=x;py=y;}was=down;nap(tracking?8:down?20:35);
 }XCloseDisplay(d);close(fd);return 0;
}
