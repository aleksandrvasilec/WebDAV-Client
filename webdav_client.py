# webdav_client.py
import sys
import argparse
import getpass
import os
from pathlib import Path
from webdav3.client import Client
from webdav3.exceptions import WebDavException
import time

class WebDAVClient:
    def __init__(self, url, user, password, insecure=False, verbose=False):
        self.url = url.rstrip('/')
        self.user = user
        self.password = password
        self.insecure = insecure
        self.verbose = verbose
        opts = {
            'webdav_hostname': self.url,
            'webdav_login': self.user,
            'webdav_password': self.password,
            'disable_check': insecure,
        }
        self.client = Client(opts)
        self.connected = False

    def connect(self):
        try:
            # Проверяем доступ, запрашивая корень
            self.client.list('/')
            self.connected = True
            self._log(f"Connected to {self.url}", 'green')
            return True
        except Exception as e:
            self._log(f"Connection error: {e}", 'red')
            return False

    def _log(self, msg, color='reset'):
        if self.verbose:
            colors = {'green': '\033[92m', 'red': '\033[91m', 'yellow': '\033[93m', 'reset': '\033[0m'}
            print(f"{colors.get(color, '')}{msg}{colors['reset']}")

    def _progress(self, current, total, label=''):
        if total > 0:
            percent = current / total * 100
            bar = '=' * int(percent // 2) + '>'
            sys.stdout.write(f"\r{label} [{bar:<50}] {percent:.1f}%")
            sys.stdout.flush()
            if current == total:
                print()

    def cmd_ls(self, args):
        path = args[0] if args else '/'
        try:
            items = self.client.list(path)
            for item in items:
                if item.endswith('/'):
                    print(f"d {item}")
                else:
                    try:
                        info = self.client.info(item)
                        size = info.get('size', 0)
                        print(f"- {item} ({size} B)")
                    except:
                        print(f"- {item}")
        except Exception as e:
            self._log(f"ls error: {e}", 'red')

    def cmd_get(self, args):
        if len(args) < 1:
            print("Usage: get <remote> [local]")
            return
        remote = args[0]
        local = args[1] if len(args) > 1 else os.path.basename(remote)
        try:
            self.client.download_sync(remote, local, progress=self._progress, progress_label=f"Downloading {remote}")
            self._log(f"Downloaded {remote} -> {local}", 'green')
        except Exception as e:
            self._log(f"get error: {e}", 'red')

    def cmd_put(self, args):
        if len(args) < 1:
            print("Usage: put <local> [remote]")
            return
        local = args[0]
        remote = args[1] if len(args) > 1 else os.path.basename(local)
        try:
            self.client.upload_sync(local, remote, progress=self._progress, progress_label=f"Uploading {local}")
            self._log(f"Uploaded {local} -> {remote}", 'green')
        except Exception as e:
            self._log(f"put error: {e}", 'red')

    def cmd_mkdir(self, args):
        if len(args) < 1:
            print("Usage: mkdir <path>")
            return
        try:
            self.client.mkdir(args[0])
            self._log(f"Created directory {args[0]}", 'green')
        except Exception as e:
            self._log(f"mkdir error: {e}", 'red')

    def cmd_rm(self, args):
        if len(args) < 1:
            print("Usage: rm <path>")
            return
        try:
            self.client.clean(args[0])  # рекурсивно удаляет
            self._log(f"Removed {args[0]}", 'green')
        except Exception as e:
            self._log(f"rm error: {e}", 'red')

    def cmd_mv(self, args):
        if len(args) < 2:
            print("Usage: mv <old> <new>")
            return
        try:
            self.client.move(args[0], args[1])
            self._log(f"Moved {args[0]} -> {args[1]}", 'green')
        except Exception as e:
            self._log(f"mv error: {e}", 'red')

    def interactive(self):
        print("Type 'help' for commands, 'exit' to quit.")
        while True:
            try:
                cmd_line = input("webdav> ").strip()
                if not cmd_line:
                    continue
                parts = cmd_line.split()
                cmd = parts[0].lower()
                args = parts[1:]
                if cmd == 'help':
                    print("Commands: ls, get, put, mkdir, rm, mv, exit")
                elif cmd == 'ls':
                    self.cmd_ls(args)
                elif cmd == 'get':
                    self.cmd_get(args)
                elif cmd == 'put':
                    self.cmd_put(args)
                elif cmd == 'mkdir':
                    self.cmd_mkdir(args)
                elif cmd == 'rm':
                    self.cmd_rm(args)
                elif cmd == 'mv':
                    self.cmd_mv(args)
                elif cmd == 'exit':
                    break
                else:
                    self._log(f"Unknown command: {cmd}", 'yellow')
            except KeyboardInterrupt:
                print()
                continue
            except EOFError:
                break

def main():
    parser = argparse.ArgumentParser(description="WebDAV Client")
    parser.add_argument('--url', required=True, help='WebDAV base URL')
    parser.add_argument('-u', '--user', help='Username')
    parser.add_argument('-p', '--password', help='Password (will prompt if not given)')
    parser.add_argument('-c', '--command', help='Execute single command')
    parser.add_argument('-b', '--batch', help='Batch file with commands')
    parser.add_argument('-k', '--insecure', action='store_true', help='Disable SSL verification')
    parser.add_argument('-v', '--verbose', action='store_true', help='Verbose output')
    args = parser.parse_args()

    if not args.user:
        args.user = input("Username: ")
    if not args.password:
        args.password = getpass.getpass("Password: ")

    client = WebDAVClient(args.url, args.user, args.password, args.insecure, args.verbose)
    if not client.connect():
        sys.exit(1)

    if args.command:
        parts = args.command.split()
        cmd = parts[0].lower()
        args_cmd = parts[1:]
        if cmd == 'ls':
            client.cmd_ls(args_cmd)
        elif cmd == 'get':
            client.cmd_get(args_cmd)
        elif cmd == 'put':
            client.cmd_put(args_cmd)
        elif cmd == 'mkdir':
            client.cmd_mkdir(args_cmd)
        elif cmd == 'rm':
            client.cmd_rm(args_cmd)
        elif cmd == 'mv':
            client.cmd_mv(args_cmd)
        else:
            print(f"Unknown command: {cmd}")
        return

    if args.batch:
        with open(args.batch, 'r') as f:
            for line in f:
                line = line.strip()
                if not line or line.startswith('#'):
                    continue
                parts = line.split()
                cmd = parts[0].lower()
                args_cmd = parts[1:]
                if cmd == 'ls':
                    client.cmd_ls(args_cmd)
                elif cmd == 'get':
                    client.cmd_get(args_cmd)
                elif cmd == 'put':
                    client.cmd_put(args_cmd)
                elif cmd == 'mkdir':
                    client.cmd_mkdir(args_cmd)
                elif cmd == 'rm':
                    client.cmd_rm(args_cmd)
                elif cmd == 'mv':
                    client.cmd_mv(args_cmd)
                else:
                    print(f"Unknown command: {cmd}")
        return

    client.interactive()

if __name__ == '__main__':
    main()
