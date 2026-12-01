#include <cstddef>
#include <iostream>
#include <string>
#include <string_view>

#include "kv/store.h"

namespace {

    kv::Status DoFill(kv::KVStore& store, std::size_t count) {
        for (std::size_t i = 0; i < count; ++i) {
            const kv::Status st = store.Put("k" + std::to_string(i), "v" + std::to_string(i));
            if (st != kv::Status::Ok) return st;
        }
        return kv::Status::Ok;
    }

}  // namespace

int main(int argc, char** argv) {
    if (argc < 3) {
        std::cerr << "usage: kv_demo <wal> put <k> <v> | get <k> | del <k> | fill <n>\n";
        return 2;
    }

    kv::KVStore store(argv[1]);
    if (store.Open() != kv::Status::Ok) {
        std::cerr << "open failed\n";
        return 1;
    }

    const std::string_view cmd = argv[2];
    if (cmd == "put") {
        if (argc != 5) { std::cerr << "put needs <k> <v>\n"; return 2; }
        const kv::Status st = store.Put(argv[3], argv[4]);
        std::cout << (st == kv::Status::Ok ? "ok" : "error") << '\n';
        return st == kv::Status::Ok ? 0 : 1;
    }
    if (cmd == "get") {
        if (argc != 4) { std::cerr << "get needs <k>\n"; return 2; }
        std::string out;
        const kv::Status st = store.Get(argv[3], &out);
        if (st == kv::Status::Ok) { std::cout << out << '\n'; return 0; }
        std::cout << (st == kv::Status::NotFound ? "not found" : "error") << '\n';
        return 1;
    }
    if (cmd == "del") {
        if (argc != 4) { std::cerr << "del needs <k>\n"; return 2; }
        const kv::Status st = store.Delete(argv[3]);
        std::cout << (st == kv::Status::Ok ? "ok" : "not found") << '\n';
        return st == kv::Status::Ok ? 0 : 1;
    }
    if (cmd == "fill") {
        if (argc != 4) { std::cerr << "fill needs <n>\n"; return 2; }
        const kv::Status st = DoFill(store, static_cast<std::size_t>(std::stoul(argv[3])));
        std::cout << (st == kv::Status::Ok ? "ok" : "error") << '\n';
        return st == kv::Status::Ok ? 0 : 1;
    }

    std::cerr << "unknown command\n";
    return 2;
}