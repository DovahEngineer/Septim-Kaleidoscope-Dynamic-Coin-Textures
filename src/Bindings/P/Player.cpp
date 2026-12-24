#include "Player.h"

namespace Player
{
    void PlayShortMagicSound()
    {
        auto *player = RE::PlayerCharacter::GetSingleton();
        auto *audioManager = RE::BSAudioManager::GetSingleton();

        if (!player || !audioManager)
        {
            LOG_ERROR("[Player]: PlayShortMagicSound: Player or audio manager is null");
            return;
        }

        // Conjure Familiar
        auto *summonSpell =
            RE::TESForm::LookupByID<RE::SpellItem>(0x000640B6);

        if (!summonSpell)
        {
            LOG_ERROR("[Player]: PlayShortMagicSound: Spell not found");
            return;
        }

        for (std::size_t idx = 0; idx < summonSpell->effects.size(); ++idx)
        {
            auto *effect = summonSpell->effects[idx];

            if (!effect || !effect->baseEffect)
            {
                continue;
            }

            auto *baseEffect = effect->baseEffect;

            for (const auto &soundPair : baseEffect->effectSounds)
            {

                if (soundPair.id != RE::MagicSystem::SoundID::kRelease ||
                    !soundPair.sound ||
                    !soundPair.sound->soundDescriptor)
                {
                    continue;
                }

                RE::BSSoundHandle handle;

                const bool success = audioManager->GetSoundHandle(
                    handle,
                    soundPair.sound->soundDescriptor);

                if (!success || !handle.IsValid())
                {
                    LOG_ERROR(
                        "[Player]: PlayShortMagicSound: GetSoundHandle failed");
                    return;
                }

                if (auto *player3D = player->Get3D())
                {
                    handle.SetObjectToFollow(player3D);
                }

                handle.SetVolume(1.0f);

                if (!handle.Play())
                {
                    LOG_ERROR(
                        "[Player]: PlayShortMagicSound: Sound playback failed");
                    return;
                }

                LOG_INFO(
                    "[Player]: PlayShortMagicSound: Playing release sound from MGEF {:08X}",
                    baseEffect->GetFormID());

                return;
            }
        }

        LOG_WARN(
            "[Player]: PlayShortMagicSound: No release sound found");
    }

    void Register(sol::state &lua, const std::string &mod)
    {
        auto playerCharacter = lua.create_table();

        // Get player level
        playerCharacter.set_function(
            "GetLevel",
            []() -> std::uint16_t
            {
                auto player = RE::PlayerCharacter::GetSingleton();
                return player ? player->GetLevel() : 0;
            });

        // Set player level
        playerCharacter.set_function(
            "SetLevel",
            [](std::uint16_t level)
            {
                std::string command =
                    "player.setlevel " + std::to_string(level);

                RE::Console::ExecuteCommand(command.c_str());
            });

        // Get current health
        playerCharacter.set_function(
            "GetHealth",
            []() -> float
            {
                auto player = RE::PlayerCharacter::GetSingleton();

                return player
                           ? player->AsActorValueOwner()->GetActorValue(
                                 RE::ActorValue::kHealth)
                           : 0.0f;
            });

        // Get base health
        playerCharacter.set_function(
            "GetBaseHealth",
            []() -> float
            {
                auto player = RE::PlayerCharacter::GetSingleton();

                return player
                           ? player->AsActorValueOwner()->GetBaseActorValue(
                                 RE::ActorValue::kHealth)
                           : 0.0f;
            });

        playerCharacter.set_function(
            "GetMaxHealth",
            []() -> float
            {
                auto *player = RE::PlayerCharacter::GetSingleton();
                if (!player)
                {
                    return 0.0f;
                }

                return player->AsActorValueOwner()->GetPermanentActorValue(RE::ActorValue::kHealth) + player->GetActorValueModifier(RE::ACTOR_VALUE_MODIFIERS::kTemporary, RE::ActorValue::kHealth);
            });

        // Current Magicka
        playerCharacter.set_function("GetMagicka", []() -> float
                                     {
        auto player = RE::PlayerCharacter::GetSingleton();

        return player ? player->AsActorValueOwner()->GetActorValue(RE::ActorValue::kMagicka) : 0.0f; });

        // Base Magicka
        playerCharacter.set_function("GetBaseMagicka", []() -> float
                                     {
        auto player = RE::PlayerCharacter::GetSingleton();

        return player ? player->AsActorValueOwner()->GetBaseActorValue(RE::ActorValue::kMagicka) : 0.0f; });

        // Max Magicka
        playerCharacter.set_function("GetMaxMagicka", []() -> float
                                     {
        auto player = RE::PlayerCharacter::GetSingleton();

        if (!player) {
            return 0.0f;
        }

        return player->AsActorValueOwner()->GetPermanentActorValue(RE::ActorValue::kMagicka)
            + player->GetActorValueModifier(RE::ACTOR_VALUE_MODIFIERS::kTemporary, RE::ActorValue::kMagicka); });

        // Current Stamina
        playerCharacter.set_function("GetStamina", []() -> float
                                     {
        auto player = RE::PlayerCharacter::GetSingleton();

        return player ? player->AsActorValueOwner()->GetActorValue(RE::ActorValue::kStamina) : 0.0f; });

        // Base Stamina
        playerCharacter.set_function("GetBaseStamina", []() -> float
                                     {
        auto player = RE::PlayerCharacter::GetSingleton();

        return player ? player->AsActorValueOwner()->GetBaseActorValue(RE::ActorValue::kStamina) : 0.0f; });

        // Max Stamina (includes temporary buffs, excludes drained stamina)
        playerCharacter.set_function("GetMaxStamina", []() -> float
                                     {
        auto player = RE::PlayerCharacter::GetSingleton();

        if (!player) {
            return 0.0f;
        }

        return player->AsActorValueOwner()->GetPermanentActorValue(RE::ActorValue::kStamina)
            + player->GetActorValueModifier(RE::ACTOR_VALUE_MODIFIERS::kTemporary, RE::ActorValue::kStamina); });

        // Get Player Position
        playerCharacter.set_function(
            "GetPosition",
            []() -> std::tuple<float, float, float>
            {
                auto player = RE::PlayerCharacter::GetSingleton();

                if (!player)
                {
                    return {0.0f, 0.0f, 0.0f};
                }

                const auto position = player->GetPosition();

                return {
                    position.x,
                    position.y,
                    position.z};
            });

        // Get Angle
        playerCharacter.set_function(
            "GetAngle",
            []() -> std::tuple<float, float, float>
            {
                auto player = RE::PlayerCharacter::GetSingleton();

                if (!player)
                {
                    return {0.0f, 0.0f, 0.0f};
                }

                const auto angle = player->GetAngle();
                return {angle.x, angle.y, angle.z};
            });

        // Teleport within the same loaded area (X, Y, Z)
        // Thread-safe local teleport (X, Y, Z)
        playerCharacter.set_function(
            "SetPosition",
            [](float a_x, float a_y, float a_z) -> bool
            {
                auto *taskInterface = SKSE::GetTaskInterface();

                if (!taskInterface || !RE::PlayerCharacter::GetSingleton())
                {
                    return false;
                }

                taskInterface->AddTask([a_x, a_y, a_z]()
                                       {
                if (auto* player = RE::PlayerCharacter::GetSingleton()) {
                    player->SetPosition(RE::NiPoint3{ a_x, a_y, a_z }, true);
                } });

                return true;
            });

        // Thread-safe teleport to a target reference (by FormID) + automatic angle alignment
        playerCharacter.set_function(
            "MoveToFormID",
            [](RE::FormID a_targetFormID) -> bool
            {
                auto *taskInterface = SKSE::GetTaskInterface();

                if (!taskInterface || !RE::PlayerCharacter::GetSingleton())
                {
                    LOG_ERROR("[PlayerCharacter]: MoveToFormID: TaskInterface or PlayerCharacter is null (requested FormID: {:08X})", a_targetFormID);
                    return false;
                }

                LOG_INFO("[PlayerCharacter]: MoveToFormID: Queuing teleport to FormID {:08X}", a_targetFormID);

                taskInterface->AddTask([a_targetFormID]()
                                       {
                auto* player = RE::PlayerCharacter::GetSingleton();
                
                if (!player) {
                    LOG_ERROR("[PlayerCharacter]: MoveToFormID [Task]: PlayerCharacter became null before execution");
                    return;
                }

                auto* form = RE::TESForm::LookupByID(a_targetFormID);
                
                if (!form) {
                    LOG_ERROR("[PlayerCharacter]: MoveToFormID [Task]: FormID {:08X} does not exist", a_targetFormID);
                    return;
                }

                auto* target = form->As<RE::TESObjectREFR>();
                
                if (!target) {
                    LOG_ERROR("[PlayerCharacter]: MoveToFormID [Task]: FormID {:08X} is type {}, not a TESObjectREFR",
                        a_targetFormID, form->GetFormType());
                    return;
                }

                const auto pos = target->GetPosition();
                const auto ang = target->GetAngle();
                constexpr float radToDeg = 180.0f / 3.14159265358979323846f;

                LOG_INFO(
                    "[PlayerCharacter]: MoveToFormID [Task]: Moving player to {:08X} ('{}') | Pos: ({:.2f}, {:.2f}, {:.2f}) | Angle (deg): ({:.2f}, {:.2f}, {:.2f})",
                    a_targetFormID,
                    target->GetName(),
                    pos.x, pos.y, pos.z,
                    ang.x * radToDeg, ang.y * radToDeg, ang.z * radToDeg);

                player->MoveTo(target);
                player->SetAngle(ang); });

                return true;
            });

        // Thread-safe angle setter (accepts degrees from Lua)
        playerCharacter.set_function(
            "SetAngle",
            [](float a_pitchDeg, float a_rollDeg, float a_yawDeg) -> bool
            {
                auto *taskInterface = SKSE::GetTaskInterface();

                if (!taskInterface || !RE::PlayerCharacter::GetSingleton())
                {
                    LOG_ERROR("[PlayerCharacter]: SetAngle: TaskInterface or PlayerCharacter is null");

                    return false;
                }

                constexpr float degToRad = 3.14159265358979323846f / 180.0f;

                RE::NiPoint3 radians{
                    a_pitchDeg * degToRad,
                    a_rollDeg * degToRad,
                    a_yawDeg * degToRad};

                LOG_INFO(
                    "[PlayerCharacter]: SetAngle: Queuing angle change -> Deg: ({:.2f}, {:.2f}, {:.2f}) | Rad: ({:.4f}, {:.4f}, {:.4f})",
                    a_pitchDeg, a_rollDeg, a_yawDeg,
                    radians.x, radians.y, radians.z);

                taskInterface->AddTask([radians, a_pitchDeg, a_rollDeg, a_yawDeg]()
                                       {
                auto* player = RE::PlayerCharacter::GetSingleton();

                if (!player) {
                    LOG_ERROR("SetAngle [Task]: PlayerCharacter became null before execution");
                    return;
                }

                player->SetAngle(radians);
                
                LOG_ERROR("[PlayerCharacter]: SetAngle [Task]: Applied angle ({:.2f}, {:.2f}, {:.2f}) deg to player",
                    a_pitchDeg, a_rollDeg, a_yawDeg); });

                return true;
            });

        // Get player name
        playerCharacter.set_function(
            "GetName",
            []() -> std::string
            {
                auto player = RE::PlayerCharacter::GetSingleton();

                if (!player || !player->GetName())
                {
                    return {};
                }

                return player->GetName();
            });

        // Get player race (display name)
        playerCharacter.set_function(
            "GetRace",
            []() -> std::string
            {
                auto player = RE::PlayerCharacter::GetSingleton();

                if (!player)
                {
                    return {};
                }

                auto race = player->GetRace();

                if (!race || !race->GetName())
                {
                    return {};
                }

                return race->GetName();
            });

        // Returns a Lua array (1-indexed table) of all items in the player's inventory
        playerCharacter.set_function(
            "GetInventory",
            [](sol::this_state a_luaState) -> sol::table
            {
                sol::state_view lua(a_luaState);
                sol::table inventoryList = lua.create_table();

                auto *player = RE::PlayerCharacter::GetSingleton();
                if (!player)
                {
                    LOG_ERROR("[PlayerCharacter]: GetInventory: PlayerCharacter is null");
                    return inventoryList;
                }

                // GetInventory() returns std::map<RE::TESBoundObject*, std::pair<std::int32_t, std::unique_ptr<RE::InventoryEntryData>>>
                auto inv = player->GetInventory([](RE::TESBoundObject &a_object)
                                                {
                // Optional filter: skip non-playable items (e.g., hidden skin/unarmed tokens)
                return a_object.GetPlayable(); });

                int index = 1;
                for (const auto &[item, invData] : inv)
                {
                    const auto &[count, entry] = invData;
                    if (!item || count <= 0)
                    {
                        continue;
                    }

                    sol::table itemEntry = lua.create_table();
                    itemEntry["name"] = item->GetName();
                    itemEntry["formID"] = item->GetFormID();
                    itemEntry["count"] = count;
                    itemEntry["equipped"] = entry ? entry->IsWorn() : false;

                    inventoryList[index++] = itemEntry;
                }

                LOG_ERROR("[PlayerCharacter]: GetInventory: Listed {} playable items", index - 1);
                return inventoryList;
            });

        // Lua: Player.RegisterCustomShout("Name", "Description", onCast [, onCreated(formID)])
        playerCharacter.set_function(
            "RegisterCustomShout",
            [mod](std::string a_name,
                  std::string a_description,
                  sol::protected_function a_onCast,
                  sol::optional<sol::protected_function> a_onCreated) -> bool
            {
                const RE::FormID id = RegisterCustomShout(mod, std::move(a_name), std::move(a_description), std::move(a_onCast));

                if (a_onCreated && a_onCreated->valid())
                {
                    auto result = (*a_onCreated)(id);
                    if (!result.valid())
                    {
                        sol::error err = result;
                        LOG_ERROR("[PlayerCharacter]: RegisterCustomShout onCreated error: {}", err.what());
                    }
                }

                return id != 0;
            });

        // Same shout, but returns the FormID directly
        playerCharacter.set_function(
            "RegisterCustomShoutEx",
            [mod](std::string a_name, std::string a_description, sol::protected_function a_onCast) -> RE::FormID
            {
                return RegisterCustomShout(mod, std::move(a_name), std::move(a_description), std::move(a_onCast));
            });

        // Spawns a container (RE::TESObjectCONT) at the player's crosshair hit point
        playerCharacter.set_function(
            "PlaceObjectAtCrosshair",
            [](sol::optional<RE::FormID> a_containerFormID) -> bool
            {
                LOG_INFO("[Player]: PlaceObjectAtCrosshair: Called");

                auto *taskInterface = SKSE::GetTaskInterface();
                if (!taskInterface || !RE::PlayerCharacter::GetSingleton())
                {
                    SKSE::log::error("[Player]: PlaceObjectAtCrosshair: TaskInterface or PlayerCharacter is null");
                    return false;
                }

                // Default to standard wooden chest (0x00023770) if no FormID is passed from Lua
                const RE::FormID formID = a_containerFormID.value_or(0x00023770);

                taskInterface->AddTask([formID]()
                                       {
                auto* player = RE::PlayerCharacter::GetSingleton();
                auto* dataHandler = RE::TESDataHandler::GetSingleton();
                if (!player || !dataHandler) {
                    return;
                }

                auto* containerBase = RE::TESForm::LookupByID<RE::TESBoundObject>(formID);

                if (!containerBase) {
                    LOG_ERROR("[Player]: PlaceObjectAtCrosshair: FormID {:08X} is not a valid TESObjectCONT", formID);
                    return;
                }

                auto* cell = player->GetParentCell();
                auto* worldspace = player->GetWorldspace();

                if (!cell) {
                    LOG_ERROR("[Player]: PlaceObjectAtCrosshair: Player parent cell is null");
                    return;
                }

                RE::NiPoint3 spawnPos = player->GetPosition();
                bool foundHit = false;

                // Cast a Havok ray straight from the active camera center (works in 1st and 3rd person)
                if (auto* playerCam = RE::PlayerCamera::GetSingleton(); playerCam && playerCam->cameraRoot) {
                    const auto& camWorld = playerCam->cameraRoot->world;
                    const RE::NiPoint3 rayStart = camWorld.translate;

                    // Column 1 (Y-axis) of NiMatrix3 is the forward look vector in Skyrim
                    const RE::NiPoint3 rayDir{
                        camWorld.rotate.entry[0][1],
                        camWorld.rotate.entry[1][1],
                        camWorld.rotate.entry[2][1]
                    };

                    constexpr float maxReach = 1000.0f; // ~14 meters

                    if (auto* bhkWorld = cell->GetbhkWorld()) {
                        RE::bhkPickData pickData;
                        const float worldScale = RE::bhkWorld::GetWorldScale();

                        pickData.rayInput.from = rayStart * worldScale;
                        pickData.rayInput.to = (rayStart + rayDir * maxReach) * worldScale;

                        // Ignore the player's own collision group so 3rd-person rays don't hit your back
                        if (auto* charController = player->GetCharController()) {
                            RE::CFilter filterInfo{};
                            charController->GetCollisionFilterInfo(filterInfo);
                            pickData.rayInput.filterInfo.filter =
                                (filterInfo.filter & 0xFFFF0000) | static_cast<std::uint32_t>(RE::COL_LAYER::kLOS);
                        }

                        if (bhkWorld->PickObject(pickData) && pickData.rayOutput.HasHit()) {
                            spawnPos = rayStart + rayDir * (maxReach * pickData.rayOutput.hitFraction);
                            foundHit = true;
                        }
                    }

                    // Fallback if aiming at the sky or beyond maxReach: place 200 units straight ahead
                    if (!foundHit) {
                        RE::NiPoint3 flatForward{ rayDir.x, rayDir.y, 0.0f };
                        if (flatForward.Unitize() > 0.0f) {
                            spawnPos = player->GetPosition() + flatForward * 200.0f;
                        }
                    }
                }

                spawnPos.z += 2.0;

                // Face the front of the container toward the player
                constexpr float pi = 3.14159265358979323846f;
                const RE::NiPoint3 spawnRot{ 0.0f, 0.0f, player->GetAngleZ() + pi };

                auto handle = dataHandler->CreateReferenceAtLocation(
                    containerBase,
                    spawnPos,
                    spawnRot,
                    cell,
                    worldspace,
                    nullptr,    // a_alreadyCreatedRef
                    nullptr,    // a_primitive
                    {},         // a_linkedRoomRefHandle
                    true,       // a_forcePersist
                    false       // a_arg11 (initially disabled = false)
                );

                if (auto ref = handle.get()) {
                    LOG_INFO(
                        "[Player]: PlaceObjectAtCrosshair: Spawned {:08X} (RefID {:08X}) at ({:.2f}, {:.2f}, {:.2f})",
                        formID, ref->GetFormID(), spawnPos.x, spawnPos.y, spawnPos.z);
                } else {
                    LOG_ERROR("[Player]: PlaceObjectAtCrosshair: CreateReferenceAtLocation failed");
                } });

                return true;
            });

        lua["Player"] = playerCharacter;

        LOG_INFO("[Player]: Registered PlayerCharacter bindings.");
    }
} // namespace Player
