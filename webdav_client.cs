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
