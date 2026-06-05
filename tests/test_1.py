import subprocess as sp
import http
import requests
import socket
import pytest
import time

HOST = "127.0.0.1"
PORT = "8080"

EXECUTABLE = "./httpd"

def spawn_httpd(stdout_filename, args=[]):
    with open(stdout_filename, "w") as f:
        httpd_proc = sp.Popen([EXECUTABLE, "--pid_file", "/tmp/HTTPD.pid", "--ip", HOST, "--port", PORT, "--root_dir", "./files", "--server_name", "httpd"] 
        if args ==[] else [EXECUTABLE] + args, stdout=sp.PIPE, bufsize=0)
    time.sleep(0.2)
    return httpd_proc

def kill_httpd(proc):
    proc.kill()
    proc.wait()

def test_bad_config():
    proc = spawn_httpd("out.log", ["--lucas", "notdemennais"])
    proc.wait(1)
    try:
        assert proc.returncode == 2
    finally:
        kill_httpd(proc)

def test_index():
    proc = spawn_httpd("out.log")
    req = requests.get(f"http://{HOST}:{PORT}/index.html")
    assert req.status_code == 200
    with open("./files/index.html", "r") as f:
        try:
            assert f.read() == req.text
        finally:
            kill_httpd(proc)

def test_get_default():
    proc = spawn_httpd("out.log")
    req = requests.get(f"http://{HOST}:{PORT}/")
    assert req.status_code == 200
    with open("./files/index.html", "r") as f:
        try:
            assert f.read() == req.text
        finally:
            kill_httpd(proc)

def test_no_file():
    proc = spawn_httpd("out.log")
    try:
        req = requests.get(f"http://{HOST}:{PORT}/noindex.html")
        assert req.status_code == 404
    finally:
        kill_httpd(proc)

def test_bad_request():
    proc = spawn_httpd("out.log")
    sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    sock.connect((HOST, int(PORT)))
    
    request = f"GET /index.html FTP/1.1\r\nHost: {HOST}:{PORT}\r\nConnection:close\r\n\r\n"
    sock.sendall(request.encode())

    resp = sock.recv(1024)
    resp_decoded = resp.decode()

    try:
        assert "400 Bad Request" in resp_decoded
    finally:
        kill_httpd(proc)

def test_head_request():
    proc = spawn_httpd("out.log")
    try:
        req = requests.head(f"http://{HOST}:{PORT}/index.html")
        assert req.status_code == 200
        assert req.text == ""
        assert int(req.headers['Content-Length']) > 0
    finally:
        kill_httpd(proc)

def test_post_method():
    proc =spawn_httpd("out.log")
    try:
        req = requests.post(f"http://{HOST}:{PORT}/index.html")
        assert req.status_code == 405
    finally:
        kill_httpd(proc)

def test_delete_method():
    proc = spawn_httpd("out.log")
    try:
        req = requests.delete(f"http://{HOST}:{PORT}/index.html")
        assert req.status_code == 405
    finally:
        kill_httpd(proc)

def test_put_method():
    proc = spawn_httpd("out.log")
    try:
        req = requests.put(f"http://{HOST}:{PORT}/index.html", data="data")
        assert req.status_code == 405
    finally:
        kill_httpd(proc)

def test_wrong_http_version1():
    proc = spawn_httpd("out.log")
    sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    sock.connect((HOST, int(PORT)))
    
    request = f"GET /index.html HTTP/1.0\r\nHost: {HOST}:{PORT}\r\nConnection:close\r\n\r\n"
    sock.sendall(request.encode())

    resp = sock.recv(1024)
    resp_decoded = resp.decode()

    try:
        assert "505 HTTP Version Not Supported" in resp_decoded
    finally:
        kill_httpd(proc)

def test_wrong_http_version2():
    proc = spawn_httpd("out.log")
    sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    sock.connect((HOST, int(PORT)))
    
    request = f"GET /index.html HTTP/2.0\r\nHost: {HOST}:{PORT}\r\nConnection:close\r\n\r\n"
    sock.sendall(request.encode())

    resp = sock.recv(1024)
    resp_decoded = resp.decode()

    try:
        assert "505 HTTP Version Not Supported" in resp_decoded
    finally:
        kill_httpd(proc)

def test_bad_request2():
    proc = spawn_httpd("out.log")
    sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    sock.connect((HOST, int(PORT)))
    
    request = f"GET /index.html\r\nHost: {HOST}:{PORT}\r\nConnection:close\r\n\r\n"
    sock.sendall(request.encode())

    resp = sock.recv(1024)
    resp_decoded = resp.decode()

    try:
        assert "400 Bad Request" in resp_decoded
    finally:
        kill_httpd(proc)

def test_missing_host():
    proc = spawn_httpd("out.log")
    sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    sock.connect((HOST, int(PORT)))
    
    request = f"GET /index.html HTTP/1.1\r\nConnection:close\r\n\r\n"
    sock.sendall(request.encode())

    resp = sock.recv(1024)
    resp_decoded = resp.decode()

    try:
        assert "400" in resp_decoded
    finally:
        kill_httpd(proc)

def test_case_sensitivity():
    proc = spawn_httpd("out.log")
    sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    sock.connect((HOST, int(PORT)))
    
    request = f"GET /index.html HTTP/1.1\r\nhOsT: {HOST}:{PORT}\r\nConnection:close\r\n\r\n"
    sock.sendall(request.encode())

    resp = sock.recv(1024)
    resp_decoded = resp.decode()

    try:
        assert "200 OK" in resp_decoded
    finally:
        kill_httpd(proc)

def test_spacing_header():
    proc = spawn_httpd("out.log")
    sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    sock.connect((HOST, int(PORT)))
    
    request = f"GET /index.html HTTP/1.1\r\nHost:   {HOST}:{PORT}\r\nConnection:close\r\n\r\n"
    sock.sendall(request.encode())

    resp = sock.recv(1024)
    resp_decoded = resp.decode()

    try:
        assert "200 OK" in resp_decoded
    finally:
        kill_httpd(proc)


def test_get_file_1():
    proc = spawn_httpd("out.log")
    req = requests.get(f"http://{HOST}:{PORT}/subdir/test_file_1.html")
    assert req.status_code == 200
    with open("./files/subdir/test_file_1.html", "r") as f:
        try:
            assert f.read() == req.text
        finally:
            kill_httpd(proc)

def test_get_file_2():
    proc = spawn_httpd("out.log")
    req = requests.get(f"http://{HOST}:{PORT}/subdir/test_file_2.html")
    assert req.status_code == 200
    with open("./files/subdir/test_file_2.html", "r") as f:
        try:
            assert f.read() == req.text
        finally:
            kill_httpd(proc)


def test_get_file2():
    proc = spawn_httpd("out.log")
    req = requests.get(f"http://{HOST}:{PORT}/test.c")
    assert req.status_code == 200
    with open("./files/test.c", "r") as f:
        try:
            assert f.read() == req.text
        finally:
            kill_httpd(proc)

def test_connection_close():
    proc = spawn_httpd("out.log")
    sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    sock.connect((HOST, int(PORT)))
    
    request = f"GET /index.html HTTP/1.1\r\nHost:   {HOST}:{PORT}\r\nConnection:close\r\n\r\n"
    sock.sendall(request.encode())

    resp = sock.recv(1024)
    resp_decoded = resp.decode()

    try:
        assert "200 OK" in resp_decoded
        assert "Connection: close" in resp_decoded
    finally:
        kill_httpd(proc)








