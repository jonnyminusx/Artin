#include "plugin/UiResources.h"

#include "choc/gui/choc_WebView.h"
#include "choc/platform/choc_ObjectiveCHelpers.h"

#include <clap/clap.h>
#include <clap/helpers/checking-level.hh>
#include <clap/helpers/misbehaviour-handler.hh>
#include <clap/helpers/plugin.hh>
#include <clap/helpers/plugin.hxx>
#include <objc/objc.h>

#include <cstdint>
#include <cstring>
#include <optional>
#include <string>
#include <string_view>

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

bool isCocoaApi(const char* api)
{
    return std::strcmp(api, CLAP_WINDOW_API_COCOA) == 0;
}

bool setHidden(std::optional<choc::ui::WebView>& view, const bool hidden)
{
    if (!view.has_value() ||
        !view->loadedOK() ||
        !view->isReady())
    {
        return false;
    }

    auto handle{view->getViewHandle()};
    choc::objc::call<void>(static_cast<id>(handle), "setHidden:", hidden);
    return true;
}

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

    // GUI
    bool implementsGui() const noexcept override { return true; }
    bool guiIsApiSupported(const char* api, bool isFloating) noexcept override
    {
        return !isFloating && isCocoaApi(api);
    }
    bool guiCreate(const char* api, bool isFloating) noexcept override
    {
        if (!guiIsApiSupported(api, isFloating))
            return false;

        bool success{true};
        try
        {
            choc::ui::WebView::Options options;
            options.fetchResource = [](const std::string& path) {
                std::optional<choc::ui::WebView::Options::Resource> resource;

                if (path != "/")
                    return resource;

                const std::string_view html{
                    reinterpret_cast<const char*>(artin::kUiHtml),
                    artin::kUiHtmlSize
                };
                resource.emplace(html, "text/html");

                return resource;
            };

            webView_.emplace(options);
            success = webView_->loadedOK();
        }
        catch (...)
        {
            success = false;
        }

        if (!success)
            webView_ = std::nullopt;

        return success;
    }
    void guiDestroy() noexcept override
    {
        if (webView_.has_value())
        {
            auto handle{webView_->getViewHandle()};
            choc::objc::call<void>(static_cast<id>(handle), "removeFromSuperview");
            webView_ = std::nullopt;
        }
    }
    bool guiGetSize(uint32_t* width, uint32_t* height) noexcept override
    {
        if (!width || !height)
            return false;

        *width = 640;
        *height = 480;
        return true;
    }
    bool guiSetParent(const clap_window* window) noexcept override
    {
        if (!webView_.has_value() ||
            !webView_->loadedOK() ||
            !window ||
            !isCocoaApi(window->api))
        {
            return false;
        }

        auto parent{window->cocoa};
        auto child{webView_->getViewHandle()};

        if (!parent || !child)
        {
            return false;
        }

        const choc::objc::CGRect frame{{0, 0}, {640, 480}};

        choc::objc::call<void>(static_cast<id>(child), "setFrame:", frame);
        choc::objc::call<void>(static_cast<id>(parent), "addSubview:", child);

        return true;
    }
    bool guiShow() noexcept override
    {
        return setHidden(webView_, false);
    }
    bool guiHide() noexcept override
    {
        return setHidden(webView_, true);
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

  private:
    std::optional<choc::ui::WebView> webView_;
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
