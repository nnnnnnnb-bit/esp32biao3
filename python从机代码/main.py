import network, socket, ujson, ubinascii, gc, os, sys, time, select

# 创建 AP（不变）
ap = network.WLAN(network.AP_IF)
ap.active(True)
ap.config(essid='ESP32_Slave', password='12345678', authmode=network.AUTH_WPA_WPA2_PSK)
print('AP IP:', ap.ifconfig()[0])

def crc16(data):
    crc = 0xFFFF
    for b in data:
        crc ^= b
        for _ in range(8):
            if crc & 1:
                crc = (crc >> 1) ^ 0xA001
            else:
                crc >>= 1
    return crc

class HostComm:
    def __init__(self, sock):
        self.sock = sock
        self.sock.setblocking(False)
        self.event_queue = []
    
    def _read_messages(self):
        """非阻塞读取所有可用的 JSON 消息"""
        while True:
            # 使用 select 检查是否有数据可读
            r, _, _ = select.select([self.sock], [], [], 0)
            if not r:
                break
            line = self.sock.readline()
            if not line:
                break
            try:
                msg = ujson.loads(line.decode())
                if msg.get('type') == 'event':
                    self.event_queue.append(msg.get('button'))
                if msg.get('type') == 'event_long':
                    self.event_queue.append(msg.get('button'))
                # 可忽略其他类型（如 file_resp 等，但正常情况下不会收到）
            except Exception:
                pass
    
    def get_event(self):
        """获取一个按钮短按事件，无事件则返回 None"""
        self._read_messages()
        if self.event_queue:
            return self.event_queue.pop(0)
        return None
    
    def get_long_event(self):
        """获取一个按钮短按事件，无事件返回None"""
        self._read_messages()
        if self.event_queue:
            return self.event_queue.pop(0)
        return None
    
    def wait_event(self, timeout_ms=0):
        """等待事件，timeout_ms=0 表示无限等待"""
        start = time.ticks_ms()
        while True:
            ev = self.get_event()
            if ev is not None:
                return ev
            if timeout_ms > 0 and time.ticks_diff(time.ticks_ms(), start) >= timeout_ms:
                return None
            time.sleep_ms(10)
    
    def _send_cmd(self, action, params):
        """发送外设请求并等待响应（阻塞）"""
        # 先处理可能堆积的事件
        self._read_messages()
        req = {"type":"periph_req", "action":action, "params":params}
        self.sock.send((ujson.dumps(req) + "\n").encode())
        # 临时阻塞等待响应
        self.sock.setblocking(True)
        resp_line = self.sock.readline()
        self.sock.setblocking(False)
        if not resp_line:
            raise Exception("No response")
        resp = ujson.loads(resp_line.decode())
        if resp.get('type') == 'periph_resp' and resp.get('status') == 'ok':
            return resp.get('result', '')
        else:
            raise Exception("Peripheral request failed")
    
    def clear_screen(self, color):
        return self._send_cmd('clearScreen', [color])
    def fill_rect(self, x, y, w, h, color):
        return self._send_cmd('fillRect', [x, y, w, h, color])
    def read_file(self, path):
        return self._send_cmd('readFile', [path])
    def print(self, text):
        return self._send_cmd('print', [text])
    def display_text(self, x, y, text, color, bgcolor):
        return self._send_cmd('displayText', [x, y, text, color, bgcolor])
    def set_hanzi_font(self, font):
        return self._send_cmd('setHanziFont', [font])
    def set_ascii_font(self, font):
        return self._send_cmd('setAsciiFont', [font])
    def draw_pixel(self, x, y, color):
        return self._send_cmd('drawPixel', [x, y, color])

    def draw_line(self, x0, y0, x1, y1, color):
        return self._send_cmd('drawLine', [x0, y0, x1, y1, color])

    def draw_circle(self, x, y, r, color):
        return self._send_cmd('drawCircle', [x, y, r, color])

    def fill_circle(self, x, y, r, color):
        return self._send_cmd('fillCircle', [x, y, r, color])

    def draw_rect(self, x, y, w, h, color):
        return self._send_cmd('drawRect', [x, y, w, h, color])

    def fill_round_rect(self, x, y, w, h, r, color):
        return self._send_cmd('fillRoundRect', [x, y, w, h, r, color])

    def set_text_size(self, size):
        return self._send_cmd('setTextSize', [size])

    def set_text_wrap(self, wrap):
        return self._send_cmd('setTextWrap', [wrap])

    def get_text_width(self, text):
        return self._send_cmd('getTextWidth', [text])

    def draw_jpg(self, path, x, y):
        return self._send_cmd('drawJpg', [path, x, y])

    def list_dir(self, path):
        return self._send_cmd('listDir', [path])

    def mkdir(self, path):
        return self._send_cmd('mkdir', [path])

    def remove_file(self, path):
        return self._send_cmd('removeFile', [path])

    def rename_file(self, old, new):
        return self._send_cmd('renameFile', [old, new])

    def file_exists(self, path):
        return self._send_cmd('fileExists', [path])

    def write_file(self, path, content):
        return self._send_cmd('writeFile', [path, content])

    def get_free_heap(self):
        return self._send_cmd('getFreeHeap', [])

    def get_cpu_freq(self):
        return self._send_cmd('getCpuFreq', [])
    def restart(self):
        return self._send_cmd('restart', [])
    def get_button(self):
        return self._send_cmd('get_button', [])
    def batch(self, commands):
        """
        commands: list of (action, params) tuples
        example: [('fillRect', [0,0,10,10,'0xF800']), ('displayText',[10,20,'Hi','0xFFFF','0x0000'])]
        """
        req = {"type":"periph_req", "action":"batch", "params": []}
        for act, params in commands:
            req["params"].append({"action":act, "params":params})
        self.sock.send((ujson.dumps(req) + "\n").encode())
        self.sock.setblocking(True)
        resp_line = self.sock.readline()
        self.sock.setblocking(False)
        if not resp_line:
            raise Exception("No response")
        resp = ujson.loads(resp_line.decode())
        if resp.get('type') == 'periph_resp' and resp.get('status') == 'ok':
            return resp.get('result')   # 返回结果列表
        else:
            raise Exception("Batch request failed")

def recv_exact(conn, length):
    data = b''
    while len(data) < length:
        chunk = conn.recv(length - len(data))
        if not chunk:
            break
        data += chunk
    return data

def handle_client(conn):
    print('Client connected')
    # 阻塞模式（默认），无需设置非阻塞

    # 握手
    line = conn.readline()
    if not line:
        conn.close()
        return
    try:
        msg = ujson.loads(line.decode())
        if msg.get('type') != 'handshake':
            raise ValueError
        conn.send((ujson.dumps({"type":"handshake_resp","data":{"status":"ok"}}) + "\n").encode())
    except:
        conn.send((ujson.dumps({"type":"error","msg":"handshake failed"}) + "\n").encode())
        conn.close()
        return

    # 接收文件（边收边写）
    file_data = {}
    current_file = None
    crc = 0xFFFF

    while True:
        line = conn.readline()
        if not line:
            if current_file:
                current_file.close()
            conn.close()
            return
        try:
            msg = ujson.loads(line.decode())
        except Exception as e:
            print("JSON parse error:", e)
            if current_file:
                current_file.close()
            conn.close()
            return
        msg_type = msg.get('type')
        if msg_type == 'file_start':
            file_data['name'] = msg['name']
            file_data['size'] = msg['size']
            file_data['chunks'] = msg['chunks']
            file_data['received'] = 0
            # 确保目录存在
            try:
                os.mkdir('/scripts')
            except:
                pass
            filepath = '/scripts/' + file_data['name']
            # 删除旧文件（如果存在）
            try:
                os.remove(filepath)
            except:
                pass
            # 打开文件准备写入
            current_file = open(filepath, 'wb')
            crc = 0xFFFF
            conn.send((ujson.dumps({"type":"file_resp","status":"ok"}) + "\n").encode())
        elif msg_type == 'file_data':
            if current_file is None:
                conn.send((ujson.dumps({"type":"error","msg":"no file started"}) + "\n").encode())
                conn.close()
                return
            chunk_b64 = msg['chunk']
            chunk = ubinascii.a2b_base64(chunk_b64)
            # 直接写入文件
            current_file.write(chunk)
            # 更新 CRC
            for b in chunk:
                crc ^= b
                for _ in range(8):
                    if crc & 1:
                        crc = (crc >> 1) ^ 0xA001
                    else:
                        crc >>= 1
            file_data['received'] += 1
            conn.send((ujson.dumps({"type":"file_resp","status":"ok"}) + "\n").encode())
            # 每接收一定数量块，回收内存并短暂延时（可选）
            if file_data['received'] % 10 == 0:
                gc.collect()
                time.sleep_ms(5)
        elif msg_type == 'file_end':
            if current_file is None:
                conn.send((ujson.dumps({"type":"error","msg":"no file started"}) + "\n").encode())
                conn.close()
                return
            expected_crc = msg['crc']
            current_file.close()
            current_file = None
            if crc == expected_crc:
                conn.send((ujson.dumps({"type":"file_resp","status":"ok","msg":"saved"}) + "\n").encode())
                break
            else:
                conn.send((ujson.dumps({"type":"file_resp","status":"error","msg":"crc mismatch"}) + "\n").encode())
                # 删除错误文件
                try:
                    os.remove(filepath)
                except:
                    pass
                conn.close()
                return
        else:
            conn.send((ujson.dumps({"type":"error","msg":"unexpected command"}) + "\n").encode())
            if current_file:
                current_file.close()
            conn.close()
            return

    # 等待运行命令（沿用阻塞方式）
    line = conn.readline()
    if not line:
        conn.close()
        return
    try:
        msg = ujson.loads(line.decode())
    except:
        conn.send((ujson.dumps({"type":"error","msg":"invalid json"}) + "\n").encode())
        conn.close()
        return
    if msg.get('type') != 'run':
        conn.send((ujson.dumps({"type":"error","msg":"expected run"}) + "\n").encode())
        conn.close()
        return
    conn.send((ujson.dumps({"type":"run_resp","status":"running"}) + "\n").encode())

    # 执行脚本
    host = HostComm(conn)
    filepath = '/scripts/' + file_data['name']
    with open(filepath, 'r') as f:
        code = f.read()
    try:
        exec(code, {'host': host})
        conn.send((ujson.dumps({"type":"done","msg":"Done."}) + "\n").encode())
    except Exception as e:
        print('错误:', e)
        conn.send((ujson.dumps({"type":"error","msg":str(e)}) + "\n").encode())
    conn.close()
    
def main():
    s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    s.bind(('0.0.0.0', 9999))
    s.listen(1)
    print('在端口9999监听')
    while True:
        conn, addr = s.accept()
        print('连接到', addr)
        handle_client(conn)
        gc.collect()

if __name__ == '__main__':
    main()