#include "kv/store.h"
#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include "doctest.h"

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