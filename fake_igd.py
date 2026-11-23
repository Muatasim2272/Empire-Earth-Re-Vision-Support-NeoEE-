#!/usr/bin/env python3
"""fake_igd.py: a tiny UPnP Internet Gateway Device for testing Re-Vision's port opening.
Answers SSDP M-SEARCH on 239.255.255.250:1900 and serves a device description plus the
WANIPConnection SOAP actions on HTTP port 49000. Every request is printed (and written to the log)."""
import socket, struct, threading, sys, re, time
from http.server import BaseHTTPRequestHandler, HTTPServer

IP = sys.argv[1] if len(sys.argv) > 1 else '192.0.2.2'
EXT = sys.argv[2] if len(sys.argv) > 2 else '203.0.113.7'
REFUSE = len(sys.argv) > 3 and sys.argv[3] == 'refuse'
LOG = open('/tmp/claude-0/-home-claude/96ac62ed-151f-5c2e-af96-f33eb07fe46c/scratchpad/fake_igd.log', 'a', buffering=1)
def log(*a):
    s = time.strftime('%H:%M:%S ') + ' '.join(str(x) for x in a)
    print(s, flush=True); LOG.write(s + '\n')

DESC = f'''<?xml version="1.0"?>
<root xmlns="urn:schemas-upnp-org:device-1-0"><specVersion><major>1</major><minor>0</minor></specVersion>
<device><deviceType>urn:schemas-upnp-org:device:InternetGatewayDevice:1</deviceType><friendlyName>Test Router</friendlyName>
<deviceList><device><deviceType>urn:schemas-upnp-org:device:WANDevice:1</deviceType>
<serviceList><service><serviceType>urn:schemas-upnp-org:service:WANCommonInterfaceConfig:1</serviceType>
<serviceId>urn:upnp-org:serviceId:WANCommonIFC1</serviceId><controlURL>/ctl/CmnIfCfg</controlURL></service></serviceList>
<deviceList><device><deviceType>urn:schemas-upnp-org:device:WANConnectionDevice:1</deviceType>
<serviceList><service><serviceType>urn:schemas-upnp-org:service:WANIPConnection:1</serviceType>
<serviceId>urn:upnp-org:serviceId:WANIPConn1</serviceId><controlURL>/ctl/IPConn</controlURL>
<eventSubURL>/evt/IPConn</eventSubURL><SCPDURL>/WANIPCn.xml</SCPDURL></service></serviceList>
</device></deviceList></device></deviceList></device></root>'''

mappings = {}

class H(BaseHTTPRequestHandler):
    def log_message(self, *a): pass
    def do_GET(self):
        log('GET', self.path)
        b = DESC.encode()
        self.send_response(200); self.send_header('Content-Type', 'text/xml'); self.send_header('Content-Length', str(len(b))); self.end_headers()
        self.wfile.write(b)
    def do_POST(self):
        n = int(self.headers.get('Content-Length', 0)); body = self.rfile.read(n).decode('utf-8', 'replace')
        act = self.headers.get('SOAPAction', '')
        a = act.split('#')[-1].strip('"')
        f = dict(re.findall(r'<(New\w+)>([^<]*)</', body))
        log('POST', self.path, a, f)
        if a == 'AddPortMapping' and REFUSE:
            return self.fault(718, 'ConflictInMappingEntry')
        if a == 'AddPortMapping':
            mappings[(f['NewExternalPort'], f['NewProtocol'])] = f
            resp = ''
        elif a == 'DeletePortMapping':
            mappings.pop((f.get('NewExternalPort'), f.get('NewProtocol')), None); resp = ''
        elif a == 'GetExternalIPAddress':
            resp = f'<NewExternalIPAddress>{EXT}</NewExternalIPAddress>'
        else:
            return self.fault(401, 'Invalid Action')
        log('  mappings now:', sorted(mappings))
        b = (f'<?xml version="1.0"?><s:Envelope xmlns:s="http://schemas.xmlsoap.org/soap/envelope/"><s:Body>'
             f'<u:{a}Response xmlns:u="urn:schemas-upnp-org:service:WANIPConnection:1">{resp}</u:{a}Response></s:Body></s:Envelope>').encode()
        self.send_response(200); self.send_header('Content-Type', 'text/xml'); self.send_header('Content-Length', str(len(b))); self.end_headers()
        self.wfile.write(b)
    def fault(self, code, desc):
        b = (f'<?xml version="1.0"?><s:Envelope xmlns:s="http://schemas.xmlsoap.org/soap/envelope/"><s:Body><s:Fault><faultcode>s:Client</faultcode>'
             f'<faultstring>UPnPError</faultstring><detail><UPnPError xmlns="urn:schemas-upnp-org:control-1-0"><errorCode>{code}</errorCode>'
             f'<errorDescription>{desc}</errorDescription></UPnPError></detail></s:Fault></s:Body></s:Envelope>').encode()
        self.send_response(500); self.send_header('Content-Type', 'text/xml'); self.send_header('Content-Length', str(len(b))); self.end_headers()
        self.wfile.write(b)

def ssdp():
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM, socket.IPPROTO_UDP)
    s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    s.bind(('', 1900))
    for ifip in (IP, '0.0.0.0'):
        try:
            s.setsockopt(socket.IPPROTO_IP, socket.IP_ADD_MEMBERSHIP, socket.inet_aton('239.255.255.250') + socket.inet_aton(ifip))
        except OSError as e:
            log('join', ifip, e)
    while True:
        d, a = s.recvfrom(4096)
        t = d.decode('latin-1')
        if not t.startswith('M-SEARCH'): continue
        st = re.search(r'(?im)^ST:\s*(\S+)', t)
        log('M-SEARCH from', a, st.group(1) if st else '?')
        r = (f'HTTP/1.1 200 OK\r\nCACHE-CONTROL: max-age=120\r\nST: {st.group(1) if st else "upnp:rootdevice"}\r\n'
             f'USN: uuid:test::urn:schemas-upnp-org:device:InternetGatewayDevice:1\r\nEXT:\r\nSERVER: Test UPnP/1.1\r\n'
             f'LOCATION: http://{IP}:49000/rootDesc.xml\r\n\r\n')
        s.sendto(r.encode(), a)

threading.Thread(target=ssdp, daemon=True).start()
log('fake IGD on', IP, 'external', EXT, 'refuse' if REFUSE else '')
HTTPServer(('0.0.0.0', 49000), H).serve_forever()
