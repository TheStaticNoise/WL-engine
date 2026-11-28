#include <cstddef>
#include <iostream>
#include <fstream>
#include <cstdlib>
#include <unordered_map>
#include <unordered_set>
#include <map>
#include <vector>
#include <cstdint>
#include <algorithm>
#include <string>
namespace WL_engine {
    #if defined(__WIN32__) || defined(_WIN32)
        #define WIN_PLATFORM
        #error "windows sucks, switch to linux or write windows support urself, anyways, kys, peace"
        // {//\\ \\// //\\ \\// //\\} emotional rollercoasters 101
    #else
        // tux linux tux tux linux linux linux tux tux tux tux tux
        #include <dirent.h>
    #endif

    #define WLENGINE_VERSION "0.0.1"
    #define WLBM_createProject 1
    #define WLBM_PnameExpected 2
    #define WLBM_projectDir 4
    #define WLBM_projdirExpect 8
    #define WLBM_help 16
    #define WLBM_version 32
    #define WLBM_statusLookup 64
    #define WLBM_testFlag 128 // 8th bit!!!

    struct argInfo {
        std::string projectName, directory;
        uint32_t bitmask;
    };
    #define WLBM_pathEmpty   1
    #define WLBM_pathNoHome  2
    #define WLBM_pathBadVar  3

    struct fileData {
        std::string    path;
        std::fstream stream;
        size_t         size;
        unsigned char   err;
    };
    struct path_data {
        std::string  path;
        unsigned char err;
    };
    path_data parse_path(std::string path) {
        std::string prefix;
        std::string envVar;
        char* temp;
        int s = 0;
        path_data ret = {};
        ret.err = 0;
        if (path.size() < 1) {
            ret.err = WLBM_pathEmpty;
            return ret;
        }
        if (path.starts_with("~")) {
            s = 1;
            #ifdef WIN_PLATFORM
            temp = std::getenv("HOMEDRIVE");
            if (!temp) {
                std::cerr << "Bro, wtf is with your windows?? NO HOMEDRIVE?!" << std::endl;
                ret.err = WLBM_pathEmpty;
                return ret;
            }
            prefix += temp;
            temp = std::getenv("HOMEPATH");
            if (!temp) {
                std::cerr << "Bro, wtf is with your windows?? NO HOMEPATH?!" << std::endl;
                ret.err = WLBM_pathEmpty;
                return ret;
            } // I have no windows so I won't test it XD
            prefix += temp;
            #else
            temp = std::getenv("HOME");
            if (!temp) {
                std::cerr << "Bro, fix ur linux." << std::endl;
                ret.err = WLBM_pathNoHome;
                return ret;
            }
            prefix += temp;
            temp = NULL;
            #endif
        }
        ret.path += prefix;
        for (size_t i = s; i < path.size(); i++) {
            if (path[i] == '$') // should add to lstc : if (path[i] ==? {'A', 'B', 'C', 'D'}) {}
            {
                envVar.clear();
                for (size_t a = i + 1; a < path.size(); a++, i = a) {
                    if ((path[a] >= 'A' && path[a] <= 'Z') || (path[a] >= 'a' && path[a] <= 'z') || (path[a] >= '0' && path[a] <= '9') ||
                        path[a] == '_') {
                        envVar += path[a];
                    }
                    else break;
                }
                temp = std::getenv(envVar.c_str());
                if (temp == NULL) {
                    std::cerr << "[WL engine] Bad env arg! failed to read, aborting!!! [err CRIT]" << std::endl;
                    ret.err = WLBM_pathBadVar;
                    return ret;
                }
                ret.path += temp;
            }
            ret.path += path[i];
        }
        return ret;
    }
    // Auto expanding '~' and also auto finding env variables using $VAR, always RW
    fileData file_open(std::string path) {
        fileData q = {};
        auto data = parse_path(path);
        q.stream.open(data.path);
        if (!q.stream.is_open()) {
            std::cerr << "failed to open path: " << data.path << "! Check perms!" << std::endl;
            q.err = 3;
        }
        q.path = data.path;
        q.stream.seekg(0, std::ios::end);
        q.size = q.stream.tellg();
        q.stream.seekg(0, std::ios::beg);
        return q;
    }

    bool dir_exists(std::string path) {
        DIR* q;
        auto data = parse_path(path);

        q = opendir(data.path.c_str());
        if (!q) {
            return false;
        }
        closedir(q);
        return true;
    }

    argInfo arg_match(std::vector<std::string> args) {
        argInfo q = {};
        std::unordered_map<std::string, int> long_names = {
            {"--new", WLBM_PnameExpected},
            {"--dir", WLBM_projdirExpect},
            {"--status", WLBM_statusLookup},
            {"--help", WLBM_help},
            {"--version", WLBM_version},
            {"--test", WLBM_testFlag}
        };
        unsigned int await = 0;
        for (int i = 0; i < args.size(); i++) {
            if (args[i].starts_with("--")) {
                std::transform(args[i].begin(), args[i].end(), args[i].begin(),
                    [](unsigned char c) { return std::tolower(c); });
                auto shit = long_names.find(args[i]);
                if (shit != long_names.end()) {
                    q.bitmask |= shit->second;
                    if (shit->second == WLBM_PnameExpected || shit->second == WLBM_projdirExpect) await = shit->second;
                    else if (shit->second == WLBM_statusLookup) await = WLBM_projdirExpect;
                    continue;
                }
                std::cout << "Ignoring flag: " << args[i] << std::endl;
            } else if (args[i][0] == '-') {
                for (int a = 1; a < args[i].length(); a++) {
                    switch (tolower(args[i][a])) {
                        case 'n':
                            q.bitmask |= WLBM_PnameExpected;
                            await = WLBM_PnameExpected;
                            break;
                        case 'd':
                            q.bitmask |= WLBM_projdirExpect;
                            await = WLBM_projdirExpect;
                            break;
                        case 't':
                            q.bitmask |= WLBM_testFlag;
                            break;
                        case 'h':
                            q.bitmask |= WLBM_help;
                            break;
                        case 'v':
                            q.bitmask |= WLBM_version;
                            break;
                        case 's':
                            q.bitmask |= WLBM_statusLookup;
                            await = WLBM_projdirExpect;
                            break;
                        default:
                            std::cout << "Ignoring flag -" << args[i][a] << std::endl;
                    }
                }
            } else {
                if (await == WLBM_PnameExpected) {
                    q.projectName = args[i];
                    await = 0;
                    q.bitmask ^= WLBM_PnameExpected;
                    q.bitmask |= WLBM_createProject;
                } else if (await == WLBM_projdirExpect) {
                    q.directory = args[i];
                    q.bitmask   ^= WLBM_projdirExpect;
                    q.bitmask   |= WLBM_projectDir;
                }
            }
        }
        return q;
    }
}
int main(int argc, char* argv[]) {
    std::vector<std::string> args;
    std::string status = "X";
    if (argc < 2) {
        std::cout << "Use flag -h/--help for help" << std::endl;
        return 0;
    }
    for (int i = 1; i < argc; i++) {  // skip program name
        args.push_back(argv[i]);
    }
    WL_engine::argInfo info = WL_engine::arg_match(args);
    if (info.bitmask & WLBM_version) {
        std::cout << "[WL engine] [v" << WLENGINE_VERSION << "]" << std::endl;
    }

    if (info.bitmask & WLBM_help) {
        std::cout << "[WL engine] [help] \n\
            -h/--help    : show this message \n\
            -n/--new     : make new project \n\
            -d/--dir     : set path \n\
            -s/--status  : see info about project \n\
            -v/--version : see CLI version \n\
            -t/--test    : test systems (diagnostics)\n\
            (newer engine may need newer CLI)" << std::endl;
        return 0;
    }
    if (info.bitmask & WLBM_testFlag) {
        auto e = WL_engine::file_open("~/.bashrc");
        status = "X";
        if (e.stream.is_open()) {
            status = "V";
        }
        std::cout << "[WL engine] file opening           [~/.bashrc]: " << status << "\n";
        status = "X";
        e.stream.close();
        e = WL_engine::file_open("$HOME/.bashrc");
        if (e.stream.is_open()) {
            status = "V";
        }
        std::cout << "[WL engine] file opening       [$HOME/.bashrc]: " << status << std::endl;
        e.stream.close();
        status = "X";
        e = WL_engine::file_open("$HOME/.bashRaceCar");
        if (e.stream.is_open()) {
            status = "V";
        }
        std::cout << "[WL engine] file opening  [$HOME/.bashRaceCar]: " << status << std::endl;
        std::cout << "[WL engine] opening directory              [~]: " << WL_engine::dir_exists("~") << "\n";
        std::cout << "[WL engine] opening directory          [$HOME]: " << WL_engine::dir_exists("$HOME") << std::endl;
        std::cout << "[WL engine] opening directory [/WL-engineShit]: " << WL_engine::dir_exists("/WL-engineShit") << std::endl;
        e.stream.close();
    }
    return 0;
}
