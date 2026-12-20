#pragma once

#include <factories/BaseFactory.h>

#include "RelocFactory.h"

namespace SSB64 {

// Reads a vendored binary blob (the `source` yaml parameter, a path relative to
// the source directory) instead of a ROM range. Used for content that the stock
// Remix ROM does not contain but the port supports as extra reloc table entries,
// such as the Rio fighter files.
class RioExtraFactory : public BaseFactory {
public:
    std::optional<std::shared_ptr<IParsedData>> parse(std::vector<uint8_t>& buffer, YAML::Node& data) override;
    inline std::unordered_map<ExportType, std::shared_ptr<BaseExporter>> GetExporters() override {
        return {
            REGISTER(Header, RelocHeaderExporter)
            REGISTER(Binary, RelocBinaryExporter)
        };
    }
};

}
