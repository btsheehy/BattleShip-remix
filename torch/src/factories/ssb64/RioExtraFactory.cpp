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

    /* Relocation metadata of the entry, as the ROM table would carry it: the intern/extern chain
     * starts are word offsets into the blob (0xFFFF = no chain) and extern_file_ids lists, in
     * chain order, the file id each extern chain entry points into. */
    const auto relocIntern = GetSafeNode<uint16_t>(data, "intern", 0xFFFF);
    const auto relocExtern = GetSafeNode<uint16_t>(data, "extern", 0xFFFF);
    std::vector<uint16_t> externFileIds;

    if (data["extern_file_ids"]) {
        for (const auto& id : data["extern_file_ids"]) {
            externFileIds.push_back(id.as<uint16_t>());
        }
    }

    spdlog::info("[SSB64:RIOEXTRA] file_id {} <- {} ({} bytes, intern 0x{:04X}, extern 0x{:04X}, {} extern ids)",
                 fileId, source, blob.size(), relocIntern, relocExtern, externFileIds.size());

    return std::make_shared<RelocData>(fileId, relocIntern, relocExtern, std::move(externFileIds), std::move(blob));
}

}
