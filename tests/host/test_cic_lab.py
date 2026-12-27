import hashlib
import http.client
import io
import json
from pathlib import Path
import sys
import tempfile
import threading
import time
import unittest
import zipfile

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools"))
from cic_lab.lab import Lab
from cic_lab.review import review_archive
from cic_lab.server import make_handler
from http.server import ThreadingHTTPServer

class FakeBackend:
    def __init__(self): self.running = False
    def prepare(self, folder, log): log("prepared")
    def start(self): self.running = True
    def stop(self): self.running = False
    def status(self): return {"state":"running" if self.running else "stopped","boot_pct":100}
    def screen(self): return b"fake"
    def control(self, action, value): self.last = (action,value)
    def logs(self): return {"console.log":"token=secret"}
    def info(self): return {"interactive":True}

def fixture():
    binary = bytearray(52)
    binary[:7] = b"\x7fELF\x01\x01\x01"
    binary[16:20] = b"\x02\x00\x2a\x00"
    data = bytes(binary)
    manifest = {"format":1,"installable":False,"vehicle_validated":False,
                "required_sdk":{x:"0"*64 for x in ("libcicfw-ui.so.1","libcicfw-lvgl8.so.1")},
                "executables":{}}
    buf = io.BytesIO()
    with zipfile.ZipFile(buf,"w") as archive:
        for name in ("n47-sport-smoke","n47-sport-recover"):
            path = "review/"+name+".elf"
            archive.writestr(path,data)
            manifest["executables"][name]={"path":path,"sha256":hashlib.sha256(data).hexdigest()}
        archive.writestr("review/manifest.json",json.dumps(manifest))
        archive.writestr("README.txt","review only")
        archive.writestr("review/receipt.txt","synthetic")
    return buf.getvalue()

class LabTests(unittest.TestCase):
    def setUp(self):
        self.temp=tempfile.TemporaryDirectory()
        self.backend=FakeBackend()
        self.lab=Lab(self.backend,self.temp.name)
    def tearDown(self): self.temp.cleanup()
    def test_lifecycle(self):
        with self.assertRaises(ValueError): self.lab.start()
        self.lab.prepare("synthetic")
        self.lab._worker.join(3)
        self.assertEqual(self.lab.status()["state"],"ready")
        self.lab.start()
        self.assertEqual(self.lab.status()["state"],"running")
        self.lab.control("key",1)
        self.assertEqual(self.backend.last,("key",1))
        self.lab.stop()
        self.assertEqual(self.lab.status()["state"],"stopped")
    def test_review(self):
        receipt=self.lab.stage(fixture())
        self.assertFalse(receipt["execution_allowed"])
        self.assertEqual(len(Lab(FakeBackend(),self.temp.name).status()["reviews"]),1)
    def test_invalid_archive(self):
        with self.assertRaises(zipfile.BadZipFile): review_archive(b"invalid")
    def test_report(self):
        _,data=self.lab.report("token=private")
        with zipfile.ZipFile(io.BytesIO(data)) as archive:
            self.assertEqual(set(archive.namelist()),{"report.json","logs/console.log"})
            self.assertNotIn("private",json.loads(archive.read("report.json"))["description"])
            self.assertNotIn("secret",archive.read("logs/console.log").decode())
    def test_http(self):
        try: server=ThreadingHTTPServer(("127.0.0.1",0),make_handler(self.lab,"test",0))
        except PermissionError: self.skipTest("local socket unavailable")
        port=server.server_port
        server.RequestHandlerClass=make_handler(self.lab,"test",port)
        t=threading.Thread(target=server.serve_forever,daemon=True);t.start()
        conn=http.client.HTTPConnection("127.0.0.1",port,timeout=3)
        try:
            conn.request("GET","/")
            response=conn.getresponse(); self.assertEqual(response.status,200);self.assertIn(b"CIC Lab",response.read())
            conn.request("POST","/api/start",body="{}")
            response=conn.getresponse();self.assertEqual(response.status,403);response.read()
            conn.request("POST","/api/start",body="{}",headers={"Origin":f"http://127.0.0.1:{port}","X-CIC-Lab-Token":"test"})
            response=conn.getresponse();self.assertEqual(response.status,400);response.read()
        finally:
            conn.close();server.shutdown();server.server_close();t.join(3)

if __name__=="__main__": unittest.main()
