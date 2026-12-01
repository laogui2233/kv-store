#pragma once

#include "kv/codec.h"

namespace kv {

class WalCodec final : public Codec {
public:
    std::string Encode(const Record& record) const override;
    DecodeResult Decode(std::string_view buf, std::size_t pos,
                        Record* record, std::size_t* next) const override;
};

}  // namespace kv
