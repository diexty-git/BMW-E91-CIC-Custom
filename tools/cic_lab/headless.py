"""Private, network-free CIC execution with file-only serial and framebuffer."""
import os
from pathlib import Path
import shutil
import struct
import subprocess
import tempfile
import time
import zlib

MARKS = ("Welcome QNX6.3", "application CicHighEceUsaRoot started",
         "process CicHighEceUsaSecond started", "PApplicationWrapper::HMIApps",
         "MtpHmi::Registration complete", "PHMIWrapper::HMIReady")

def frame_bytes(path):
    try:
        with path.open("rb") as f:
            head = f.read(32)
            if len(head) != 32:
                return None
            magic, seq, w, h, busy, *_ = struct.unpack("<4s7I", head)
            if magic != b"IDFR" or not seq or (w, h) != (1280, 480) or (busy and busy != seq):
                return None
            raw = f.read(w*h*3)
            f.seek(0)
            end = f.read(32)
            if len(raw) != w*h*3 or head != end:
                return None
            return seq, w, h, raw
    except OSError:
        return None

def png(frame):
    _, w, h, raw = frame
    def chunk(tag, payload):
        return struct.pack("!I", len(payload)) + tag + payload + struct.pack("!I", zlib.crc32(tag+payload))
    rows = b"".join(b"\x00"+raw[i*w*3:(i+1)*w*3] for i in range(h))
    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack("!2I5B",w,h,8,2,0,0,0))
            + chunk(b"IDAT", zlib.compress(rows,1)) + chunk(b"IEND", b""))

class HeadlessGuest:
    def __init__(self, qemu, image, work, timeout=420):
        self.qemu, self.image, self.work = map(Path,(qemu,image,work))
        self.timeout = timeout
        self.process = None
        self.state = "stopped"
        self.error = None
        self.started = None
        self.directory = None
        self.marks = set()
        self._png = (0, None)

    def start(self):
        if self.process and self.process.poll() is None:
            raise ValueError("Virtual guest already running")
        self.directory = Path(tempfile.mkdtemp(prefix="headless-",dir=self.work))
        flash = self.directory/"flash.img"
        shutil.copyfile(self.image/"flash.img", flash)
        env = {k:v for k,v in os.environ.items() if not k.startswith("CIC_")}
        env.update(CIC_FRAME=str(self.directory/"frame.rgb"),CIC_NORESET="1")
        q = lambda p:str(p).replace(",",",,")
        cmd = [str(self.qemu),"-machine","cic","-m","384","-nodefaults","-display","none",
               "-monitor","none","-nic","none","-serial","null",
               "-serial","file:"+q(self.directory/"console.log"),
               "-serial","file:"+q(self.directory/"renderer.log"),
               "-drive","if=pflash,format=raw,file="+q(flash),
               "-device","loader,file="+q(self.image/"ifs.bin")+",addr=0x08010000,force-raw=on",
               "-device","loader,addr=0x880138e0,cpu-num=0","-no-user-config"]
        with (self.directory/"qemu.log").open("wb") as out:
            self.process = subprocess.Popen(cmd, stdin=subprocess.DEVNULL, stdout=out,
                                            stderr=subprocess.STDOUT,env=env)
        self.started=time.monotonic()
        self.marks=set()
        self.error=None
        self._png=(0,None)
        self.state="booting"

    def stop(self):
        if self.process and self.process.poll() is None:
            self.process.terminate()
            try: self.process.wait(timeout=12)
            except subprocess.TimeoutExpired:
                self.process.kill()
                self.process.wait()
        self.state="stopped"

    def logs(self):
        result={}
        if not self.directory:
            return result
        for name in ("console.log","renderer.log","qemu.log"):
            try:
                path=self.directory/name
                with path.open("rb") as f:
                    f.seek(max(0,path.stat().st_size-32768))
                    result[name]=f.read(32768).decode("utf-8","replace")
            except OSError:
                continue
        return result

    def status(self):
        seq=0
        elapsed=time.monotonic()-self.started if self.started else 0
        if self.state in ("booting","running"):
            if self.process.poll() is not None:
                self.state="error"
                self.error=f"QEMU exited ({self.process.returncode})"
            else:
                logs="\n".join(self.logs().values())
                self.marks.update(mark for mark in MARKS if mark in logs)
                frame=frame_bytes(self.directory/"frame.rgb")
                if frame:
                    seq=frame[0]
                if MARKS[-1] in self.marks and seq:
                    self.state="running"
                elif self.state=="booting" and elapsed>self.timeout:
                    self.stop()
                    self.state="error"
                    self.error="HMI did not become ready before the timeout"
        return {"state":self.state,"boot_pct":round(100*len(self.marks)/len(MARKS)),
                "frame_seq":seq,"fps":0,"uptime_s":round(elapsed,1),"error":self.error,
                "marks":sorted(self.marks)}

    def screen(self):
        if not self.directory:
            return None
        frame=frame_bytes(self.directory/"frame.rgb")
        if not frame:
            return None
        if self._png[0]!=frame[0]:
            self._png=(frame[0],png(frame))
        return self._png[1]
