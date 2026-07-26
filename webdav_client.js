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
