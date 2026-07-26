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
