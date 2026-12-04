#!/usr/bin/env python3
"""Snap Assist for XFCE/X11. No changes to XFWM settings; local thumbnails only."""
import os
import sys
import time
import fcntl
from pathlib import Path


def halves(area):
    x, y, w, h = area
    left = w // 2
    return (x, y, left, h), (x + left, y, w - left, h)


def side_of(rect, area, tolerance=12):
    # Compare all four frame edges rather than just size.
    def edges(r):
        x, y, w, h = r
        return x, y, x + w, y + h
    for side, target in zip(('left', 'right'), halves(area)):
        if all(abs(a-b) <= tolerance for a,b in zip(edges(rect), edges(target))):
            return side
    return None


class Transition:
    def __init__(self):
        self.last = None
        self.pending = None
        self.since = 0.0

    def reset(self):
        self.last = self.pending = None

    def update(self, xid, side, area, held, now):
        current = (xid, side, area)
        if self.last is None or self.last[0] != xid:
            self.last, self.pending = current, None
            return False
        if self.last != current:
            self.pending = current if side else None
            self.since = now
            self.last = current
        if self.pending != current:
            return False
        if held:
            self.since = now
            return False
        if now - self.since >= 0.28:
            self.pending = None
            return True
        return False


def self_test():
    area = (0, 24, 1366, 744)
    l,r = halves(area)
    assert l == (0,24,683,744) and r == (683,24,683,744)
    assert side_of(l,area) == 'left' and side_of(r,area) == 'right'
    assert side_of(area,area) is None
    assert side_of((0,24,683,372),area) is None
    assert side_of((684,25,681,740),area) == 'right'
    assert halves((-1280,0,1281,720))[1] == (-640,0,641,720)
    t=Transition()
    assert not t.update(1,None,area,False,0)
    assert not t.update(1,'left',area,True,1)
    assert not t.update(1,'left',area,True,2)
    assert not t.update(1,'left',area,False,2.1)
    assert t.update(1,'left',area,False,2.4)
    assert not t.update(1,'left',area,False,3)
    assert not t.update(2,'right',area,False,4)
    assert not t.update(2,None,area,False,5)
    assert not t.update(2,'right',area,False,6)
    assert t.update(2,'right',area,False,6.3)
    print('Snap Assist: 16 geometri/gecis kontrolu basarili.')


def main():
    if '--self-test' in sys.argv:
        self_test(); return
    if os.environ.get('XDG_SESSION_TYPE','x11').lower() == 'wayland' or not os.environ.get('DISPLAY'):
        sys.exit('Snap Assist X11 oturumu gerektirir.')
    import gi
    gi.require_version('Gtk','3.0')
    gi.require_version('Wnck','3.0')
    gi.require_version('Gdk','3.0')
    from gi.repository import Gtk, Gdk, Wnck, GLib, GdkPixbuf, Pango
    from Xlib import X, display as xd
    from PIL import Image
    runtime = Path(os.environ.get('XDG_RUNTIME_DIR', str(Path.home()/'.cache')))
    runtime.mkdir(parents=True,exist_ok=True)
    lock = open(runtime/'xfce-snap-assist.lock','w')
    try:
        fcntl.flock(lock,fcntl.LOCK_EX|fcntl.LOCK_NB)
    except BlockingIOError:
        sys.exit('Snap Assist zaten calisiyor.')
    screen = Wnck.Screen.get_default()
    if screen is None:
        sys.exit('X11 ekranina erisilemedi.')
    screen.force_update()
    gd = Gdk.Display.get_default()
    xdisplay = xd.Display()
    root = xdisplay.screen().root
    # A failed Composite request is recoverable: use an icon instead.
    xdisplay.set_error_handler(lambda error, request: None)
    css = Gtk.CssProvider()
    css.load_from_data(b'''
    window.snap-assist {background-color:#222831;color:#f1f5f9;border:1px solid #64748b;}
    .snap-assist label {color:#f1f5f9;}
    .snap-assist .subtitle {color:#cbd5e1;}
    .snap-assist button.tile {background-image:none;background-color:#343e4c;border:1px solid #526172;border-radius:7px;padding:8px;}
    .snap-assist button.tile:hover,.snap-assist button.tile:focus {background-color:#465c78;border-color:#8abaff;}
    ''')
    Gtk.StyleContext.add_provider_for_screen(Gdk.Screen.get_default(),css,Gtk.STYLE_PROVIDER_PRIORITY_APPLICATION)

    class App:
        def __init__(self):
            self.transition=Transition()
            self.popup=None
            self.anchor=None
            self.area=None
            self.side=None
            self.workspace=None
            self.suppress=0
            GLib.timeout_add(180,self.tick)

        def geometry(self,w):
            return tuple(w.get_geometry())

        def workarea(self,w):
            x,y,a,b=self.geometry(w)
            monitor=gd.get_monitor_at_point(x+a//2,y+b//2)
            if monitor is None:
                return None
            r=monitor.get_workarea()
            return (r.x,r.y,r.width,r.height)

        def eligible(self,w,ws):
            return (w is not None and w.get_window_type()==Wnck.WindowType.NORMAL
                    and not w.is_skip_tasklist() and not w.is_fullscreen()
                    and (ws is None or w.is_on_workspace(ws)))

        def classify(self,w,area):
            if not area or w.is_minimized() or w.is_maximized() or w.is_fullscreen():
                return None
            return side_of(self.geometry(w),area)

        def tick(self):
            try:
                if self.popup is not None:
                    w=Wnck.Window.get(self.anchor)
                    ws=screen.get_active_workspace()
                    if (not self.eligible(w,ws) or ws!=self.workspace or self.workarea(w)!=self.area
                            or self.classify(w,self.area)!=self.side):
                        self.dismiss()
                    return True
                if time.monotonic()<self.suppress:
                    return True
                w=screen.get_active_window(); ws=screen.get_active_workspace()
                if not self.eligible(w,ws):
                    self.transition.reset(); return True
                area=self.workarea(w)
                if area is None:
                    self.transition.reset(); return True
                side=self.classify(w,area)
                held=False
                if side:
                    held=bool(root.query_pointer().mask & X.Button1Mask)
                if self.transition.update(w.get_xid(),side,area,held,time.monotonic()):
                    self.show(w,area,side,ws)
            except Exception as exc:
                print('Snap Assist:',exc,file=sys.stderr,flush=True)
                self.dismiss()
            return True

        def thumbnail(self,w,width,height):
            if w.is_minimized() or not xdisplay.has_extension('Composite'):
                return None
            pix=None
            try:
                obj=xdisplay.create_resource_object('window',w.get_xid())
                if obj.get_attributes().map_state != X.IsViewable:
                    return None
                # Reuse the compositor's backing pixmap; never redirect windows ourselves.
                pix=obj.composite_name_window_pixmap()
                g=pix.get_geometry(); a,b=g.width,g.height
                if a<1 or b<1 or a*b>4000000 or g.depth not in (24,32):
                    return None
                raw=pix.get_image(0,0,a,b,X.ZPixmap,0xffffffff)
                if raw is None or len(raw.data)!=a*b*4:
                    return None
                # Intel/x86 Xorg normally uses little-endian BGRX at depth 24/32.
                if xdisplay.display.info.image_byte_order!=X.LSBFirst:
                    return None
                im=Image.frombytes('RGB',(a,b),raw.data,'raw','BGRX')
                im.thumbnail((width,height),Image.Resampling.BILINEAR)
                data=GLib.Bytes.new(im.tobytes())
                return GdkPixbuf.Pixbuf.new_from_bytes(data,GdkPixbuf.Colorspace.RGB,False,8,im.width,im.height,im.width*3)
            except Exception:
                return None
            finally:
                if pix is not None:
                    try: pix.free(); xdisplay.flush()
                    except Exception: pass

        def dismiss(self):
            p=self.popup
            self.popup=None
            self.anchor=None
            if p is not None:
                p.destroy()
            self.transition.reset()
            self.suppress=time.monotonic()+0.65

        def show(self,w,area,side,ws):
            opposite='right' if side=='left' else 'left'
            target=halves(area)[1 if side=='left' else 0]
            candidates=[]
            for other in reversed(screen.get_windows_stacked()):
                if other.get_xid()==w.get_xid() or not self.eligible(other,ws):
                    continue
                actions=other.get_actions()
                if not (actions & Wnck.WindowActions.MOVE and actions & Wnck.WindowActions.RESIZE):
                    continue
                if not other.is_minimized() and self.classify(other,area)==opposite:
                    # An already filled opposite half is not a vacant slot.
                    if self.workarea(other)==area: return
                candidates.append(other)
            if not candidates: return
            x,y,width,height=target
            self.anchor=w.get_xid(); self.area=area; self.side=side; self.workspace=ws
            p=Gtk.Window(type=Gtk.WindowType.TOPLEVEL)
            self.popup=p
            p.set_title('Snap Assist'); p.set_decorated(False); p.set_skip_taskbar_hint(True)
            p.set_skip_pager_hint(True); p.set_keep_above(True); p.set_resizable(False)
            p.set_type_hint(Gdk.WindowTypeHint.DIALOG)
            p.get_style_context().add_class('snap-assist')
            p.set_default_size(width,height); p.move(x,y)
            p.connect('delete-event',lambda *args: (self.dismiss(),True)[1])
            p.connect('key-press-event',self.key)
            p.connect('focus-out-event',lambda *args: (self.dismiss(),False)[1])
            outer=Gtk.Box(orientation=Gtk.Orientation.VERTICAL,spacing=10)
            # Give otherwise windowless GTK widgets a background event surface.
            background=Gtk.EventBox(); background.set_visible_window(False)
            background.add_events(Gdk.EventMask.BUTTON_PRESS_MASK | Gdk.EventMask.BUTTON_RELEASE_MASK)
            p.add(background)
            outer.set_border_width(14); background.add(outer)
            # Capture clicks before the scrolling viewport handles them. Tile and
            # scrollbar clicks are left alone so selection and scrolling still work.
            gesture=Gtk.GestureMultiPress.new(p)
            gesture.set_button(1)
            gesture.set_propagation_phase(Gtk.PropagationPhase.CAPTURE)
            gesture.connect('pressed',self.background_click,p)
            p.blank_click_gesture=gesture
            header=Gtk.Box(spacing=8); outer.pack_start(header,False,False,0)
            title=Gtk.Label(); title.set_markup('<b>Snap Assist</b>'); title.set_xalign(0)
            header.pack_start(title,True,True,0)
            sub=Gtk.Label(label='Boş alana yerleştirmek için bir pencere seç.'); sub.set_xalign(0)
            sub.set_line_wrap(True); sub.get_style_context().add_class('subtitle'); outer.pack_start(sub,False,False,0)
            sc=Gtk.ScrolledWindow(); sc.set_policy(Gtk.PolicyType.NEVER,Gtk.PolicyType.AUTOMATIC)
            outer.pack_start(sc,True,True,0)
            grid=Gtk.Grid(column_spacing=10,row_spacing=10,column_homogeneous=True)
            grid.set_valign(Gtk.Align.START)
            sc.add(grid)
            columns=2 if width>=400 else 1
            tw=max(90,min(260,(width-70)//columns)); th=min(130,max(65,height//5))
            # Capture only when assist opens; no continuous screenshots.
            for i,other in enumerate(candidates):
                b=Gtk.Button(); b.get_style_context().add_class('tile')
                box=Gtk.Box(orientation=Gtk.Orientation.VERTICAL,spacing=6); b.add(box)
                image=Gtk.Image(); image.set_size_request(tw,th)
                thumb=self.thumbnail(other,tw,th) if i<12 else None
                if thumb is not None: image.set_from_pixbuf(thumb)
                else:
                    icon=other.get_icon()
                    if icon is not None:
                        image.set_from_pixbuf(icon.scale_simple(48,48,GdkPixbuf.InterpType.BILINEAR))
                    else: image.set_from_icon_name('application-x-executable',Gtk.IconSize.DIALOG)
                box.pack_start(image,False,False,0)
                label=Gtk.Label(label=other.get_name() or 'Pencere'); label.set_ellipsize(Pango.EllipsizeMode.END)
                label.set_max_width_chars(24); box.pack_start(label,False,False,0)
                b.set_tooltip_text(other.get_name()); b.connect('clicked',self.choose,other.get_xid(),target)
                grid.attach(b,i%columns,i//columns,1,1)
            foot=Gtk.Label(label='Boş alana tıkla veya Esc — Kapat'); foot.get_style_context().add_class('subtitle'); outer.pack_end(foot,False,False,0)
            p.show_all(); p.move(x,y); p.resize(width,height); p.present()

        def background_click(self,gesture,n_press,x,y,p):
            if self.popup is not p:
                return
            event=gesture.get_last_event(gesture.get_current_sequence())
            if event is None:
                return
            widget=Gtk.get_event_widget(event)
            while widget is not None and widget is not p:
                if isinstance(widget,(Gtk.Button,Gtk.Range,Gtk.Scrollbar)):
                    return
                widget=widget.get_parent()
            # Claim only background clicks. Defer destruction until the current
            # GTK event is dispatched; don't let an old callback close a new popup.
            gesture.set_state(Gtk.EventSequenceState.CLAIMED)
            def close_background():
                if self.popup is p:
                    self.dismiss()
                return False
            GLib.idle_add(close_background)

        def key(self,p,event):
            if event.keyval==Gdk.KEY_Escape:
                self.dismiss(); return True
            return False

        def choose(self,button,xid,target):
            stamp=Gtk.get_current_event_time()
            self.dismiss(); self.suppress=time.monotonic()+1.8
            w=Wnck.Window.get(xid)
            if w is None: return
            if w.is_minimized(): w.unminimize(stamp)
            if w.is_maximized_horizontally(): w.unmaximize_horizontally()
            if w.is_maximized_vertically(): w.unmaximize_vertically()
            def place():
                w=Wnck.Window.get(xid)
                if w is not None:
                    mask=(Wnck.WindowMoveResizeMask.X|Wnck.WindowMoveResizeMask.Y|
                          Wnck.WindowMoveResizeMask.WIDTH|Wnck.WindowMoveResizeMask.HEIGHT)
                    # libwnck adds the frame extents to x/y before sending the
                    # EWMH request. Static gravity interprets those coordinates
                    # as the client origin, avoiding a second titlebar offset.
                    w.set_geometry(Wnck.WindowGravity.STATIC,mask,*target)
                    w.activate(stamp)
                return False
            GLib.timeout_add(150,place)

    app=App()
    print('Snap Assist aktif. Kapatmak icin Ctrl+C.',flush=True)
    import signal
    GLib.unix_signal_add(GLib.PRIORITY_DEFAULT,signal.SIGINT,lambda: (Gtk.main_quit(),False)[1])
    GLib.unix_signal_add(GLib.PRIORITY_DEFAULT,signal.SIGTERM,lambda: (Gtk.main_quit(),False)[1])
    Gtk.main()
    xdisplay.close()


if __name__=='__main__':
    main()
