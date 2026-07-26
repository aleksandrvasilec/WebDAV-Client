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
