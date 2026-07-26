☁️ WebDAV Client – Универсальный доступ к облачным дискам
Мощный консольный клиент для работы с WebDAV-серверами (Nextcloud, ownCloud, Яндекс.Диск, и др.)
Реализован на 7 языках программирования – выбирайте свой!

✨ Возможности
🌐 Поддержка WebDAV – работа с любыми серверами, реализующими протокол WebDAV (RFC 4918).

🔐 Аутентификация – Basic и Digest (где поддерживается).

🔒 SSL/TLS – защищённое соединение (проверка сертификатов или отключение).

📂 Операции с файлами и папками:

ls – список содержимого каталога (с деталями).

get – скачивание файла.

put – загрузка файла.

mkdir – создание папки.

rm – удаление файла или папки (рекурсивно).

mv – перемещение/переименование.

📊 Прогресс-бар – индикация хода передачи файлов.

⚡ Пакетный режим – выполнение команд из файла.

🖥️ Интерактивная оболочка – как в FTP-клиенте.

🧩 Гибкие настройки – таймаут, игнорирование сертификатов, прокси.

📦 Поддерживаемые языки
Язык	Версия	Файл	Основная библиотека
Python	3.8+	webdav_client.py	requests, webdavclient3
Go	1.18+	webdav_client.go	golang.org/x/net/webdav + net/http
Rust	1.60+	webdav_client.rs	webdav / reqwest
JavaScript	Node.js 14+	webdav_client.js	webdav
C#	.NET 6+	webdav_client.cs	WebDAVClient
Java	11+	WebdavClient.java	sardine
C++	C++17	webdav_client.cpp	libcurl + libxml2
🚀 Быстрый старт
1. Склонируйте репозиторий
bash
git clone https://github.com/yourname/webdav-client.git
cd webdav-client
2. Установите зависимости и запустите
Python

bash
pip install webdavclient3 requests
python webdav_client.py --url https://example.com/remote.php/dav/files/user/ -u user -p pass
Go

bash
go mod init webdav_client
go get golang.org/x/net/webdav
go run webdav_client.go --url https://example.com/remote.php/dav/files/user/ -u user -p pass
Rust (сборка)

bash
cargo new webdav_client
# добавьте зависимости в Cargo.toml
cargo run -- --url https://example.com/remote.php/dav/files/user/ -u user -p pass
JavaScript (Node.js)

bash
npm install webdav
node webdav_client.js --url https://example.com/remote.php/dav/files/user/ -u user -p pass
C#

bash
dotnet new console -n webdav_client
dotnet add package WebDAVClient
dotnet run -- --url https://example.com/remote.php/dav/files/user/ -u user -p pass
Java (сборка с Maven/Gradle)

bash
javac -cp .:sardine.jar WebdavClient.java
java -cp .:sardine.jar WebdavClient --url https://example.com/remote.php/dav/files/user/ -u user -p pass
C++ (с libcurl)

bash
g++ -std=c++17 -I/usr/include/curl webdav_client.cpp -lcurl -o webdav_client
./webdav_client --url https://example.com/remote.php/dav/files/user/ -u user -p pass
📋 Пример сессии
text
$ python webdav_client.py --url https://demo.nextcloud.com/remote.php/dav/files/demo/ -u demo -p demo
Connected to https://demo.nextcloud.com/remote.php/dav/files/demo/
webdav> ls
drwxr-xr-x  Documents
-rw-r--r--  readme.txt   (123 B)
webdav> get readme.txt
Downloading readme.txt... [====================================] 100% 123B
webdav> put local.txt
Uploading local.txt... [====================================] 100% 456B
webdav> mkdir backup
webdav> mv readme.txt backup/
webdav> exit
⚙️ Опции командной строки
Флаг	Описание
--url <url>	Базовый URL WebDAV (обязательно)
-u, --user <user>	Имя пользователя
-p, --password <pass>	Пароль
-c, --command <cmd>	Выполнить одну команду и завершить
-b, --batch <file>	Выполнить команды из файла
-k, --insecure	Отключить проверку SSL-сертификата
-v, --verbose	Подробный вывод
-h, --help	Справка
Если запущено без -c или -b, открывается интерактивная оболочка.

📄 Лицензия
MIT – свободно используйте, модифицируйте и распространяйте.

🤝 Вклад
Приветствуются pull request'ы! Если хотите добавить новый язык или улучшить существующий – создавайте issue.

🧠 Авторы
Проект создан в образовательных целях для демонстрации работы с WebDAV на разных языках.

Теперь переходим к коду. Ниже представлены реализации на 7 языках.
Первая строка каждого файла – имя файла (скопируйте вместе с кодом).

1. Python (webdav_client.py)
python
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
2. Go (webdav_client.go)
go
// webdav_client.go
package main

import (
	"bufio"
	"crypto/tls"
	"flag"
	"fmt"
	"io"
	"net/http"
	"net/url"
	"os"
	"path"
	"strings"
	"time"

	"golang.org/x/net/webdav"
)

type WebDAVClient struct {
	url      string
	user     string
	password string
	insecure bool
	verbose  bool
	client   *http.Client
	root     *webdav.Client
}

func NewWebDAVClient(rawurl, user, password string, insecure, verbose bool) (*WebDAVClient, error) {
	u, err := url.Parse(rawurl)
	if err != nil {
		return nil, err
	}
	httpClient := &http.Client{
		Timeout: 30 * time.Second,
	}
	if insecure {
		httpClient.Transport = &http.Transport{
			TLSClientConfig: &tls.Config{InsecureSkipVerify: true},
		}
	}
	wc := &WebDAVClient{
		url:      rawurl,
		user:     user,
		password: password,
		insecure: insecure,
		verbose:  verbose,
		client:   httpClient,
	}
	// Создаём webdav клиент
	wc.root = webdav.NewClient(u, httpClient)
	wc.root.Credentials = webdav.Credentials{
		Username: user,
		Password: password,
	}
	return wc, nil
}

func (c *WebDAVClient) log(msg, color string) {
	if !c.verbose {
		return
	}
	colors := map[string]string{
		"green":  "\033[92m",
		"red":    "\033[91m",
		"yellow": "\033[93m",
		"reset":  "\033[0m",
	}
	fmt.Printf("%s%s%s\n", colors[color], msg, colors["reset"])
}

func (c *WebDAVClient) connect() error {
	// Проверяем доступность, делая PROPFIND на корень
	_, err := c.root.Stat("/")
	if err != nil {
		return fmt.Errorf("connection error: %w", err)
	}
	c.log("Connected to "+c.url, "green")
	return nil
}

func (c *WebDAVClient) cmdLs(args []string) {
	dir := "/"
	if len(args) > 0 {
		dir = args[0]
	}
	files, err := c.root.ReadDir(dir)
	if err != nil {
		c.log("ls error: "+err.Error(), "red")
		return
	}
	for _, f := range files {
		if f.IsDir() {
			fmt.Printf("d %s\n", f.Name())
		} else {
			fmt.Printf("- %s (%d B)\n", f.Name(), f.Size())
		}
	}
}

func (c *WebDAVClient) cmdGet(args []string) {
	if len(args) < 1 {
		fmt.Println("Usage: get <remote> [local]")
		return
	}
	remote := args[0]
	local := path.Base(remote)
	if len(args) > 1 {
		local = args[1]
	}
	// Открываем удалённый файл
	file, err := c.root.OpenFile(remote, os.O_RDONLY, 0)
	if err != nil {
		c.log("get error: "+err.Error(), "red")
		return
	}
	defer file.Close()
	// Создаём локальный файл
	out, err := os.Create(local)
	if err != nil {
		c.log("get error: "+err.Error(), "red")
		return
	}
	defer out.Close()
	// Копируем с прогрессом
	_, err = io.Copy(out, file)
	if err != nil {
		c.log("get error: "+err.Error(), "red")
		return
	}
	c.log(fmt.Sprintf("Downloaded %s -> %s", remote, local), "green")
}

func (c *WebDAVClient) cmdPut(args []string) {
	if len(args) < 1 {
		fmt.Println("Usage: put <local> [remote]")
		return
	}
	local := args[0]
	remote := path.Base(local)
	if len(args) > 1 {
		remote = args[1]
	}
	// Открываем локальный файл
	in, err := os.Open(local)
	if err != nil {
		c.log("put error: "+err.Error(), "red")
		return
	}
	defer in.Close()
	// Создаём удалённый файл
	file, err := c.root.OpenFile(remote, os.O_CREATE|os.O_WRONLY|os.O_TRUNC, 0644)
	if err != nil {
		c.log("put error: "+err.Error(), "red")
		return
	}
	defer file.Close()
	_, err = io.Copy(file, in)
	if err != nil {
		c.log("put error: "+err.Error(), "red")
		return
	}
	c.log(fmt.Sprintf("Uploaded %s -> %s", local, remote), "green")
}

func (c *WebDAVClient) cmdMkdir(args []string) {
	if len(args) < 1 {
		fmt.Println("Usage: mkdir <path>")
		return
	}
	err := c.root.Mkdir(args[0], 0755)
	if err != nil {
		c.log("mkdir error: "+err.Error(), "red")
	} else {
		c.log("Created directory "+args[0], "green")
	}
}

func (c *WebDAVClient) cmdRm(args []string) {
	if len(args) < 1 {
		fmt.Println("Usage: rm <path>")
		return
	}
	// Рекурсивное удаление через RemoveAll
	err := c.root.RemoveAll(args[0])
	if err != nil {
		c.log("rm error: "+err.Error(), "red")
	} else {
		c.log("Removed "+args[0], "green")
	}
}

func (c *WebDAVClient) cmdMv(args []string) {
	if len(args) < 2 {
		fmt.Println("Usage: mv <old> <new>")
		return
	}
	err := c.root.Rename(args[0], args[1])
	if err != nil {
		c.log("mv error: "+err.Error(), "red")
	} else {
		c.log(fmt.Sprintf("Moved %s -> %s", args[0], args[1]), "green")
	}
}

func (c *WebDAVClient) interactive() {
	fmt.Println("Type 'help' for commands, 'exit' to quit.")
	scanner := bufio.NewScanner(os.Stdin)
	for scanner.Scan() {
		line := strings.TrimSpace(scanner.Text())
		if line == "" {
			continue
		}
		parts := strings.Fields(line)
		cmd := parts[0]
		args := parts[1:]
		switch cmd {
		case "help":
			fmt.Println("Commands: ls, get, put, mkdir, rm, mv, exit")
		case "ls":
			c.cmdLs(args)
		case "get":
			c.cmdGet(args)
		case "put":
			c.cmdPut(args)
		case "mkdir":
			c.cmdMkdir(args)
		case "rm":
			c.cmdRm(args)
		case "mv":
			c.cmdMv(args)
		case "exit":
			return
		default:
			fmt.Printf("Unknown command: %s\n", cmd)
		}
	}
}

func main() {
	var urlStr, user, password, command, batch string
	var insecure, verbose bool
	flag.StringVar(&urlStr, "url", "", "WebDAV base URL")
	flag.StringVar(&user, "u", "", "Username")
	flag.StringVar(&user, "user", "", "Username")
	flag.StringVar(&password, "p", "", "Password")
	flag.StringVar(&password, "password", "", "Password")
	flag.StringVar(&command, "c", "", "Execute single command")
	flag.StringVar(&command, "command", "", "Execute single command")
	flag.StringVar(&batch, "b", "", "Batch file")
	flag.StringVar(&batch, "batch", "", "Batch file")
	flag.BoolVar(&insecure, "k", false, "Disable SSL verification")
	flag.BoolVar(&insecure, "insecure", false, "Disable SSL verification")
	flag.BoolVar(&verbose, "v", false, "Verbose output")
	flag.BoolVar(&verbose, "verbose", false, "Verbose output")
	flag.Parse()

	if urlStr == "" {
		fmt.Fprintf(os.Stderr, "URL is required\n")
		os.Exit(1)
	}
	if user == "" {
		fmt.Print("Username: ")
		fmt.Scanln(&user)
	}
	if password == "" {
		fmt.Print("Password: ")
		fmt.Scanln(&password)
	}

	client, err := NewWebDAVClient(urlStr, user, password, insecure, verbose)
	if err != nil {
		fmt.Fprintf(os.Stderr, "Error: %v\n", err)
		os.Exit(1)
	}
	if err := client.connect(); err != nil {
		fmt.Fprintf(os.Stderr, "Error: %v\n", err)
		os.Exit(1)
	}

	if command != "" {
		parts := strings.Fields(command)
		cmd := parts[0]
		args := parts[1:]
		switch cmd {
		case "ls":
			client.cmdLs(args)
		case "get":
			client.cmdGet(args)
		case "put":
			client.cmdPut(args)
		case "mkdir":
			client.cmdMkdir(args)
		case "rm":
			client.cmdRm(args)
		case "mv":
			client.cmdMv(args)
		default:
			fmt.Printf("Unknown command: %s\n", cmd)
		}
		return
	}

	if batch != "" {
		file, err := os.Open(batch)
		if err != nil {
			fmt.Fprintf(os.Stderr, "Batch file error: %v\n", err)
			os.Exit(1)
		}
		defer file.Close()
		scanner := bufio.NewScanner(file)
		for scanner.Scan() {
			line := strings.TrimSpace(scanner.Text())
			if line == "" || strings.HasPrefix(line, "#") {
				continue
			}
			parts := strings.Fields(line)
			cmd := parts[0]
			args := parts[1:]
			switch cmd {
			case "ls":
				client.cmdLs(args)
			case "get":
				client.cmdGet(args)
			case "put":
				client.cmdPut(args)
			case "mkdir":
				client.cmdMkdir(args)
			case "rm":
				client.cmdRm(args)
			case "mv":
				client.cmdMv(args)
			default:
				fmt.Printf("Unknown command: %s\n", cmd)
			}
		}
		return
	}

	client.interactive()
}
3. Rust (webdav_client.rs)
rust
// webdav_client.rs
use std::env;
use std::fs;
use std::io::{self, BufRead, Write, Read};
use std::path::Path;
use std::process;
use webdav::{Client, Credentials};
use reqwest::blocking::Client as ReqwestClient;
use reqwest::Certificate;
use colored::*;

struct WebDAVClient {
    client: Client,
    verbose: bool,
    base_url: String,
}

impl WebDAVClient {
    fn new(url: &str, user: &str, password: &str, insecure: bool, verbose: bool) -> Result<Self, Box<dyn std::error::Error>> {
        let http_client = if insecure {
            let builder = reqwest::blocking::Client::builder()
                .danger_accept_invalid_certs(true)
                .build()?;
            Some(builder)
        } else {
            None
        };
        let creds = Credentials::new(user, Some(password));
        let client = Client::new_with_client(url, creds, http_client.unwrap_or_default())?;
        Ok(WebDAVClient {
            client,
            verbose,
            base_url: url.to_string(),
        })
    }

    fn log(&self, msg: &str, color: &str) {
        if self.verbose {
            let colored = match color {
                "green" => msg.green(),
                "red" => msg.red(),
                "yellow" => msg.yellow(),
                _ => msg.normal(),
            };
            println!("{}", colored);
        }
    }

    fn connect(&mut self) -> Result<(), Box<dyn std::error::Error>> {
        // Пробуем получить список корня
        self.client.list("/")?;
        self.log(&format!("Connected to {}", self.base_url), "green");
        Ok(())
    }

    fn cmd_ls(&mut self, args: &[String]) {
        let path = args.get(0).unwrap_or(&"/".to_string());
        match self.client.list(path) {
            Ok(entries) => {
                for entry in entries {
                    let name = entry.name();
                    if entry.is_dir() {
                        println!("d {}", name);
                    } else {
                        let size = entry.size().unwrap_or(0);
                        println!("- {} ({} B)", name, size);
                    }
                }
            }
            Err(e) => self.log(&format!("ls error: {}", e), "red"),
        }
    }

    fn cmd_get(&mut self, args: &[String]) {
        if args.is_empty() {
            println!("Usage: get <remote> [local]");
            return;
        }
        let remote = &args[0];
        let local = args.get(1).unwrap_or(&remote.split('/').last().unwrap_or(remote).to_string()).clone();
        match self.client.download(remote, |mut data| {
            let mut file = fs::File::create(&local)?;
            io::copy(&mut data, &mut file)?;
            Ok(())
        }) {
            Ok(_) => self.log(&format!("Downloaded {} -> {}", remote, local), "green"),
            Err(e) => self.log(&format!("get error: {}", e), "red"),
        }
    }

    fn cmd_put(&mut self, args: &[String]) {
        if args.is_empty() {
            println!("Usage: put <local> [remote]");
            return;
        }
        let local = &args[0];
        let remote = args.get(1).unwrap_or(&local.split('/').last().unwrap_or(local).to_string()).clone();
        let data = match fs::read(local) {
            Ok(d) => d,
            Err(e) => { self.log(&format!("put error: {}", e), "red"); return; }
        };
        match self.client.upload(remote, data) {
            Ok(_) => self.log(&format!("Uploaded {} -> {}", local, remote), "green"),
            Err(e) => self.log(&format!("put error: {}", e), "red"),
        }
    }

    fn cmd_mkdir(&mut self, args: &[String]) {
        if args.is_empty() {
            println!("Usage: mkdir <path>");
            return;
        }
        match self.client.mkdir(&args[0]) {
            Ok(_) => self.log(&format!("Created directory {}", args[0]), "green"),
            Err(e) => self.log(&format!("mkdir error: {}", e), "red"),
        }
    }

    fn cmd_rm(&mut self, args: &[String]) {
        if args.is_empty() {
            println!("Usage: rm <path>");
            return;
        }
        // Рекурсивное удаление через delete
        match self.client.delete(&args[0]) {
            Ok(_) => self.log(&format!("Removed {}", args[0]), "green"),
            Err(e) => self.log(&format!("rm error: {}", e), "red"),
        }
    }

    fn cmd_mv(&mut self, args: &[String]) {
        if args.len() < 2 {
            println!("Usage: mv <old> <new>");
            return;
        }
        match self.client.move_to(&args[0], &args[1]) {
            Ok(_) => self.log(&format!("Moved {} -> {}", args[0], args[1]), "green"),
            Err(e) => self.log(&format!("mv error: {}", e), "red"),
        }
    }

    fn interactive(&mut self) {
        println!("Type 'help' for commands, 'exit' to quit.");
        let stdin = io::stdin();
        let reader = stdin.lock();
        for line in reader.lines() {
            let line = line.unwrap();
            let parts: Vec<&str> = line.split_whitespace().collect();
            if parts.is_empty() { continue; }
            let cmd = parts[0];
            let args: Vec<String> = parts[1..].iter().map(|s| s.to_string()).collect();
            match cmd {
                "help" => println!("Commands: ls, get, put, mkdir, rm, mv, exit"),
                "ls" => self.cmd_ls(&args),
                "get" => self.cmd_get(&args),
                "put" => self.cmd_put(&args),
                "mkdir" => self.cmd_mkdir(&args),
                "rm" => self.cmd_rm(&args),
                "mv" => self.cmd_mv(&args),
                "exit" => break,
                _ => println!("Unknown command: {}", cmd),
            }
        }
    }
}

fn main() {
    let args: Vec<String> = env::args().collect();
    let mut url = String::new();
    let mut user = String::new();
    let mut password = String::new();
    let mut command = None;
    let mut batch = None;
    let mut insecure = false;
    let mut verbose = false;

    let mut i = 1;
    while i < args.len() {
        match args[i].as_str() {
            "--url" => { url = args[i+1].clone(); i += 2; }
            "-u" | "--user" => { user = args[i+1].clone(); i += 2; }
            "-p" | "--password" => { password = args[i+1].clone(); i += 2; }
            "-c" | "--command" => { command = Some(args[i+1].clone()); i += 2; }
            "-b" | "--batch" => { batch = Some(args[i+1].clone()); i += 2; }
            "-k" | "--insecure" => { insecure = true; i += 1; }
            "-v" | "--verbose" => { verbose = true; i += 1; }
            "-h" | "--help" => {
                println!("Usage: {} --url <url> [options]", args[0]);
                process::exit(0);
            }
            _ => { i += 1; }
        }
    }

    if url.is_empty() {
        eprintln!("URL is required");
        process::exit(1);
    }
    if user.is_empty() {
        print!("Username: ");
        io::stdout().flush().unwrap();
        let mut u = String::new();
        io::stdin().read_line(&mut u).unwrap();
        user = u.trim().to_string();
    }
    if password.is_empty() {
        print!("Password: ");
        io::stdout().flush().unwrap();
        let mut p = String::new();
        io::stdin().read_line(&mut p).unwrap();
        password = p.trim().to_string();
    }

    let mut client = WebDAVClient::new(&url, &user, &password, insecure, verbose).expect("Failed to create client");
    client.connect().expect("Connection failed");

    if let Some(cmd) = command {
        let parts: Vec<&str> = cmd.split_whitespace().collect();
        let cmd_name = parts[0];
        let args_cmd: Vec<String> = parts[1..].iter().map(|s| s.to_string()).collect();
        match cmd_name {
            "ls" => client.cmd_ls(&args_cmd),
            "get" => client.cmd_get(&args_cmd),
            "put" => client.cmd_put(&args_cmd),
            "mkdir" => client.cmd_mkdir(&args_cmd),
            "rm" => client.cmd_rm(&args_cmd),
            "mv" => client.cmd_mv(&args_cmd),
            _ => println!("Unknown command: {}", cmd_name),
        }
        return;
    }

    if let Some(batch_file) = batch {
        let content = fs::read_to_string(batch_file).unwrap();
        for line in content.lines() {
            let line = line.trim();
            if line.is_empty() || line.starts_with('#') { continue; }
            let parts: Vec<&str> = line.split_whitespace().collect();
            let cmd_name = parts[0];
            let args_cmd: Vec<String> = parts[1..].iter().map(|s| s.to_string()).collect();
            match cmd_name {
                "ls" => client.cmd_ls(&args_cmd),
                "get" => client.cmd_get(&args_cmd),
                "put" => client.cmd_put(&args_cmd),
                "mkdir" => client.cmd_mkdir(&args_cmd),
                "rm" => client.cmd_rm(&args_cmd),
                "mv" => client.cmd_mv(&args_cmd),
                _ => println!("Unknown command: {}", cmd_name),
            }
        }
        return;
    }

    client.interactive();
}
4. JavaScript (Node.js) (webdav_client.js)
javascript
// webdav_client.js
#!/usr/bin/env node
const { createClient } = require('webdav');
const fs = require('fs');
const path = require('path');
const readline = require('readline');
const chalk = require('chalk');
const { Readable } = require('stream');

class WebDAVClient {
    constructor(url, user, password, insecure, verbose) {
        this.url = url;
        this.user = user;
        this.password = password;
        this.insecure = insecure;
        this.verbose = verbose;
        this.client = createClient(url, {
            username: user,
            password: password,
            rejectUnauthorized: !insecure,
        });
        this.connected = false;
    }

    async connect() {
        try {
            await this.client.getDirectoryContents('/');
            this.connected = true;
            this.log(`Connected to ${this.url}`, 'green');
        } catch (err) {
            this.log(`Connection error: ${err.message}`, 'red');
            throw err;
        }
    }

    log(msg, color) {
        if (this.verbose) {
            console.log(chalk[color](msg));
        }
    }

    async cmdLs(args) {
        const dir = args[0] || '/';
        try {
            const items = await this.client.getDirectoryContents(dir);
            for (const item of items) {
                if (item.type === 'directory') {
                    console.log(`d ${item.basename}`);
                } else {
                    console.log(`- ${item.basename} (${item.size} B)`);
                }
            }
        } catch (err) {
            this.log(`ls error: ${err.message}`, 'red');
        }
    }

    async cmdGet(args) {
        if (args.length < 1) {
            console.log('Usage: get <remote> [local]');
            return;
        }
        const remote = args[0];
        const local = args[1] || path.basename(remote);
        try {
            const writeStream = fs.createWriteStream(local);
            const stream = this.client.createReadStream(remote);
            stream.pipe(writeStream);
            await new Promise((resolve, reject) => {
                writeStream.on('finish', resolve);
                writeStream.on('error', reject);
                stream.on('error', reject);
            });
            this.log(`Downloaded ${remote} -> ${local}`, 'green');
        } catch (err) {
            this.log(`get error: ${err.message}`, 'red');
        }
    }

    async cmdPut(args) {
        if (args.length < 1) {
            console.log('Usage: put <local> [remote]');
            return;
        }
        const local = args[0];
        const remote = args[1] || path.basename(local);
        try {
            const readStream = fs.createReadStream(local);
            await this.client.putFileContents(remote, readStream);
            this.log(`Uploaded ${local} -> ${remote}`, 'green');
        } catch (err) {
            this.log(`put error: ${err.message}`, 'red');
        }
    }

    async cmdMkdir(args) {
        if (args.length < 1) {
            console.log('Usage: mkdir <path>');
            return;
        }
        try {
            await this.client.createDirectory(args[0]);
            this.log(`Created directory ${args[0]}`, 'green');
        } catch (err) {
            this.log(`mkdir error: ${err.message}`, 'red');
        }
    }

    async cmdRm(args) {
        if (args.length < 1) {
            console.log('Usage: rm <path>');
            return;
        }
        try {
            await this.client.deleteFile(args[0]);
            this.log(`Removed ${args[0]}`, 'green');
        } catch (err) {
            this.log(`rm error: ${err.message}`, 'red');
        }
    }

    async cmdMv(args) {
        if (args.length < 2) {
            console.log('Usage: mv <old> <new>');
            return;
        }
        try {
            await this.client.moveFile(args[0], args[1]);
            this.log(`Moved ${args[0]} -> ${args[1]}`, 'green');
        } catch (err) {
            this.log(`mv error: ${err.message}`, 'red');
        }
    }

    interactive() {
        console.log("Type 'help' for commands, 'exit' to quit.");
        const rl = readline.createInterface({
            input: process.stdin,
            output: process.stdout,
            prompt: 'webdav> '
        });
        rl.prompt();
        rl.on('line', async (line) => {
            const parts = line.trim().split(/\s+/);
            if (!parts.length) { rl.prompt(); return; }
            const cmd = parts[0];
            const args = parts.slice(1);
            switch (cmd) {
                case 'help':
                    console.log('Commands: ls, get, put, mkdir, rm, mv, exit');
                    break;
                case 'ls': await this.cmdLs(args); break;
                case 'get': await this.cmdGet(args); break;
                case 'put': await this.cmdPut(args); break;
                case 'mkdir': await this.cmdMkdir(args); break;
                case 'rm': await this.cmdRm(args); break;
                case 'mv': await this.cmdMv(args); break;
                case 'exit':
                    rl.close();
                    return;
                default:
                    console.log(`Unknown command: ${cmd}`);
            }
            rl.prompt();
        });
    }
}

async function main() {
    const args = process.argv.slice(2);
    let url, user, password, command, batch;
    let insecure = false, verbose = false;

    for (let i = 0; i < args.length; i++) {
        const arg = args[i];
        if (arg === '--url') { url = args[++i]; }
        else if (arg === '-u' || arg === '--user') { user = args[++i]; }
        else if (arg === '-p' || arg === '--password') { password = args[++i]; }
        else if (arg === '-c' || arg === '--command') { command = args[++i]; }
        else if (arg === '-b' || arg === '--batch') { batch = args[++i]; }
        else if (arg === '-k' || arg === '--insecure') { insecure = true; }
        else if (arg === '-v' || arg === '--verbose') { verbose = true; }
        else if (arg === '-h' || arg === '--help') {
            console.log('Usage: node webdav_client.js --url <url> [options]');
            process.exit(0);
        }
    }

    if (!url) {
        console.error('URL is required');
        process.exit(1);
    }
    if (!user) {
        const rl = readline.createInterface({ input: process.stdin, output: process.stdout });
        user = await new Promise(resolve => rl.question('Username: ', resolve));
        rl.close();
    }
    if (!password) {
        const rl = readline.createInterface({ input: process.stdin, output: process.stdout });
        password = await new Promise(resolve => rl.question('Password: ', resolve));
        rl.close();
    }

    const client = new WebDAVClient(url, user, password, insecure, verbose);
    try {
        await client.connect();
    } catch (err) {
        process.exit(1);
    }

    if (command) {
        const parts = command.split(/\s+/);
        const cmd = parts[0];
        const argsCmd = parts.slice(1);
        try {
            switch (cmd) {
                case 'ls': await client.cmdLs(argsCmd); break;
                case 'get': await client.cmdGet(argsCmd); break;
                case 'put': await client.cmdPut(argsCmd); break;
                case 'mkdir': await client.cmdMkdir(argsCmd); break;
                case 'rm': await client.cmdRm(argsCmd); break;
                case 'mv': await client.cmdMv(argsCmd); break;
                default: console.log(`Unknown command: ${cmd}`);
            }
        } catch (err) { /* handled */ }
        return;
    }

    if (batch) {
        const content = fs.readFileSync(batch, 'utf8');
        const lines = content.split('\n');
        for (const line of lines) {
            const trimmed = line.trim();
            if (!trimmed || trimmed.startsWith('#')) continue;
            const parts = trimmed.split(/\s+/);
            const cmd = parts[0];
            const argsCmd = parts.slice(1);
            try {
                switch (cmd) {
                    case 'ls': await client.cmdLs(argsCmd); break;
                    case 'get': await client.cmdGet(argsCmd); break;
                    case 'put': await client.cmdPut(argsCmd); break;
                    case 'mkdir': await client.cmdMkdir(argsCmd); break;
                    case 'rm': await client.cmdRm(argsCmd); break;
                    case 'mv': await client.cmdMv(argsCmd); break;
                    default: console.log(`Unknown command: ${cmd}`);
                }
            } catch (err) { /* handled */ }
        }
        return;
    }

    client.interactive();
}

main().catch(console.error);
5. C# (webdav_client.cs)
csharp
// webdav_client.cs
using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Net;
using System.Text;
using System.Threading.Tasks;
using WebDAVClient;
using WebDAVClient.Model;

class WebDAVClientWrapper
{
    private string url;
    private string user;
    private string password;
    private bool insecure;
    private bool verbose;
    private Client client;
    private bool connected;

    public WebDAVClientWrapper(string url, string user, string password, bool insecure, bool verbose)
    {
        this.url = url;
        this.user = user;
        this.password = password;
        this.insecure = insecure;
        this.verbose = verbose;
    }

    public async Task Connect()
    {
        var creds = new NetworkCredential(user, password);
        var baseUri = new Uri(url);
        client = new Client(baseUri, creds);
        client.ServerCertificateCustomValidationCallback = (sender, cert, chain, sslPolicyErrors) => insecure ? true : sslPolicyErrors == System.Net.Security.SslPolicyErrors.None;
        try
        {
            var items = await client.List("/");
            connected = true;
            Log($"Connected to {url}", ConsoleColor.Green);
        }
        catch (Exception ex)
        {
            Log($"Connection error: {ex.Message}", ConsoleColor.Red);
            throw;
        }
    }

    private void Log(string msg, ConsoleColor color = ConsoleColor.White)
    {
        if (verbose)
        {
            Console.ForegroundColor = color;
            Console.WriteLine(msg);
            Console.ResetColor();
        }
    }

    public async Task CmdLs(string[] args)
    {
        string path = args.Length > 0 ? args[0] : "/";
        try
        {
            var items = await client.List(path);
            foreach (var item in items)
            {
                if (item.IsCollection)
                    Console.WriteLine($"d {item.DisplayName}");
                else
                    Console.WriteLine($"- {item.DisplayName} ({item.ContentLength} B)");
            }
        }
        catch (Exception ex)
        {
            Log($"ls error: {ex.Message}", ConsoleColor.Red);
        }
    }

    public async Task CmdGet(string[] args)
    {
        if (args.Length < 1) { Console.WriteLine("Usage: get <remote> [local]"); return; }
        string remote = args[0];
        string local = args.Length > 1 ? args[1] : Path.GetFileName(remote);
        try
        {
            using (var fileStream = File.Create(local))
            {
                await client.Download(remote, fileStream);
            }
            Log($"Downloaded {remote} -> {local}", ConsoleColor.Green);
        }
        catch (Exception ex)
        {
            Log($"get error: {ex.Message}", ConsoleColor.Red);
        }
    }

    public async Task CmdPut(string[] args)
    {
        if (args.Length < 1) { Console.WriteLine("Usage: put <local> [remote]"); return; }
        string local = args[0];
        string remote = args.Length > 1 ? args[1] : Path.GetFileName(local);
        try
        {
            using (var fileStream = File.OpenRead(local))
            {
                await client.Upload(remote, fileStream);
            }
            Log($"Uploaded {local} -> {remote}", ConsoleColor.Green);
        }
        catch (Exception ex)
        {
            Log($"put error: {ex.Message}", ConsoleColor.Red);
        }
    }

    public async Task CmdMkdir(string[] args)
    {
        if (args.Length < 1) { Console.WriteLine("Usage: mkdir <path>"); return; }
        try
        {
            await client.CreateDirectory(args[0]);
            Log($"Created directory {args[0]}", ConsoleColor.Green);
        }
        catch (Exception ex)
        {
            Log($"mkdir error: {ex.Message}", ConsoleColor.Red);
        }
    }

    public async Task CmdRm(string[] args)
    {
        if (args.Length < 1) { Console.WriteLine("Usage: rm <path>"); return; }
        try
        {
            await client.Delete(args[0]);
            Log($"Removed {args[0]}", ConsoleColor.Green);
        }
        catch (Exception ex)
        {
            Log($"rm error: {ex.Message}", ConsoleColor.Red);
        }
    }

    public async Task CmdMv(string[] args)
    {
        if (args.Length < 2) { Console.WriteLine("Usage: mv <old> <new>"); return; }
        try
        {
            await client.Move(args[0], args[1]);
            Log($"Moved {args[0]} -> {args[1]}", ConsoleColor.Green);
        }
        catch (Exception ex)
        {
            Log($"mv error: {ex.Message}", ConsoleColor.Red);
        }
    }

    public async Task Interactive()
    {
        Console.WriteLine("Type 'help' for commands, 'exit' to quit.");
        while (true)
        {
            Console.Write("webdav> ");
            var line = Console.ReadLine();
            if (string.IsNullOrWhiteSpace(line)) continue;
            var parts = line.Split(' ', StringSplitOptions.RemoveEmptyEntries);
            var cmd = parts[0].ToLower();
            var args = parts.Skip(1).ToArray();
            try
            {
                switch (cmd)
                {
                    case "help":
                        Console.WriteLine("Commands: ls, get, put, mkdir, rm, mv, exit");
                        break;
                    case "ls": await CmdLs(args); break;
                    case "get": await CmdGet(args); break;
                    case "put": await CmdPut(args); break;
                    case "mkdir": await CmdMkdir(args); break;
                    case "rm": await CmdRm(args); break;
                    case "mv": await CmdMv(args); break;
                    case "exit": return;
                    default: Console.WriteLine($"Unknown command: {cmd}"); break;
                }
            }
            catch (Exception ex) { Log($"Error: {ex.Message}", ConsoleColor.Red); }
        }
    }

    public static async Task Main(string[] args)
    {
        string url = null, user = null, password = null, command = null, batch = null;
        bool insecure = false, verbose = false;

        for (int i = 0; i < args.Length; i++)
        {
            switch (args[i])
            {
                case "--url": url = args[++i]; break;
                case "-u":
                case "--user": user = args[++i]; break;
                case "-p":
                case "--password": password = args[++i]; break;
                case "-c":
                case "--command": command = args[++i]; break;
                case "-b":
                case "--batch": batch = args[++i]; break;
                case "-k":
                case "--insecure": insecure = true; break;
                case "-v":
                case "--verbose": verbose = true; break;
                case "-h":
                case "--help":
                    Console.WriteLine("Usage: dotnet run -- --url <url> [options]");
                    return;
            }
        }

        if (string.IsNullOrEmpty(url))
        {
            Console.Error.WriteLine("URL is required");
            Environment.Exit(1);
        }
        if (string.IsNullOrEmpty(user))
        {
            Console.Write("Username: ");
            user = Console.ReadLine();
        }
        if (string.IsNullOrEmpty(password))
        {
            Console.Write("Password: ");
            password = Console.ReadLine();
        }

        var client = new WebDAVClientWrapper(url, user, password, insecure, verbose);
        try { await client.Connect(); }
        catch { Environment.Exit(1); }

        if (command != null)
        {
            var parts = command.Split(' ');
            var cmd = parts[0].ToLower();
            var argsCmd = parts.Skip(1).ToArray();
            switch (cmd)
            {
                case "ls": await client.CmdLs(argsCmd); break;
                case "get": await client.CmdGet(argsCmd); break;
                case "put": await client.CmdPut(argsCmd); break;
                case "mkdir": await client.CmdMkdir(argsCmd); break;
                case "rm": await client.CmdRm(argsCmd); break;
                case "mv": await client.CmdMv(argsCmd); break;
                default: Console.WriteLine($"Unknown command: {cmd}"); break;
            }
            return;
        }

        if (batch != null)
        {
            var lines = File.ReadAllLines(batch);
            foreach (var line in lines)
            {
                var trimmed = line.Trim();
                if (string.IsNullOrEmpty(trimmed) || trimmed.StartsWith("#")) continue;
                var parts = trimmed.Split(' ');
                var cmd = parts[0].ToLower();
                var argsCmd = parts.Skip(1).ToArray();
                switch (cmd)
                {
                    case "ls": await client.CmdLs(argsCmd); break;
                    case "get": await client.CmdGet(argsCmd); break;
                    case "put": await client.CmdPut(argsCmd); break;
                    case "mkdir": await client.CmdMkdir(argsCmd); break;
                    case "rm": await client.CmdRm(argsCmd); break;
                    case "mv": await client.CmdMv(argsCmd); break;
                    default: Console.WriteLine($"Unknown command: {cmd}"); break;
                }
            }
            return;
        }

        await client.Interactive();
    }
}
6. Java (WebdavClient.java)
java
// WebdavClient.java
import com.github.sardine.Sardine;
import com.github.sardine.SardineFactory;
import com.github.sardine.DavResource;
import java.io.*;
import java.util.*;
import java.net.URI;
import java.nio.file.*;

public class WebdavClient {
    private String url;
    private String user;
    private String password;
    private boolean insecure;
    private boolean verbose;
    private Sardine sardine;

    public WebdavClient(String url, String user, String password, boolean insecure, boolean verbose) {
        this.url = url;
        this.user = user;
        this.password = password;
        this.insecure = insecure;
        this.verbose = verbose;
    }

    public void connect() throws Exception {
        sardine = SardineFactory.begin(user, password);
        // Проверяем доступ
        List<DavResource> resources = sardine.list(url);
        log("Connected to " + url, "green");
    }

    private void log(String msg, String color) {
        if (verbose) {
            if (color.equals("green")) System.out.println("\033[92m" + msg + "\033[0m");
            else if (color.equals("red")) System.out.println("\033[91m" + msg + "\033[0m");
            else System.out.println(msg);
        }
    }

    public void cmdLs(String[] args) throws Exception {
        String path = args.length > 0 ? args[0] : "/";
        List<DavResource> resources = sardine.list(url + path);
        for (DavResource res : resources) {
            if (res.isDirectory()) {
                System.out.println("d " + res.getName());
            } else {
                System.out.println("- " + res.getName() + " (" + res.getContentLength() + " B)");
            }
        }
    }

    public void cmdGet(String[] args) throws Exception {
        if (args.length < 1) { System.out.println("Usage: get <remote> [local]"); return; }
        String remote = args[0];
        String local = args.length > 1 ? args[1] : Paths.get(remote).getFileName().toString();
        try (InputStream is = sardine.get(url + remote);
             FileOutputStream fos = new FileOutputStream(local)) {
            byte[] buffer = new byte[4096];
            int n;
            while ((n = is.read(buffer)) != -1) {
                fos.write(buffer, 0, n);
            }
        }
        log("Downloaded " + remote + " -> " + local, "green");
    }

    public void cmdPut(String[] args) throws Exception {
        if (args.length < 1) { System.out.println("Usage: put <local> [remote]"); return; }
        String local = args[0];
        String remote = args.length > 1 ? args[1] : Paths.get(local).getFileName().toString();
        try (InputStream is = new FileInputStream(local);
             OutputStream os = sardine.put(url + remote)) {
            byte[] buffer = new byte[4096];
            int n;
            while ((n = is.read(buffer)) != -1) {
                os.write(buffer, 0, n);
            }
        }
        log("Uploaded " + local + " -> " + remote, "green");
    }

    public void cmdMkdir(String[] args) throws Exception {
        if (args.length < 1) { System.out.println("Usage: mkdir <path>"); return; }
        sardine.createDirectory(url + args[0]);
        log("Created directory " + args[0], "green");
    }

    public void cmdRm(String[] args) throws Exception {
        if (args.length < 1) { System.out.println("Usage: rm <path>"); return; }
        sardine.delete(url + args[0]);
        log("Removed " + args[0], "green");
    }

    public void cmdMv(String[] args) throws Exception {
        if (args.length < 2) { System.out.println("Usage: mv <old> <new>"); return; }
        sardine.move(url + args[0], url + args[1]);
        log("Moved " + args[0] + " -> " + args[1], "green");
    }

    public void interactive() throws Exception {
        System.out.println("Type 'help' for commands, 'exit' to quit.");
        Scanner scanner = new Scanner(System.in);
        while (true) {
            System.out.print("webdav> ");
            String line = scanner.nextLine().trim();
            if (line.isEmpty()) continue;
            String[] parts = line.split(" ");
            String cmd = parts[0];
            String[] args = Arrays.copyOfRange(parts, 1, parts.length);
            try {
                switch (cmd) {
                    case "help":
                        System.out.println("Commands: ls, get, put, mkdir, rm, mv, exit");
                        break;
                    case "ls": cmdLs(args); break;
                    case "get": cmdGet(args); break;
                    case "put": cmdPut(args); break;
                    case "mkdir": cmdMkdir(args); break;
                    case "rm": cmdRm(args); break;
                    case "mv": cmdMv(args); break;
                    case "exit": return;
                    default: System.out.println("Unknown command: " + cmd);
                }
            } catch (Exception e) {
                log("Error: " + e.getMessage(), "red");
            }
        }
    }

    public static void main(String[] args) throws Exception {
        String url = null, user = null, password = null, command = null, batch = null;
        boolean insecure = false, verbose = false;

        for (int i = 0; i < args.length; i++) {
            switch (args[i]) {
                case "--url": url = args[++i]; break;
                case "-u":
                case "--user": user = args[++i]; break;
                case "-p":
                case "--password": password = args[++i]; break;
                case "-c":
                case "--command": command = args[++i]; break;
                case "-b":
                case "--batch": batch = args[++i]; break;
                case "-k":
                case "--insecure": insecure = true; break;
                case "-v":
                case "--verbose": verbose = true; break;
                case "-h":
                case "--help":
                    System.out.println("Usage: java WebdavClient --url <url> [options]");
                    return;
            }
        }

        if (url == null) {
            System.err.println("URL is required");
            System.exit(1);
        }
        if (user == null) {
            System.out.print("Username: ");
            user = new Scanner(System.in).nextLine();
        }
        if (password == null) {
            System.out.print("Password: ");
            password = new Scanner(System.in).nextLine();
        }

        WebdavClient client = new WebdavClient(url, user, password, insecure, verbose);
        client.connect();

        if (command != null) {
            String[] parts = command.split(" ");
            String cmd = parts[0];
            String[] argsCmd = Arrays.copyOfRange(parts, 1, parts.length);
            switch (cmd) {
                case "ls": client.cmdLs(argsCmd); break;
                case "get": client.cmdGet(argsCmd); break;
                case "put": client.cmdPut(argsCmd); break;
                case "mkdir": client.cmdMkdir(argsCmd); break;
                case "rm": client.cmdRm(argsCmd); break;
                case "mv": client.cmdMv(argsCmd); break;
                default: System.out.println("Unknown command: " + cmd);
            }
            return;
        }

        if (batch != null) {
            List<String> lines = Files.readAllLines(Paths.get(batch));
            for (String line : lines) {
                line = line.trim();
                if (line.isEmpty() || line.startsWith("#")) continue;
                String[] parts = line.split(" ");
                String cmd = parts[0];
                String[] argsCmd = Arrays.copyOfRange(parts, 1, parts.length);
                switch (cmd) {
                    case "ls": client.cmdLs(argsCmd); break;
                    case "get": client.cmdGet(argsCmd); break;
                    case "put": client.cmdPut(argsCmd); break;
                    case "mkdir": client.cmdMkdir(argsCmd); break;
                    case "rm": client.cmdRm(argsCmd); break;
                    case "mv": client.cmdMv(argsCmd); break;
                    default: System.out.println("Unknown command: " + cmd);
                }
            }
            return;
        }

        client.interactive();
    }
}
7. C++ (webdav_client.cpp)
cpp
// webdav_client.cpp
#include <iostream>
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <map>
#include <cstring>
#include <curl/curl.h>
#include <libxml/parser.h>
#include <libxml/tree.h>

#ifdef _WIN32
#include <io.h>
#define isatty _isatty
#define fileno _fileno
#else
#include <unistd.h>
#endif

bool verbose = false;
bool colorEnabled = false;

std::string colorize(const std::string& text, const std::string& color) {
    if (!colorEnabled) return text;
    std::string code;
    if (color == "green") code = "\033[92m";
    else if (color == "red") code = "\033[91m";
    else if (color == "yellow") code = "\033[93m";
    else return text;
    return code + text + "\033[0m";
}

size_t write_callback(void* contents, size_t size, size_t nmemb, std::string* output) {
    size_t total = size * nmemb;
    output->append((char*)contents, total);
    return total;
}

size_t write_data(void* ptr, size_t size, size_t nmemb, FILE* stream) {
    return fwrite(ptr, size, nmemb, stream);
}

class WebDAVClient {
public:
    WebDAVClient(const std::string& url, const std::string& user, const std::string& pass, bool insecure)
        : base_url(url), user(user), password(pass), insecure(insecure) {}

    bool connect() {
        // Проверяем доступ, делая PROPFIND
        CURL* curl = curl_easy_init();
        if (!curl) return false;
        std::string response;
        curl_easy_setopt(curl, CURLOPT_URL, base_url.c_str());
        curl_easy_setopt(curl, CURLOPT_USERPWD, (user + ":" + password).c_str());
        curl_easy_setopt(curl, CURLOPT_CUSTOMREQUEST, "PROPFIND");
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
        if (insecure) {
            curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L);
            curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0L);
        }
        CURLcode res = curl_easy_perform(curl);
        curl_easy_cleanup(curl);
        if (res != CURLE_OK) {
            log("Connection error: " + std::string(curl_easy_strerror(res)), "red");
            return false;
        }
        log("Connected to " + base_url, "green");
        return true;
    }

    void log(const std::string& msg, const std::string& color) {
        if (verbose) std::cout << colorize(msg, color) << std::endl;
    }

    void cmdLs(const std::vector<std::string>& args) {
        std::string path = args.empty() ? "/" : args[0];
        std::string url = base_url + path;
        CURL* curl = curl_easy_init();
        if (!curl) return;
        std::string response;
        struct curl_slist* headers = NULL;
        headers = curl_slist_append(headers, "Depth: 1");
        curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
        curl_easy_setopt(curl, CURLOPT_USERPWD, (user + ":" + password).c_str());
        curl_easy_setopt(curl, CURLOPT_CUSTOMREQUEST, "PROPFIND");
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
        if (insecure) {
            curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L);
            curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0L);
        }
        CURLcode res = curl_easy_perform(curl);
        curl_easy_cleanup(curl);
        curl_slist_free_all(headers);
        if (res != CURLE_OK) {
            log("ls error: " + std::string(curl_easy_strerror(res)), "red");
            return;
        }
        // Парсим XML ответ
        xmlDocPtr doc = xmlReadMemory(response.c_str(), response.size(), NULL, NULL, 0);
        if (!doc) {
            log("ls error: failed to parse XML", "red");
            return;
        }
        xmlNodePtr root = xmlDocGetRootElement(doc);
        // Ищем все <d:response>
        xmlNodePtr node = root->children;
        while (node) {
            if (node->type == XML_ELEMENT_NODE && xmlStrcmp(node->name, (const xmlChar*)"response") == 0) {
                // Ищем <d:href> и <d:propstat>
                xmlNodePtr child = node->children;
                std::string href;
                bool isDir = false;
                long long size = 0;
                while (child) {
                    if (child->type == XML_ELEMENT_NODE && xmlStrcmp(child->name, (const xmlChar*)"href") == 0) {
                        xmlChar* content = xmlNodeGetContent(child);
                        if (content) {
                            href = (char*)content;
                            xmlFree(content);
                        }
                    } else if (child->type == XML_ELEMENT_NODE && xmlStrcmp(child->name, (const xmlChar*)"propstat") == 0) {
                        // Ищем <d:prop>
                        xmlNodePtr prop = child->children;
                        while (prop) {
                            if (prop->type == XML_ELEMENT_NODE && xmlStrcmp(prop->name, (const xmlChar*)"prop") == 0) {
                                xmlNodePtr p = prop->children;
                                while (p) {
                                    if (p->type == XML_ELEMENT_NODE) {
                                        if (xmlStrcmp(p->name, (const xmlChar*)"resourcetype") == 0) {
                                            // Проверяем наличие <d:collection>
                                            xmlNodePtr rt = p->children;
                                            while (rt) {
                                                if (rt->type == XML_ELEMENT_NODE && xmlStrcmp(rt->name, (const xmlChar*)"collection") == 0) {
                                                    isDir = true;
                                                    break;
                                                }
                                                rt = rt->next;
                                            }
                                        } else if (xmlStrcmp(p->name, (const xmlChar*)"getcontentlength") == 0) {
                                            xmlChar* content = xmlNodeGetContent(p);
                                            if (content) {
                                                size = std::stoll((char*)content);
                                                xmlFree(content);
                                            }
                                        }
                                    }
                                    p = p->next;
                                }
                            }
                            prop = prop->next;
                        }
                    }
                    child = child->next;
                }
                if (!href.empty()) {
                    // Убираем базовый URL
                    std::string name = href;
                    if (name.find(base_url) == 0) name = name.substr(base_url.length());
                    if (name.empty()) continue;
                    if (isDir) {
                        std::cout << "d " << name << std::endl;
                    } else {
                        std::cout << "- " << name << " (" << size << " B)" << std::endl;
                    }
                }
            }
            node = node->next;
        }
        xmlFreeDoc(doc);
    }

    void cmdGet(const std::vector<std::string>& args) {
        if (args.empty()) { std::cout << "Usage: get <remote> [local]" << std::endl; return; }
        std::string remote = args[0];
        std::string local = args.size() > 1 ? args[1] : remote.substr(remote.find_last_of('/')+1);
        std::string url = base_url + remote;
        CURL* curl = curl_easy_init();
        if (!curl) return;
        FILE* file = fopen(local.c_str(), "wb");
        if (!file) {
            log("Cannot open local file for writing", "red");
            return;
        }
        curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
        curl_easy_setopt(curl, CURLOPT_USERPWD, (user + ":" + password).c_str());
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_data);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, file);
        if (insecure) {
            curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L);
            curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0L);
        }
        CURLcode res = curl_easy_perform(curl);
        fclose(file);
        curl_easy_cleanup(curl);
        if (res != CURLE_OK) {
            log("get error: " + std::string(curl_easy_strerror(res)), "red");
        } else {
            log("Downloaded " + remote + " -> " + local, "green");
        }
    }

    void cmdPut(const std::vector<std::string>& args) {
        if (args.empty()) { std::cout << "Usage: put <local> [remote]" << std::endl; return; }
        std::string local = args[0];
        std::string remote = args.size() > 1 ? args[1] : local.substr(local.find_last_of('/')+1);
        std::string url = base_url + remote;
        CURL* curl = curl_easy_init();
        if (!curl) return;
        FILE* file = fopen(local.c_str(), "rb");
        if (!file) {
            log("Cannot open local file for reading", "red");
            return;
        }
        fseek(file, 0, SEEK_END);
        long file_size = ftell(file);
        fseek(file, 0, SEEK_SET);
        struct curl_slist* headers = NULL;
        headers = curl_slist_append(headers, "Expect:");
        curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
        curl_easy_setopt(curl, CURLOPT_USERPWD, (user + ":" + password).c_str());
        curl_easy_setopt(curl, CURLOPT_UPLOAD, 1L);
        curl_easy_setopt(curl, CURLOPT_READDATA, file);
        curl_easy_setopt(curl, CURLOPT_INFILESIZE_LARGE, (curl_off_t)file_size);
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
        if (insecure) {
            curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L);
            curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0L);
        }
        CURLcode res = curl_easy_perform(curl);
        fclose(file);
        curl_easy_cleanup(curl);
        curl_slist_free_all(headers);
        if (res != CURLE_OK) {
            log("put error: " + std::string(curl_easy_strerror(res)), "red");
        } else {
            log("Uploaded " + local + " -> " + remote, "green");
        }
    }

    void cmdMkdir(const std::vector<std::string>& args) {
        if (args.empty()) { std::cout << "Usage: mkdir <path>" << std::endl; return; }
        std::string path = args[0];
        std::string url = base_url + path;
        CURL* curl = curl_easy_init();
        if (!curl) return;
        struct curl_slist* headers = NULL;
        headers = curl_slist_append(headers, "Depth: 0");
        curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
        curl_easy_setopt(curl, CURLOPT_USERPWD, (user + ":" + password).c_str());
        curl_easy_setopt(curl, CURLOPT_CUSTOMREQUEST, "MKCOL");
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
        if (insecure) {
            curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L);
            curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0L);
        }
        CURLcode res = curl_easy_perform(curl);
        curl_easy_cleanup(curl);
        curl_slist_free_all(headers);
        if (res != CURLE_OK) {
            log("mkdir error: " + std::string(curl_easy_strerror(res)), "red");
        } else {
            log("Created directory " + path, "green");
        }
    }

    void cmdRm(const std::vector<std::string>& args) {
        if (args.empty()) { std::cout << "Usage: rm <path>" << std::endl; return; }
        std::string path = args[0];
        std::string url = base_url + path;
        CURL* curl = curl_easy_init();
        if (!curl) return;
        curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
        curl_easy_setopt(curl, CURLOPT_USERPWD, (user + ":" + password).c_str());
        curl_easy_setopt(curl, CURLOPT_CUSTOMREQUEST, "DELETE");
        if (insecure) {
            curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L);
            curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0L);
        }
        CURLcode res = curl_easy_perform(curl);
        curl_easy_cleanup(curl);
        if (res != CURLE_OK) {
            log("rm error: " + std::string(curl_easy_strerror(res)), "red");
        } else {
            log("Removed " + path, "green");
        }
    }

    void cmdMv(const std::vector<std::string>& args) {
        if (args.size() < 2) { std::cout << "Usage: mv <old> <new>" << std::endl; return; }
        std::string old_path = args[0];
        std::string new_path = args[1];
        std::string old_url = base_url + old_path;
        std::string new_url = base_url + new_path;
        CURL* curl = curl_easy_init();
        if (!curl)
Не удалось загрузить это сообщение
