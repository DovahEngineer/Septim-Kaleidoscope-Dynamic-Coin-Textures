#pragma once

#include "../../pch.h"

namespace Player
{
    struct CustomShoutEntry
    {
        RE::TESShout *shout{nullptr};
        bool wasEquippedBeforeSave{false};
    };

    inline std::mutex g_shoutCallbacksMutex;
    inline std::unordered_map<RE::FormID, sol::protected_function> g_shoutSpellCallbacks;

    inline std::mutex g_customShoutsMutex;
    inline std::vector<CustomShoutEntry> g_customShouts;

    void RemoveShoutFromActor(RE::Actor *a_actor, RE::TESShout *a_shout);

    void OnPreSaveGame();
    void OnPostSaveGame();
    void ClearCustomShoutsOnLoad();

    void PlayShortMagicSound();
    void Register(sol::state &lua);

    // Event sink that catches when the player casts any spell or shout word
    class SpellCastEventSink : public RE::BSTEventSink<RE::TESSpellCastEvent>
    {
    public:
        static SpellCastEventSink *GetSingleton()
        {
            static SpellCastEventSink singleton;
            return &singleton;
        }

        RE::BSEventNotifyControl ProcessEvent(
            const RE::TESSpellCastEvent *a_event,
            RE::BSTEventSource<RE::TESSpellCastEvent> *) override
        {
            if (!a_event || !a_event->object || !a_event->object->IsPlayerRef())
            {
                return RE::BSEventNotifyControl::kContinue;
            }

            sol::protected_function callback;
            const RE::FormID spellID = a_event->spell;

            {
                std::scoped_lock lock(g_shoutCallbacksMutex);
                auto it = g_shoutSpellCallbacks.find(spellID);
                if (it == g_shoutSpellCallbacks.end() || !it->second.valid())
                {
                    return RE::BSEventNotifyControl::kContinue;
                }
                callback = it->second; // Copy under lock, release lock before queuing task
            }

            LOG_INFO("SpellCastEventSink: Custom shout cast (Spell FormID {:08X})", spellID);

            if (auto *taskInterface = SKSE::GetTaskInterface())
            {
                taskInterface->AddTask([callback, spellID]()
                                       {
                    if (callback.valid())
                    {
                        auto result = callback();
                        if (!result.valid())
                        {
                            sol::error err = result;
                            LOG_ERROR("Lua shout callback error (FormID {:08X}): {}", spellID, err.what());
                        }
                    }

                    PlayShortMagicSound(); });
            }

            return RE::BSEventNotifyControl::kContinue;
        }
    };

    inline RE::ScriptEventSourceHolder *holder = nullptr;
    inline SpellCastEventSink *sink = nullptr;

    inline void RegisterForEvents()
    {
        g_customShouts.clear();
        g_shoutSpellCallbacks.clear();

        if (!holder)
        {
            holder = RE::ScriptEventSourceHolder::GetSingleton();
        }

        if (sink)
        {
            holder->RemoveEventSink<RE::TESSpellCastEvent>(sink);
            sink = nullptr;
        }

        if (!sink)
        {
            sink = SpellCastEventSink::GetSingleton();
        }

        holder->AddEventSink<RE::TESSpellCastEvent>(sink);
    }
} // namespace Player
