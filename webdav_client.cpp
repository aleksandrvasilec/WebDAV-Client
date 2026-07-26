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
        if (!curl) return;
        struct curl_slist* headers = NULL;
        headers = curl_slist_append(headers, ("Destination: " + new_url).c_str());
        headers = curl_slist_append(headers, "Overwrite: T");
        curl_easy_setopt(curl, CURLOPT_URL, old_url.c_str());
        curl_easy_setopt(curl, CURLOPT_USERPWD, (user + ":" + password).c_str());
        curl_easy_setopt(curl, CURLOPT_CUSTOMREQUEST, "MOVE");
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
        if (insecure) {
            curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L);
            curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0L);
        }
        CURLcode res = curl_easy_perform(curl);
        curl_easy_cleanup(curl);
        curl_slist_free_all(headers);
        if (res != CURLE_OK) {
            log("mv error: " + std::string(curl_easy_strerror(res)), "red");
        } else {
            log("Moved " + old_path + " -> " + new_path, "green");
        }
    }

    void interactive() {
        std::cout << "Type 'help' for commands, 'exit' to quit." << std::endl;
        std::string line;
        while (true) {
            std::cout << "webdav> ";
            std::getline(std::cin, line);
            if (line.empty()) continue;
            std::istringstream iss(line);
            std::string cmd;
            iss >> cmd;
            std::vector<std::string> args;
            std::string arg;
            while (iss >> arg) args.push_back(arg);
            if (cmd == "help") {
                std::cout << "Commands: ls, get, put, mkdir, rm, mv, exit" << std::endl;
            } else if (cmd == "ls") {
                cmdLs(args);
            } else if (cmd == "get") {
                cmdGet(args);
            } else if (cmd == "put") {
                cmdPut(args);
            } else if (cmd == "mkdir") {
                cmdMkdir(args);
            } else if (cmd == "rm") {
                cmdRm(args);
            } else if (cmd == "mv") {
                cmdMv(args);
            } else if (cmd == "exit") {
                break;
            } else {
                std::cout << "Unknown command: " << cmd << std::endl;
            }
        }
    }

private:
    std::string base_url, user, password;
    bool insecure;
};

int main(int argc, char* argv[]) {
    std::string url, user, password, command, batch;
    bool insecure = false, color = false;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--url") { url = argv[++i]; }
        else if (arg == "-u" || arg == "--user") { user = argv[++i]; }
        else if (arg == "-p" || arg == "--password") { password = argv[++i]; }
        else if (arg == "-c" || arg == "--command") { command = argv[++i]; }
        else if (arg == "-b" || arg == "--batch") { batch = argv[++i]; }
        else if (arg == "-k" || arg == "--insecure") { insecure = true; }
        else if (arg == "-v" || arg == "--verbose") { verbose = true; }
        else if (arg == "--color") { color = true; }
        else if (arg == "-h" || arg == "--help") {
            std::cout << "Usage: " << argv[0] << " --url <url> [options]" << std::endl;
            return 0;
        }
    }

    if (url.empty()) {
        std::cerr << "URL is required" << std::endl;
        return 1;
    }
    if (user.empty()) {
        std::cout << "Username: ";
        std::getline(std::cin, user);
    }
    if (password.empty()) {
        std::cout << "Password: ";
        std::getline(std::cin, password);
    }

    colorEnabled = color || isatty(fileno(stdout));

    WebDAVClient client(url, user, password, insecure);
    if (!client.connect()) return 1;

    if (!command.empty()) {
        std::istringstream iss(command);
        std::string cmd;
        iss >> cmd;
        std::vector<std::string> args;
        std::string arg;
        while (iss >> arg) args.push_back(arg);
        if (cmd == "ls") client.cmdLs(args);
        else if (cmd == "get") client.cmdGet(args);
        else if (cmd == "put") client.cmdPut(args);
        else if (cmd == "mkdir") client.cmdMkdir(args);
        else if (cmd == "rm") client.cmdRm(args);
        else if (cmd == "mv") client.cmdMv(args);
        else std::cout << "Unknown command: " << cmd << std::endl;
        return 0;
    }

    if (!batch.empty()) {
        std::ifstream file(batch);
        std::string line;
        while (std::getline(file, line)) {
            if (line.empty() || line[0] == '#') continue;
            std::istringstream iss(line);
            std::string cmd;
            iss >> cmd;
            std::vector<std::string> args;
            std::string arg;
            while (iss >> arg) args.push_back(arg);
            if (cmd == "ls") client.cmdLs(args);
            else if (cmd == "get") client.cmdGet(args);
            else if (cmd == "put") client.cmdPut(args);
            else if (cmd == "mkdir") client.cmdMkdir(args);
            else if (cmd == "rm") client.cmdRm(args);
            else if (cmd == "mv") client.cmdMv(args);
            else std::cout << "Unknown command: " << cmd << std::endl;
        }
        return 0;
    }

    client.interactive();
    return 0;
}
