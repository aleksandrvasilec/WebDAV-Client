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
