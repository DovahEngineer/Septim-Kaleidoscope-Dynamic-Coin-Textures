
#include "pch.h"

#include "P/Player.h"
#include "S/SeptimTexture.h"

#include "BindingManager.h"

void BindingManager::Register(sol::state& lua, const std::string& mod)
{
    Player::Register(lua, mod);
    SeptimTexture::Register(lua);

    LOG_INFO("[BindingManager]: Bindings registered successfully.");
}
