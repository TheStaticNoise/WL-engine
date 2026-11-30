#include <array>
#include <string>
#include <algorithm>
#include <cstdint>
#include <iostream>
#include <fstream>
#include <vector>
#include <unordered_map>
#include <dirent.h>

enum class param: uint8_t {
  new_ = 1,
  preset = 2,
  expect_out = 4,
  output = 8,
  git = 16,
  help = 32,
  version = 64,
  bad_arg = 128,
};
enum class path_err: uint8_t {
  no_err,
  empty_path,
  no_home,
  bad_var,
};
struct fileData {
    std::string    path;
    std::fstream stream;
    size_t         size;
    unsigned char   err;
};
struct path_data {
    std::string  path;
    path_err err;
};

struct compInfo {
    std::string    preset; // can be empty
    std::string    output;
    uint64_t      bitmask;
};

path_data parse_path(std::string path) {
    std::string prefix;
    std::string envVar;
    char* temp;
    int s = 0;
    path_data ret = {};
    ret.err = path_err::no_err;
    if (path.size() < 1) {
        ret.err = path_err::empty_path;
        return ret;
    }
    if (path[0] == '~') {
        s = 1;
        temp = std::getenv("HOME");
        if (!temp) {
            std::cerr << "Bro, fix ur linux." << std::endl;
            ret.err = path_err::no_home;
            return ret;
        }
        prefix += temp;
        temp = NULL;
    }
    ret.path += prefix;
    for (size_t i = s; i < path.size(); i++) {
        if (path[i] == '$')
        {
            envVar.clear();
            size_t a = i + 1;
            for (; a < path.size(); a++) {
                if ((path[a] >= 'A' && path[a] <= 'Z') || (path[a] >= 'a' && path[a] <= 'z') || (path[a] >= '0' && path[a] <= '9') ||
                    path[a] == '_') {
                    envVar += path[a];
                }
                else break;
            }
            temp = std::getenv(envVar.c_str());
            if (temp == NULL) {
                std::cerr << "[wlctl] Bad env arg! failed to read" << std::endl;
                ret.err = path_err::bad_var;
                return ret;
            }
            ret.path += temp;
            i = a - 1;
            continue;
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

compInfo arg_match(std::vector<std::string> args) {
    compInfo q = {};
    std::unordered_map<std::string, int> long_names = {
      {"new", (int)param::new_},
      {"preset", (int)param::preset},
      {"output", (int)param::expect_out},
      {"git", (int)param::git},
      {"preset", (int)param::preset},
      {"version", (int)param::version},
      {"help", (int)param::help}
    };
    unsigned int await = 0;
    for (int i = 0; i < args.size(); i++) {
        if (args[i].starts_with("--")) {
            std::transform(args[i].begin(), args[i].end(), args[i].begin(),
                [](unsigned char c) { return std::tolower(c); });
            auto shit = long_names.find(args[i]);
            if (shit != long_names.end()) {
                q.bitmask |= shit->second;
                if (shit->second == (int) param::expect_out) await = shit->second;
                continue;
            }
            std::cout << "Ignoring flag: " << args[i] << std::endl;
        } else if (args[i][0] == '-') {
            for (int a = 1; a < args[i].length(); a++) {
                switch (tolower(args[i][a])) {
                    case 'n':
                        q.bitmask |= (uint64_t) param::new_;
                        break;
                    case 'd':
                        q.bitmask |= (uint64_t) param::expect_out;
                        await = (uint) param::expect_out;
                        break;
                    case 'h':
                        q.bitmask |= (uint64_t) param::help;
                        break;
                    case 'v':
                        q.bitmask |= (uint64_t) param::version;
                        break;
                    case 'q':
                        q.bitmask |= (uint64_t) param::preset;
                        await = (uint) param::preset;
                    default:

                        std::cout << "Ignoring flag -" << args[i][a] << std::endl;
                }
            }
        } else {
            if (await == (uint) param::expect_out) {
                q.output = args[i];
                q.bitmask ^= (uint64_t) param::expect_out;
                q.bitmask |= (uint64_t) param::output;
                await = 0;
            } else if (await == (uint) param::preset) {
              q.preset = args[i];
              await = 0;
            } 
        }
    }
    return q;
}

int main(void) {
  std::array<std::string, 6> tests = {
    "~/.config/you",
    "$HOME/.config/you",
    "/home/$USER/.config/you",
    "$NOTEXISTS/x"
  };
  for (int i = 0; i < tests.size(); i++) {
    auto pinfo = parse_path(tests[i]);
    if (pinfo.err != path_err::no_err) {
      std::cerr << "path err " << (int) pinfo.err << "\n";
      continue;
    }
    std::cerr << pinfo.path.size() << "\n";
    std::cerr << pinfo.path << "\n";
  }
}
