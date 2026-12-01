#include "kv/wal_codec.h"

#include <cstdint>

namespace kv {

namespace {

void AppendU32(std::string& out, std::uint32_t v) {
    out.push_back(static_cast<char>(v & 0xFF));
    out.push_back(static_cast<char>((v >> 8) & 0xFF));
    out.push_back(static_cast<char>((v >> 16) & 0xFF));
    out.push_back(static_cast<char>((v >> 24) & 0xFF));
}

std::uint32_t ReadU32(std::string_view buf, std::size_t pos) {
    return static_cast<std::uint32_t>(static_cast<unsigned char>(buf[pos]))
         | (static_cast<std::uint32_t>(static_cast<unsigned char>(buf[pos + 1])) << 8)
         | (static_cast<std::uint32_t>(static_cast<unsigned char>(buf[pos + 2])) << 16)
         | (static_cast<std::uint32_t>(static_cast<unsigned char>(buf[pos + 3])) << 24);
}

std::uint32_t Crc32(std::string_view data) {
    std::uint32_t crc = 0xFFFFFFFFu;
    for (unsigned char c : data) {
        crc ^= c;
        for (int i = 0; i < 8; ++i) {
            crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
        }
    }
    return ~crc;
}

}  // namespace

std::string WalCodec::Encode(const Record& record) const {
    std::string out;
    out.push_back(static_cast<char>(record.type));
    AppendU32(out, static_cast<std::uint32_t>(record.key.size()));
    out.append(record.key);
    if (record.type == RecordType::Put) {
        AppendU32(out, static_cast<std::uint32_t>(record.value.size()));
        out.append(record.value);
    }
    AppendU32(out, Crc32(out));
    return out;
}

DecodeResult WalCodec::Decode(std::string_view buf, std::size_t pos,
                              Record* record, std::size_t* next) const {
    if (pos + 5 > buf.size()) return DecodeResult::Incomplete;
    const char type = buf[pos];
    if (type != 'P' && type != 'D') return DecodeResult::Corrupted;

    const std::uint32_t klen = ReadU32(buf, pos + 1);
    const std::size_t key_pos = pos + 5;
    if (key_pos + klen > buf.size()) return DecodeResult::Incomplete;

    std::size_t body_end = key_pos + klen;
    std::string value;
    if (type == 'P') {
        if (body_end + 4 > buf.size()) return DecodeResult::Incomplete;
        const std::uint32_t vlen = ReadU32(buf, body_end);
        const std::size_t val_pos = body_end + 4;
        if (val_pos + vlen > buf.size()) return DecodeResult::Incomplete;
        value.assign(buf.data() + val_pos, vlen);
        body_end = val_pos + vlen;
    }

    if (body_end + 4 > buf.size()) return DecodeResult::Incomplete;
    const std::uint32_t stored_crc = ReadU32(buf, body_end);
    if (Crc32(buf.substr(pos, body_end - pos)) != stored_crc) {
        return DecodeResult::Corrupted;
    }

    record->type = static_cast<RecordType>(type);
    record->key.assign(buf.data() + key_pos, klen);
    record->value = std::move(value);
    *next = body_end + 4;
    return DecodeResult::Ok;
}

}  // namespace kv
