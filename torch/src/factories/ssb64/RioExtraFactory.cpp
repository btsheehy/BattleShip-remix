#include "RioExtraFactory.h"

#include "RelocFactory.h"

#include <Companion.h>

#include <filesystem>
#include <fstream>
#include <spdlog/spdlog.h>

namespace SSB64 {

// The yaml entry names the vendored file; the ROM buffer is not used.
std::optional<std::shared_ptr<IParsedData>> RioExtraFactory::parse(std::vector<uint8_t>& buffer, YAML::Node& data) {
    (void)buffer;
    const auto source = GetSafeNode<std::string>(data, "source");
    const auto fileId = GetSafeNode<uint32_t>(data, "file_id");

    /* The path in the yaml is relative to the source root given with -s. */
    std::filesystem::path path = Companion::Instance->GetSourceDirectory() / source;
    std::ifstream input(path, std::ios::binary);

    if (!input) {
        throw std::runtime_error("SSB64:RIOEXTRA cannot open " + path.string());
    }
    std::vector<uint8_t> blob((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());

    spdlog::info("[SSB64:RIOEXTRA] file_id {} <- {} ({} bytes)", fileId, source, blob.size());

    // No relocation metadata: Rio's files are self-contained (no extern chain).
    return std::make_shared<RelocData>(fileId, 0xFFFF, 0xFFFF, std::vector<uint16_t>{}, std::move(blob));
}

}
