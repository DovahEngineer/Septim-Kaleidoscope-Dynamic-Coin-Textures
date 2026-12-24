#include "Player.h"

namespace Player
{
    namespace
    {
        // Skyrim's UnlockWord sets this bit. Teaching a word sets kKnown separately.
        constexpr std::uint32_t kWordUnlocked = 1u << 16;

        template <class T>
        T* Duplicate(T* source)
        {
            auto* form = source ? source->CreateDuplicateForm(false, nullptr) : nullptr;
            auto* copy = form ? form->template As<T>() : nullptr;
            if (!copy || copy == source) {
                return nullptr;
            }
            copy->formFlags |= RE::TESForm::RecordFlags::kTemporary;
            return copy;
        }

        struct Selection
        {
            bool owned{};
            bool equipped{};
            bool favorite{};
            std::vector<std::uint32_t> hotkeys;
        };

        // Hold one set of engine-owned forms per Lua mod and shout name. Dynamic
        // IDs can be reassigned on load. Check the registry before using any pointer.
        struct Entry
        {
            std::string mod;
            std::string name;
            RE::TESShout* shout{};
            RE::FormID id{};
            RE::EffectSetting* effect{};
            RE::FormID effectID{};
            std::array<RE::FormID, 3> words{};
            std::array<RE::FormID, 3> spells{};
            std::optional<sol::main_protected_function> callback;
            Selection selection;

            bool Valid() const
            {
                if (!shout || RE::TESForm::LookupByID<RE::TESShout>(id) != shout ||
                    RE::TESForm::LookupByID<RE::EffectSetting>(effectID) != effect) {
                    return false;
                }
                for (std::size_t i = 0; i < spells.size(); ++i) {
                    const auto& v = shout->variations[i];
                    if (!v.word || RE::TESForm::LookupByID<RE::TESWordOfPower>(words[i]) != v.word ||
                        !v.spell || RE::TESForm::LookupByID<RE::SpellItem>(spells[i]) != v.spell) {
                        return false;
                    }
                }
                return true;
            }

            bool Build()
            {
                auto* source = RE::TESForm::LookupByID<RE::TESShout>(0x00013E07);
                auto* baseEffect = RE::TESForm::LookupByID<RE::EffectSetting>(0x0004DBA3);
                if (!source || !baseEffect) {
                    return false;
                }
                for (auto& v : source->variations) {
                    if (!v.word || !v.spell) {
                        return false;
                    }
                }

                shout = Duplicate(source);
                effect = Duplicate(baseEffect);
                if (!shout || !effect) {
                    return false;
                }
                id = shout->GetFormID();
                effectID = effect->GetFormID();
                shout->SetFullName(name.c_str());
                shout->descriptionText.id = 0;
                shout->menuDispObject = source->menuDispObject;
                effect->SetFullName(name.c_str());
                using Flag = RE::EffectSetting::EffectSettingData::Flag;
                effect->data.flags.set(Flag::kNoDuration, Flag::kNoMagnitude, Flag::kNoArea);
                effect->data.flags.reset(Flag::kHostile, Flag::kDetrimental);
                effect->data.delivery = RE::MagicSystem::Delivery::kSelf;

                constexpr const char* labels[] = { "S", "I", "N" };
                for (std::size_t i = 0; i < spells.size(); ++i) {
                    const auto& src = source->variations[i];
                    auto& dst = shout->variations[i];
                    dst.word = Duplicate(src.word);
                    dst.spell = Duplicate(src.spell);
                    if (!dst.word || !dst.spell) {
                        return false;
                    }
                    words[i] = dst.word->GetFormID();
                    spells[i] = dst.spell->GetFormID();
                    dst.word->SetFullName(src.word->GetName());
                    dst.word->translation = src.word->translation;
                    dst.recoveryTime = 2.0f;
                    dst.spell->SetFullName(labels[i]);
                    dst.spell->descriptionText.id = 0;
                    dst.spell->data.spellType = RE::MagicSystem::SpellType::kVoicePower;
                    dst.spell->effects.clear();
                    auto* item = new RE::Effect();
                    item->baseEffect = effect;
                    dst.spell->effects.push_back(item);
                }
                return true;
            }
        };

        std::mutex mutex;
        std::uint64_t generation{};
        bool detached{};
        bool loading{};

        // These keys are stable across launches. Never serialize a dynamic FormID.
        using Key = std::pair<std::string, std::string>;
        std::map<Key, Selection> pending;
        constexpr std::uint32_t kSelection = 'SHOU';
        constexpr std::size_t kMaxRecord = 4096;

        // Construct after ModManager, so Lua references are released before its VMs.
        auto& Entries()
        {
            static std::vector<Entry> entries;
            return entries;
        }

        void Detach()
        {
            auto* player = RE::PlayerCharacter::GetSingleton();
            if (detached || !player || Entries().empty()) {
                return;
            }
            auto* base = player->GetActorBase();
            auto* list = base ? base->actorEffects : nullptr;
            auto*& power = player->GetActorRuntimeData().selectedPower;
            auto* fav = RE::MagicFavorites::GetSingleton();
            std::vector<RE::TESShout*> removed;
            for (auto& e : Entries()) {
                if (!e.Valid()) {
                    continue;
                }
                auto& s = e.selection;
                if (list && list->GetIndex(e.shout)) {
                    s.owned = true;
                    removed.push_back(e.shout);
                }
                if (power == e.shout) {
                    s.equipped = true;
                    power = nullptr;
                }
                if (fav) {
                    for (std::uint32_t i = 0; i < fav->hotkeys.size(); ++i) {
                        if (fav->hotkeys[i] == e.shout) {
                            s.hotkeys.push_back(i);
                            fav->hotkeys[i] = nullptr;
                        }
                    }
                    if (std::ranges::find(fav->spells, e.shout) != fav->spells.end()) {
                        s.favorite = true;
                        fav->RemoveFavorite(e.shout);
                    }
                }
            }
            if (!removed.empty()) {
                list->RemoveShouts(removed);
            }
            detached = true;
        }

        void ApplySelection(const Entry& e, const Selection& s, RE::PlayerCharacter* player)
        {
            auto* fav = RE::MagicFavorites::GetSingleton();
            if (s.owned && !player->HasShout(e.shout)) {
                player->AddShout(e.shout);
            }
            auto*& power = player->GetActorRuntimeData().selectedPower;
            if (s.equipped && !power) {
                power = e.shout;
            }
            if (fav && s.favorite) {
                fav->SetFavorite(e.shout);
                // An early save can have no allocated slots. Only initialize
                // the standard eight if this save actually bound a shout.
                for (auto i : s.hotkeys) {
                    if (i < 8 && i >= fav->hotkeys.size()) {
                        fav->hotkeys.resize(8, nullptr);
                    }
                    if (i < fav->hotkeys.size() && !fav->hotkeys[i]) {
                        fav->hotkeys[i] = e.shout;
                    }
                }
            }
        }

        void Restore()
        {
            if (!detached) {
                return;
            }
            detached = false;
            auto* player = RE::PlayerCharacter::GetSingleton();
            for (auto& e : Entries()) {
                auto s = std::exchange(e.selection, Selection{});
                if (!player || !e.Valid()) {
                    continue;
                }
                ApplySelection(e, s, player);
            }
        }
    }

    RE::FormID RegisterCustomShout(const std::string& mod, std::string name, std::string description,
                                    sol::protected_function callback)
    {
        auto* player = RE::PlayerCharacter::GetSingleton();
        if (!player || !callback.valid() || name.empty()) {
            return 0;
        }

        sol::main_protected_function handler(callback);
        std::scoped_lock lock(mutex);
        if (loading || detached) {
            LOG_WARN("Cannot register '{}' during a save or load", name);
            return 0;
        }
        auto& entries = Entries();
        auto it = std::ranges::find_if(entries, [&](const Entry& e) {
            return e.mod == mod && e.name == name;
        });
        if (it == entries.end() || !it->Valid()) {
            Entry entry;
            entry.name = name;
            entry.mod = mod;
            if (!entry.Build()) {
                LOG_ERROR("Cannot create custom shout '{}'", name);
                return 0;
            }
            if (it == entries.end()) {
                it = entries.insert(it, std::move(entry));
            } else {
                *it = std::move(entry);
            }
        }

        // Do not call UnlockWord on the template. The clones have no quest or
        // progression attached and must be both known and unlocked on every load.
        for (auto& v : it->shout->variations) {
            v.word->formFlags |= RE::TESForm::RecordFlags::kKnown | kWordUnlocked;
        }
        it->effect->magicItemDescription = description.c_str();
        it->callback = std::move(handler);
        if (!player->HasShout(it->shout)) {
            player->AddShout(it->shout);
        }
        if (auto saved = pending.extract(Key{mod, name})) {
            ApplySelection(*it, saved.mapped(), player);
        }
        LOG_INFO("Registered custom shout '{}' ({:08X})", name, it->id);
        return it->id;
    }

    void ForgetCustomShouts(lua_State* owner)
    {
        std::scoped_lock lock(mutex);
        for (auto& e : Entries()) {
            if (e.callback && e.callback->lua_state() == owner) {
                e.callback.reset();
            }
        }
    }

    void RegisterShoutSerialization()
    {
        auto* api = SKSE::GetSerializationInterface();
        if (!api) {
            return;
        }
        api->SetUniqueID('LLSH');
        api->SetRevertCallback([](SKSE::SerializationInterface*) {
            std::scoped_lock lock(mutex);
            pending.clear();
        });
        api->SetSaveCallback([](SKSE::SerializationInterface* out) {
            std::scoped_lock lock(mutex);
            for (const auto& e : Entries()) {
                const auto& s = e.selection;
                if (!s.owned || (!s.equipped && !s.favorite)) {
                    continue;
                }
                json data = { {"mod", e.mod}, {"name", e.name}, {"equipped", s.equipped},
                              {"favorite", s.favorite}, {"keys", s.hotkeys} };
                auto record = data.dump(-1, ' ', false, json::error_handler_t::replace);
                if (record.size() > kMaxRecord ||
                    !out->WriteRecord(kSelection, 1, record.data(), static_cast<std::uint32_t>(record.size()))) {
                    LOG_WARN("Could not save shout selection for '{}'", e.name);
                }
            }
        });
        api->SetLoadCallback([](SKSE::SerializationInterface* in) {
            std::scoped_lock lock(mutex);
            std::uint32_t type, version, size;
            while (in->GetNextRecordInfo(type, version, size)) {
                if (type != kSelection || version != 1 || size == 0 || size > kMaxRecord) {
                    continue;
                }
                std::string record(size, '\0');
                if (in->ReadRecordData(record.data(), size) != size) {
                    continue;
                }
                try {
                    const auto data = json::parse(record);
                    Key key{data.at("mod").get<std::string>(), data.at("name").get<std::string>()};
                    Selection s;
                    data.at("equipped").get_to(s.equipped);
                    data.at("favorite").get_to(s.favorite);
                    data.at("keys").get_to(s.hotkeys);
                    pending.emplace(std::move(key), std::move(s));
                } catch (const json::exception& ex) {
                    LOG_WARN("Ignoring unreadable shout selection: {}", ex.what());
                }
            }
        });
    }

    void OnSaveGame()
    {
        // SKSE sends kSaveGame before writing. Restore on the next task tick
        // unless a load has since taken ownership of the player state.
        auto* tasks = SKSE::GetTaskInterface();
        std::scoped_lock lock(mutex);
        if (!tasks || loading || detached || Entries().empty()) {
            return;
        }
        Detach();
        tasks->AddTask([token = generation] {
            std::scoped_lock guard(mutex);
            if (token == generation) {
                Restore();
            }
        });
    }

    void OnPreLoadGame()
    {
        std::scoped_lock lock(mutex);
        ++generation;
        loading = true;
        pending.clear();
        Detach();
    }

    void OnPostLoadGame(bool success)
    {
        std::scoped_lock lock(mutex);
        ++generation;
        loading = false;
        if (!success) {
            pending.clear();
            Restore();
            return;
        }
        detached = false;
        for (auto& e : Entries()) {
            e.selection = {};
            e.callback.reset();
        }
    }

    RE::BSEventNotifyControl SpellCastEventSink::ProcessEvent(
        const RE::TESSpellCastEvent* event, RE::BSTEventSource<RE::TESSpellCastEvent>*)
    {
        constexpr auto next = RE::BSEventNotifyControl::kContinue;
        if (!event || !event->object || !event->object->IsPlayerRef()) {
            return next;
        }
        const auto id = event->spell;
        std::scoped_lock lock(mutex);
        if (loading) {
            return next;
        }
        for (const auto& e : Entries()) {
            if (!e.callback || std::ranges::find(e.spells, id) == e.spells.end()) {
                continue;
            }
            if (auto* tasks = SKSE::GetTaskInterface()) {
                tasks->AddTask([id, token = generation] {
                    sol::protected_function callback;
                    {
                        std::scoped_lock guard(mutex);
                        if (generation != token) {
                            return;
                        }
                        for (const auto& entry : Entries()) {
                            if (entry.callback && std::ranges::find(entry.spells, id) != entry.spells.end() && entry.Valid()) {
                                callback = *entry.callback;
                                break;
                            }
                        }
                    }
                    if (callback.valid()) {
                        LOG_INFO("Custom shout cast (Spell FormID {:08X})", id);
                        auto result = callback();
                        if (!result.valid()) {
                            sol::error err = result;
                            LOG_ERROR("Lua shout callback error (FormID {:08X}): {}", id, err.what());
                        }
                        PlayShortMagicSound();
                    }
                });
            }
            break;
        }
        return next;
    }
} // namespace Player
