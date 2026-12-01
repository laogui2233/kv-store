#include "kv/store.h"
#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include "doctest.h"
#include <cstdio>


TEST_CASE("Reopen replays WAL") {
    const char* path = "test_reopen.wal";
    std::remove(path);

    {
        kv::KVStore store(path);
        CHECK(store.Open() == kv::Status::Ok);
        CHECK(store.Put("k", "v1") == kv::Status::Ok);
        CHECK(store.Put("j", "v2") == kv::Status::Ok);
        CHECK(store.Delete("j") == kv::Status::Ok);
    }

    {
        kv::KVStore store(path);
        CHECK(store.Open() == kv::Status::Ok);
        std::string out;
        CHECK(store.Get("k", &out) == kv::Status::Ok);
        CHECK(out == "v1");
        CHECK(store.Get("j", &out) == kv::Status::NotFound);
    }

    std::remove(path);
}

TEST_CASE("build pipeline works") {
    CHECK(1 + 1 == 2);
}
TEST_CASE("Put then Get returns the value") {
    kv::KVStore store("unused");
    CHECK(store.Open() == kv::Status::Ok);

    CHECK(store.Put("a", "1") == kv::Status::Ok);

    std::string out;
    CHECK(store.Get("a", &out) == kv::Status::Ok);
    CHECK(out == "1");
}
TEST_CASE("Put overwrites existing key") {
    kv::KVStore store("unused");
    CHECK(store.Open() == kv::Status::Ok);
    CHECK(store.Put("a", "1") == kv::Status::Ok);
    CHECK(store.Put("a", "2") == kv::Status::Ok);
    std::string out;
    CHECK(store.Get("a", &out) == kv::Status::Ok);
    CHECK(out == "2");
}

TEST_CASE("Get on missing key returns NotFound") {
    kv::KVStore store("unused");
    CHECK(store.Open() == kv::Status::Ok);          
    std::string out;
    CHECK(store.Get("nope", &out) == kv::Status::NotFound);
}

TEST_CASE("Delete on missing key returns NotFound") {
    kv::KVStore store("unused");
    CHECK(store.Delete("nope") == kv::Status::NotFound);
}

TEST_CASE("Empty key is rejected") {
    kv::KVStore store("unused");
    CHECK(store.Put("", "x") == kv::Status::InvalidArgument);
    std::string out;
    CHECK(store.Get("", &out) == kv::Status::InvalidArgument);
    CHECK(store.Delete("") == kv::Status::InvalidArgument);
}