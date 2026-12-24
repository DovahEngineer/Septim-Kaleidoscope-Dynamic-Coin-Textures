#include "SeptimTexture.h"

#include <RE/Skyrim.h>
#include <SKSE/SKSE.h>

// Header should declare:
//   namespace SeptimTexture {
//       void SetSeptimTexture(std::string_view a_diffusePath); // enable + patch everything loaded now
//       void ClearSeptimTexture();                              // stop patching (3D reverts on next reload)
//       void RegisterEvents();                                  // call once on kDataLoaded
//   }
//
// Design: NOTHING here is a form. No BGSTextureSet, no TESModelTextureSwap edit, no FormIDs.
// We only touch the live NiAVObject / BSLightingShaderProperty of loaded Septim references.
// 3D is rebuilt from the NIF every load and never written to the save, so nothing persists.

namespace SeptimTexture
{

    constexpr RE::FormID kGoldFormID = 0x0000000F;
    constexpr std::string_view kShapeFilter = ""; // e.g. "Coin01:0"; empty = patch every lighting shape

    std::atomic<bool> g_enabled{false};
    std::string g_diffusePath;                      // only touched on the main thread
    std::string g_originalDiffuse;                  // the coin's own texture, only touched on the main thread
    RE::NiPointer<RE::BSShaderTextureSet> g_texSet; // NiObject, not a form: safe to hold across loads

    namespace
    {
        // Never destroyed: a running std::thread destroyed at game exit calls std::terminate and crashes
        std::thread &g_animationThread = *new std::thread;

        std::mutex g_animationMutex;
        std::mutex g_waitMutex;

        std::condition_variable g_waitCondition;

        std::atomic<bool> g_stopAnimation{true};

        constexpr auto kTextureInterval = std::chrono::seconds(3);
    }

    void StopSeptimTextures()
    {
        LOG_INFO("[SeptimTexture] Stopping texture animation.");

        {
            // Without the lock the worker can miss this and sleep out its full interval
            std::lock_guard<std::mutex> lock(g_waitMutex);
            g_stopAnimation = true;
        }
        g_waitCondition.notify_all();

        if (g_animationThread.joinable())
        {
            g_animationThread.join();
        }

        LOG_INFO("[SeptimTexture] Texture animation stopped.");
    }

    void SetSeptimTextures(const std::vector<std::string> &a_paths)
    {
        std::lock_guard<std::mutex> lock(g_animationMutex);

        // Stop the previous animation.
        StopSeptimTextures();

        if (a_paths.empty())
        {
            LOG_WARN("[SeptimTexture] No texture paths provided.");
            return;
        }

        // Remove empty paths.
        std::vector<std::string> paths;

        for (const auto &path : a_paths)
        {
            if (!path.empty())
            {
                paths.push_back(path);
            }
        }

        if (paths.empty())
        {
            LOG_ERROR("[SeptimTexture] No valid texture paths provided.");
            return;
        }

        LOG_INFO(
            "[SeptimTexture] Starting texture animation. Texture count: {}",
            paths.size());

        g_stopAnimation = false;

        g_animationThread = std::thread(
            [paths = std::move(paths)]()
            {
                std::size_t index = 0;

                LOG_INFO("[SeptimTexture] Animation worker started.");

                while (!g_stopAnimation.load())
                {

                    const auto &path = paths[index];

                    LOG_INFO(
                        "[SeptimTexture] Applying texture {}/{}: '{}'",
                        index + 1,
                        paths.size(),
                        path);

                    // Schedule texture replacement.
                    SetSeptimTexture(path);

                    // Advance texture index.
                    index = (index + 1) % paths.size();

                    // Interruptible 3-second wait.
                    std::unique_lock<std::mutex> waitLock(g_waitMutex);

                    g_waitCondition.wait_for(
                        waitLock,
                        kTextureInterval,
                        []
                        {
                            return g_stopAnimation.load();
                        });
                }

                LOG_INFO("[SeptimTexture] Animation worker exiting.");
            });
    }

    // Newer CommonLib (alandtse/CommonLibVR ng): runtime data has `shaderProperty`
    // Older CommonLibSSE(-NG): runtime data / BSGeometry has `properties[States::kEffect]`
    // Templated so the unused branch is discarded instead of failing to compile.
    template <class RuntimeData>
    RE::NiProperty *GetShaderProperty(RuntimeData &a_rd)
    {
        if constexpr (requires { a_rd.shaderProperty; })
        {
            return a_rd.shaderProperty.get();
        }
        else
        {
            return a_rd.properties[RE::BSGeometry::States::kEffect].get();
        }
    }

    std::string NormalizePath(std::string_view a_path)
    {
        std::string path(a_path);

        /*
        std::replace(path.begin(), path.end(), '/', '\\');

        constexpr std::string_view prefix = "textures\\";
        const bool hasPrefix =
            path.size() >= prefix.size() &&
            std::equal(prefix.begin(), prefix.end(), path.begin(),
                       [](char a, char b)
                       { return a == static_cast<char>(std::tolower(static_cast<unsigned char>(b))); });

        return hasPrefix ? path : std::string(prefix) + path;*/

        return path;
    }

    // Build a texture set that keeps the original's other slots (normal, glow, env...) and only replaces diffuse
    RE::BSShaderTextureSet *BuildTextureSet(RE::BSTextureSet *a_original)
    {
        auto *set = RE::BSShaderTextureSet::Create();
        if (!set)
        {
            return nullptr;
        }

        if (a_original)
        {
            for (std::uint32_t i = 0; i < RE::BSTextureSet::Texture::kTotal; ++i)
            {
                const auto slot = static_cast<RE::BSTextureSet::Texture>(i);
                const char *path = a_original->GetTexturePath(slot); // VERIFY signature in your fork
                if (path && path[0] != '\0')
                {
                    if (slot == RE::BSTextureSet::Texture::kDiffuse && g_originalDiffuse.empty())
                    {
                        g_originalDiffuse = path;
                    }
                    set->SetTexturePath(slot, path);
                }
            }
        }

        set->SetTexturePath(RE::BSTextureSet::Texture::kDiffuse, g_diffusePath.c_str());
        return set;
    }

    void PatchGeometry(RE::NiAVObject *a_obj)
    {
        if (!a_obj)
        {
            return;
        }

        if (auto *geom = a_obj->AsGeometry())
        {
            const bool nameOk = kShapeFilter.empty() ||
                                (geom->name.c_str() && kShapeFilter == geom->name.c_str());

            auto *shaderProp = netimmerse_cast<RE::BSLightingShaderProperty *>(
                GetShaderProperty(geom->GetGeometryRuntimeData()));

            if (nameOk && shaderProp && shaderProp->material)
            {
                auto *srcMat = static_cast<RE::BSLightingShaderMaterialBase *>(shaderProp->material);
                auto *newMat = static_cast<RE::BSLightingShaderMaterialBase *>(srcMat->Create());
                RE::NiPointer<RE::BSShaderTextureSet> set(BuildTextureSet(srcMat->textureSet.get())); // VERIFY member

                if (newMat && set)
                {
                    newMat->CopyMembers(srcMat);
                    newMat->ClearTextures();
                    newMat->OnLoadTextureSet(0, set.get());

                    shaderProp->SetMaterial(newMat, true); // property keeps its own copy
                    // InitializeShader doesn't exist in this CommonLib; these two virtuals
                    // re-bind the textures/passes for the geometry
                    shaderProp->SetupGeometry(geom);
                    shaderProp->FinishSetupGeometry(geom);
                }

                if (newMat)
                {
                    newMat->~BSLightingShaderMaterialBase();
                    RE::free(newMat);
                }
            }
        }

        if (auto *node = a_obj->AsNode())
        {
            for (auto &child : node->GetChildren())
            {
                PatchGeometry(child.get());
            }
        }
    }

    // Newly loaded refs often have no 3D yet: retry on following frames
    void PatchRefWithRetry(RE::RefHandle a_handle, int a_triesLeft)
    {
        auto ref = RE::TESObjectREFR::LookupByHandle(a_handle);
        if (!ref || !g_enabled)
        {
            return;
        }

        if (auto *root3D = ref->Get3D())
        {
            PatchGeometry(root3D);
            return;
        }

        if (a_triesLeft > 0)
        {
            if (auto *tasks = SKSE::GetTaskInterface())
            {
                tasks->AddTask([a_handle, a_triesLeft]()
                               { PatchRefWithRetry(a_handle, a_triesLeft - 1); });
            }
        }
    }

    // Catches Septims that load later: cell loads, drops, spawns
    class ObjectLoadedSink : public RE::BSTEventSink<RE::TESObjectLoadedEvent>
    {
    public:
        static ObjectLoadedSink *GetSingleton()
        {
            static ObjectLoadedSink singleton;
            return &singleton;
        }

        RE::BSEventNotifyControl ProcessEvent(const RE::TESObjectLoadedEvent *a_event,
                                              RE::BSTEventSource<RE::TESObjectLoadedEvent> *) override
        {
            if (!g_enabled || !a_event || !a_event->loaded)
            {
                return RE::BSEventNotifyControl::kContinue;
            }

            auto *ref = RE::TESForm::LookupByID<RE::TESObjectREFR>(a_event->formID);
            if (!ref || !ref->GetBaseObject() || ref->GetBaseObject()->GetFormID() != kGoldFormID)
            {
                return RE::BSEventNotifyControl::kContinue;
            }

            const auto handle = ref->CreateRefHandle().native_handle();
            if (auto *tasks = SKSE::GetTaskInterface())
            {
                tasks->AddTask([handle]()
                               { PatchRefWithRetry(handle, 10); });
            }

            return RE::BSEventNotifyControl::kContinue;
        }
    };

    RE::ScriptEventSourceHolder *holder = nullptr;
    ObjectLoadedSink *sink = nullptr;

    void RegisterForEvents()
    {
        if (!holder)
        {
            holder = RE::ScriptEventSourceHolder::GetSingleton();
        }

        if (sink)
        {
            holder->RemoveEventSink<RE::TESObjectLoadedEvent>(sink);
            sink = nullptr;
        }

        if (!sink)
        {
            sink = ObjectLoadedSink::GetSingleton();
        }

        holder->AddEventSink<RE::TESObjectLoadedEvent>(sink);
    }

    void ApplySeptimTexture(const std::string &path)
    {
        LOG_INFO("[SeptimTexture] Game-thread task started.");
        LOG_INFO("[SeptimTexture] Normalized texture path: '{}'", path);

        if (path.empty()) {
            LOG_ERROR("[SeptimTexture] Normalized texture path is empty.");
            return;
        }

        g_diffusePath = path;
        g_enabled = true;

        LOG_INFO("[SeptimTexture] Texture replacement enabled.");

        auto* tes = RE::TES::GetSingleton();

        if (!tes) {
            LOG_ERROR("[SeptimTexture] TES singleton unavailable.");
            return;
        }

        LOG_INFO("[SeptimTexture] Starting loaded-world reference scan.");

        std::uint32_t referenceCount = 0;
        std::uint32_t septimCount = 0;
        std::uint32_t patchedCount = 0;
        std::uint32_t unloadedCount = 0;

        tes->ForEachReference([&](RE::TESObjectREFR* a_ref)
        {
            ++referenceCount;

            if (!a_ref) {
                return RE::BSContainer::ForEachResult::kContinue;
            }

            auto* base = a_ref->GetBaseObject();

            if (base && base->GetFormID() == kGoldFormID) {
                ++septimCount;

                LOG_INFO(
                    "[SeptimTexture] Found Septim reference: {:08X}",
                    a_ref->GetFormID()
                );

                auto* root = a_ref->Get3D();

                if (!root) {
                    ++unloadedCount;

                    LOG_WARN(
                        "[SeptimTexture] Septim {:08X} has no loaded 3D.",
                        a_ref->GetFormID()
                    );

                    return RE::BSContainer::ForEachResult::kContinue;
                }

                LOG_INFO(
                    "[SeptimTexture] Patching Septim {:08X}.",
                    a_ref->GetFormID()
                );

                PatchGeometry(root);
                ++patchedCount;
            }

            return RE::BSContainer::ForEachResult::kContinue;
        });

        LOG_INFO(
            "[SeptimTexture] Scan complete. References: {}, Septims found: {}, patched: {}, unloaded: {}",
            referenceCount,
            septimCount,
            patchedCount,
            unloadedCount
        );
    }

    void SetSeptimTexture(std::string_view a_diffusePath)
    {
        LOG_INFO("[SeptimTexture] SetSeptimTexture called. Path: '{}'", a_diffusePath);

        auto *tasks = SKSE::GetTaskInterface();

        if (!tasks)
        {
            LOG_ERROR("[SeptimTexture] SKSE TaskInterface unavailable.");
            return;
        }

        if (a_diffusePath.empty())
        {
            LOG_WARN("[SeptimTexture] Diffuse texture path is empty.");
            return;
        }

        LOG_INFO("[SeptimTexture] Scheduling texture replacement task.");

        tasks->AddTask([path = NormalizePath(a_diffusePath)]()
                       { ApplySeptimTexture(path); });
    }

    void ClearSeptimTexture()
    {
        {
            std::lock_guard<std::mutex> lock(g_animationMutex);
            StopSeptimTextures();
        }

        // Newly placed coins keep the last color even after a save reload, so put the original texture back.
        // Queued, so it runs after a texture change the worker has already scheduled.
        if (auto *tasks = SKSE::GetTaskInterface())
        {
            tasks->AddTask([]()
                           {
                if (!g_originalDiffuse.empty())
                {
                    ApplySeptimTexture(g_originalDiffuse);
                }
                g_enabled = false; });
        }
    }

    void Register(sol::state &lua)
    {
        auto septim = lua.create_table();

        septim.set_function(
            "SetSeptimTexture",
            [](const std::string &a_diffusePath) -> void
            {
                SeptimTexture::SetSeptimTexture(a_diffusePath);
            });

        septim.set_function(
            "SetSeptimTextures",
            [](sol::table a_paths) -> void
            {
                std::vector<std::string> paths;

                for (const auto &pair : a_paths)
                {
                    if (pair.first.is<int>() && pair.second.is<std::string>())
                    {
                        paths.push_back(pair.second.as<std::string>());
                    }
                }

                SeptimTexture::SetSeptimTextures(paths);
            });

        septim.set_function(
            "ClearSeptimTexture",
            []() -> void
            {
                SeptimTexture::ClearSeptimTexture();
            });

        lua["Septim"] = septim;

        LOG_INFO("[SeptimTexture]: Registered SeptimTexture bindings.");
    }
}