#pragma once

#include "../../pch.h"

namespace Player
{
    void RegisterShoutSerialization();
    void OnSaveGame();
    void OnPreLoadGame();
    void OnPostLoadGame(bool success);
    void ForgetCustomShouts(lua_State* owner);
    RE::FormID RegisterCustomShout(const std::string& mod, std::string name, std::string description, sol::protected_function callback);

    void PlayShortMagicSound();
    void Register(sol::state& lua, const std::string& mod);

    class SpellCastEventSink : public RE::BSTEventSink<RE::TESSpellCastEvent>
    {
    public:
        static SpellCastEventSink* GetSingleton()
        {
            static SpellCastEventSink singleton;
            return &singleton;
        }

        RE::BSEventNotifyControl ProcessEvent(
            const RE::TESSpellCastEvent* event,
            RE::BSTEventSource<RE::TESSpellCastEvent>*) override;
    };
} // namespace Player
