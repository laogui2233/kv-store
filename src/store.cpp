#include "kv/store.h"

#include <memory>
#include <utility>

#include "kv/file_storage.h"
#include "kv/in_memory_index.h"
#include "kv/log.h"
#include "kv/wal_codec.h"

namespace kv {

    KVStore::KVStore(std::string path, Config config)
        : path_(std::move(path)),
          config_(config),
          storage_(std::make_unique<FileStorage>(path_, config_)),
          index_(std::make_unique<InMemoryIndex>()),
          codec_(std::make_unique<WalCodec>()) {}

    KVStore::~KVStore() { Close(); }

    Status KVStore::Open() {
        const Status st = storage_->Open();
        if (st != Status::Ok) {
            log::Error("open failed: " + path_);
            return st;
        }
        log::Info("opened " + path_);
        return Replay();
    }

    Status KVStore::Close() {
        if (!storage_) return Status::Ok;
        return storage_->Close();
    }

    Status KVStore::Replay() {
        std::string buf;
        const Status read_status = storage_->ReadAll(&buf);
        if (read_status != Status::Ok) return read_status;

        std::size_t pos = 0;
        std::size_t last_good = 0;
        while (pos < buf.size()) {
            Record record;
            std::size_t next = 0;
            const DecodeResult r = codec_->Decode(buf, pos, &record, &next);
            if (r == DecodeResult::Incomplete) break;
            if (r == DecodeResult::Corrupted) {
                log::Error("corruption detected during replay");
                return Status::Corruption;
            }

            if (record.type == RecordType::Delete) {
                index_->Erase(record.key);
            } else {
                index_->Put(record.key, record.value);
            }
            pos = last_good = next;
        }

        if (last_good < buf.size()) {
            return storage_->Truncate(last_good);
        }
        return Status::Ok;
    }

    Status KVStore::Put(std::string_view key, std::string_view value) {
        if (key.empty()) return Status::InvalidArgument;

        Record record;
        record.type = RecordType::Put;
        record.key.assign(key.data(), key.size());
        record.value.assign(value.data(), value.size());

        const Status st = storage_->Append(codec_->Encode(record));
        if (st != Status::Ok) return st;

        index_->Put(key, value);
        return Status::Ok;
    }

    Status KVStore::Get(std::string_view key, std::string* out) const {
        if (key.empty()) return Status::InvalidArgument;
        if (!index_->Get(key, out)) return Status::NotFound;
        return Status::Ok;
    }

    Status KVStore::Delete(std::string_view key) {
        if (key.empty()) return Status::InvalidArgument;

        std::string existing;
        if (!index_->Get(key, &existing)) return Status::NotFound;

        Record record;
        record.type = RecordType::Delete;
        record.key.assign(key.data(), key.size());

        const Status st = storage_->Append(codec_->Encode(record));
        if (st != Status::Ok) return st;

        index_->Erase(key);
        return Status::Ok;
    }

}  // namespace kv
