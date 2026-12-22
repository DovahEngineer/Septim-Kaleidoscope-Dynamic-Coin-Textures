#pragma once

#include "../../pch.h"

namespace SeptimTexture
{
    void Register(sol::state &lua);

    void SetSeptimTexture(std::string_view a_diffusePath);
    void SetSeptimTextures(const std::vector<std::string> &a_paths);
    void ClearSeptimTexture();
    void RegisterForEvents(); 
    void StopSeptimTextures();
}
