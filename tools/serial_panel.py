"""Actual firmware serial controller. Requires Python 3, tkinter, pyserial."""
import queue
import threading
import time
import tkinter as tk
from tkinter import ttk, messagebox
try:
    import serial
    from serial.tools import list_ports
except ImportError:
    raise SystemExit('Install dependency: python -m pip install pyserial')

class Panel:
    def __init__(self):
        self.root=tk.Tk(); self.root.title('TIME TO GO - board serial controller')
        self.conn=None; self.rx=queue.Queue(); self.tx=queue.Queue(); self.stop=threading.Event()
        self.waiting=False; self.next_poll=0; self.lines=['']*8; self.lcd=['']*2
        top=ttk.Frame(self.root); top.pack(fill='x',padx=12,pady=8)
        self.port=ttk.Combobox(top,values=[p.device for p in list_ports.comports()],width=18);self.port.pack(side='left')
        ttk.Button(top,text='Connect 9600',command=self.connect).pack(side='left')
        self.display=tk.Label(self.root,font=('Consolas',18),bg='#c5d7ad',fg='#203a2a',width=25,height=8,anchor='nw',justify='left');self.display.pack(padx=12,pady=6)
        self.character=tk.Label(self.root,font=('Consolas',18),bg='#c5d7ad',width=25,height=2,anchor='nw',justify='left');self.character.pack(pady=6)
        keys=ttk.Frame(self.root);keys.pack()
        names=['Unused','Unused','Menu 1','Menu 2','Menu 3','ENTER','Unused','Unused','+1 min','-1 min','5 min','10 min','15 min','20 min','Type 1','Type 2','Previous','Next','Normal','Timed']
        for i,name in enumerate(names,1):ttk.Button(keys,text=f'S{i} {name}',command=lambda k=i:self.send(f'KEY {k}')).grid(row=(i-1)//4,column=(i-1)%4,sticky='ew',padx=2,pady=2)
        self.command=ttk.Entry(self.root,width=45);self.command.insert(0,'SKILL MID');self.command.pack(pady=6);self.command.bind('<Return>',lambda e:self.send(self.command.get()))
        ttk.Button(self.root,text='Send command',command=lambda:self.send(self.command.get())).pack()
        self.log=tk.Text(self.root,width=75,height=8);self.log.pack(padx=12,pady=8)
        self.root.protocol('WM_DELETE_WINDOW',self.close);self.root.after(50,self.pump)
    def send(self,s):
        if self.conn:self.tx.put(s)
    def connect(self):
        if self.conn:return
        try:self.conn=serial.Serial(self.port.get(),9600,timeout=.05,write_timeout=1)
        except Exception as e:messagebox.showerror('Serial',str(e));return
        threading.Thread(target=self.worker,daemon=True).start()
    def worker(self):
        buf=bytearray()
        try:
            while not self.stop.is_set():
                # One polling frame at a time prevents command/response backlog at 9600 baud.
                try:s=self.tx.get_nowait();self.conn.write((s+'\r\n').encode('ascii'))
                except queue.Empty:pass
                data=self.conn.read(128)
                for c in data:
                    if c==10:self.rx.put(buf.decode('ascii',errors='replace').rstrip('\r'));buf.clear()
                    elif len(buf)<4096:buf.append(c)
        except Exception as e:self.rx.put('DISCONNECTED: '+str(e))
    def pump(self):
        try:
            while True:
                s=self.rx.get_nowait()
                if len(s)>3 and s[0]=='G' and s[1].isdigit() and s[2]==':':self.lines[int(s[1])]=s[3:]
                elif len(s)>3 and s[0]=='L' and s[1] in '01' and s[2]==':':self.lcd[int(s[1])]=s[3:]
                elif s=='END':
                    self.display.config(text='\n'.join(self.lines));self.character.config(text='\n'.join(self.lcd));self.waiting=False;self.next_poll=time.monotonic()+.2
                elif s not in ('BEGIN',) and not s.startswith('STATE:'):
                    self.log.insert('end',s+'\n');self.log.see('end')
        except queue.Empty:pass
        if self.conn and not self.waiting and time.monotonic()>=self.next_poll:self.send('SCREEN');self.waiting=True
        self.root.after(50,self.pump)
    def close(self):
        self.stop.set()
        if self.conn:self.conn.close()
        self.root.destroy()
    def run(self):self.root.mainloop()
if __name__=='__main__':Panel().run()
