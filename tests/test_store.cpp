#include "kv/store.h"
#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include "doctest.h"
#include <cstdio>

TEST_CASE("Corrupted record fails replay") {
    const char* path = "test_corrupt.wal";
    std::remove(path);

    {
        kv::KVStore store(path);
        CHECK(store.Open() == kv::Status::Ok);
        CHECK(store.Put("abc", "xyz") == kv::Status::Ok);
    }

    {
        std::FILE* f = std::fopen(path, "r+b");
        CHECK(f != nullptr);
        std::fseek(f, 7, SEEK_SET);
        const int c = std::fgetc(f);
        std::fseek(f, 7, SEEK_SET);
        CHECK(std::fputc(c ^ 0x01, f) >= 0);
        std::fclose(f);
    }

    {
        kv::KVStore store(path);
        CHECK(store.Open() == kv::Status::Corruption);
    }

    std::remove(path);
}

TEST_CASE("Replay truncates a torn tail record") {
    const char* path = "test_torn.wal";
    std::remove(path);

    {
        kv::KVStore store(path);
        CHECK(store.Open() == kv::Status::Ok);
        CHECK(store.Put("a", "1") == kv::Status::Ok);
    }

    {
        std::FILE* f = std::fopen(path, "ab");
        CHECK(f != nullptr);
        const char torn[] = { 'P', 0x05, 0x00, 0x00, 0x00, 'x' };
        CHECK(std::fwrite(torn, 1, sizeof(torn), f) == sizeof(torn));
        std::fclose(f);
    }

    {
        kv::KVStore store(path);
        CHECK(store.Open() == kv::Status::Ok);
        std::string out;
        CHECK(store.Get("a", &out) == kv::Status::Ok);
        CHECK(out == "1");
    }

    std::FILE* f = std::fopen(path, "rb");
    CHECK(f != nullptr);
    std::fseek(f, 0, SEEK_END);
	CHECK(std::ftell(f) == 15); 
    std::fclose(f);

    std::remove(path);
}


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
    std::remove("unused");
    kv::KVStore store("unused");
    CHECK(store.Open() == kv::Status::Ok);

    CHECK(store.Put("a", "1") == kv::Status::Ok);

    std::string out;
    CHECK(store.Get("a", &out) == kv::Status::Ok);
    CHECK(out == "1");
}
TEST_CASE("Put overwrites existing key") {
    std::remove("unused");
    kv::KVStore store("unused");
    CHECK(store.Open() == kv::Status::Ok);
    CHECK(store.Put("a", "1") == kv::Status::Ok);
    CHECK(store.Put("a", "2") == kv::Status::Ok);
    std::string out;
    CHECK(store.Get("a", &out) == kv::Status::Ok);
    CHECK(out == "2");
}

TEST_CASE("Get on missing key returns NotFound") {
    std::remove("unused");
    kv::KVStore store("unused");
    CHECK(store.Open() == kv::Status::Ok);          
    std::string out;
    CHECK(store.Get("nope", &out) == kv::Status::NotFound);
}

TEST_CASE("Delete on missing key returns NotFound") {
    std::remove("unused");
    kv::KVStore store("unused");
    CHECK(store.Delete("nope") == kv::Status::NotFound);
}

TEST_CASE("Empty key is rejected") {
    std::remove("unused");
    kv::KVStore store("unused");
    CHECK(store.Put("", "x") == kv::Status::InvalidArgument);
    std::string out;
    CHECK(store.Get("", &out) == kv::Status::InvalidArgument);
    CHECK(store.Delete("") == kv::Status::InvalidArgument);
}

TEST_CASE("Binary-safe key and value") {
    const char* path = "test_binary.wal";
    std::remove(path);
    kv::KVStore store(path);
    CHECK(store.Open() == kv::Status::Ok);

    const std::string key("a\0b", 3);
    const std::string value("\0\xFF", 2);
    CHECK(store.Put(key, value) == kv::Status::Ok);

    std::string out;
    CHECK(store.Get(key, &out) == kv::Status::Ok);
    CHECK(out == value);

    std::remove(path);
}

TEST_CASE("Empty value is allowed") {
    const char* path = "test_empty_val.wal";
    std::remove(path);
    kv::KVStore store(path);
    CHECK(store.Open() == kv::Status::Ok);
    CHECK(store.Put("a", "") == kv::Status::Ok);

    std::string out;
    CHECK(store.Get("a", &out) == kv::Status::Ok);
    CHECK(out.empty());

    std::remove(path);
}

TEST_CASE("Large value roundtrip") {
    const char* path = "test_large.wal";
    std::remove(path);
    kv::KVStore store(path);
    CHECK(store.Open() == kv::Status::Ok);

    const std::string big(4096, 'z');
    CHECK(store.Put("big", big) == kv::Status::Ok);

    std::string out;
    CHECK(store.Get("big", &out) == kv::Status::Ok);
    CHECK(out == big);

    std::remove(path);
}

TEST_CASE("Close is idempotent") {
    const char* path = "test_close.wal";
    std::remove(path);
    {
        kv::KVStore store(path);
        CHECK(store.Open() == kv::Status::Ok);
        CHECK(store.Close() == kv::Status::Ok);
        CHECK(store.Close() == kv::Status::Ok);
    }
    std::remove(path);
}