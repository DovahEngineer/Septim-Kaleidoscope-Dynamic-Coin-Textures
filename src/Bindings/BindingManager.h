
#pragma once

#include <sol/sol.hpp>

class BindingManager
{
public:
    static void Register(sol::state& lua, const std::string& mod);
};
