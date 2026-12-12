#include <clap/clap.h>
#include <clap/helpers/checking-level.hh>
#include <clap/helpers/misbehaviour-handler.hh>
#include <clap/helpers/plugin.hh>
#include <clap/helpers/plugin.hxx>

#include <cstdint>
#include <cstring>

namespace
{

constexpr const char* kPluginId = "uk.co.ghostwritten.artin";

const char* const kFeatures[] = {
    CLAP_PLUGIN_FEATURE_NOTE_EFFECT,
    nullptr,
};

const clap_plugin_descriptor kDescriptor = {
    .clap_version = CLAP_VERSION_INIT,
    .id = kPluginId,
    .name = "Artin",
    .vendor = "ghostwritten",
    .url = "",
    .manual_url = "",
    .support_url = "",
    .version = "0.0.1",
    .description = "The Braid Group Arpeggiator",
    .features = kFeatures,
};

using PluginBase =
    clap::helpers::Plugin<clap::helpers::MisbehaviourHandler::Ignore, clap::helpers::CheckingLevel::Minimal>;

class ArtinPlugin final : public PluginBase
{
  public:
    explicit ArtinPlugin(const clap_host* host) : PluginBase(&kDescriptor, host) {}

  protected:
    bool implementsNotePorts() const noexcept override { return true; }

    uint32_t notePortsCount(bool /*isInput*/) const noexcept override { return 1; }

    bool notePortsInfo(uint32_t index, bool isInput, clap_note_port_info* info) const noexcept override
    {
        if (index != 0)
            return false;
        info->id = 0;
        info->supported_dialects = CLAP_NOTE_DIALECT_CLAP | CLAP_NOTE_DIALECT_MIDI;
        info->preferred_dialect = CLAP_NOTE_DIALECT_CLAP;
        std::strncpy(info->name, isInput ? "Notes In" : "Notes Out", CLAP_NAME_SIZE - 1);
        info->name[CLAP_NAME_SIZE - 1] = '\0';
        return true;
    }

    // Passes input events straight through until real processing exists.
    clap_process_status process(const clap_process* cprocess) noexcept override
    {
        const clap_input_events* in = cprocess->in_events;
        const clap_output_events* out = cprocess->out_events;
        const uint32_t count = in->size(in);
        for (uint32_t i = 0; i < count; ++i)
            out->try_push(out, in->get(in, i));
        return CLAP_PROCESS_CONTINUE;
    }
};

const clap_plugin* createPlugin(const clap_plugin_factory*, const clap_host* host, const char* pluginId)
{
    if (!clap_version_is_compatible(host->clap_version) || std::strcmp(pluginId, kPluginId) != 0)
        return nullptr;
    return (new ArtinPlugin(host))->clapPlugin();
}

constinit const clap_plugin_factory kFactory = {
    .get_plugin_count = [](const clap_plugin_factory*) -> uint32_t { return 1; },
    .get_plugin_descriptor = [](const clap_plugin_factory*, uint32_t index) -> const clap_plugin_descriptor* {
        return index == 0 ? &kDescriptor : nullptr;
    },
    .create_plugin = createPlugin,
};

const void* getFactory(const char* factoryId)
{
    return std::strcmp(factoryId, CLAP_PLUGIN_FACTORY_ID) == 0 ? &kFactory : nullptr;
}

} // namespace

extern "C" CLAP_EXPORT constinit const clap_plugin_entry clap_entry = {
    .clap_version = CLAP_VERSION_INIT,
    .init = [](const char*) -> bool { return true; },
    .deinit = []() {},
    .get_factory = getFactory,
};
