set_xmakever('3.0.1')

set_project('Septim-Kaleidoscope-Dynamic-Coin-Textures')

set_version(os.getenv('CLIBDT_PROJECT_VERSION') or '1.0.0')

set_languages('c++23')

add_rules('mode.debug', 'mode.release', 'mode.releasedbg')

set_policy('package.requires_lock', true)

add_requires('lua 5.4.8', {configs = {shared = false}})
add_requires('sol2 3.5.0', {configs = {includes_lua = false}})
add_requires('nlohmann_json 3.12.0')
add_requires("minhook", {configs = {shared = false}})

local shared = os.getenv('CLIBDT_COMMONLIB_SOURCE')

includes(path.join(shared, 'xmake.lua'))

target('commonlibsse-ng')
    before_config(function(target)
        local header = target:pcheaderfile('cxx')
        if header then target:pcheaderfile_set('cxx', path.absolute(header)) end
    end)
target_end()

target('Septim-Kaleidoscope-Dynamic-Coin-Textures')
    add_cxxflags("/wd4005", { tools = "cl" })
    
    add_deps('commonlibsse-ng')
    
    local runtime = 'se_ae'
    
    if has_config('skyrim_vr') then runtime = 'vr'
    elseif has_config('skyrim_ae') and not has_config('skyrim_se') then runtime = 'ae'
    elseif has_config('skyrim_se') and not has_config('skyrim_ae') then runtime = 'se' end
    
    add_rules('commonlibsse-ng.plugin', {name='Septim-Kaleidoscope-Dynamic-Coin-Textures', author='DovahEngineer', description=os.getenv('CLIBDT_PROJECT_DESCRIPTION') or "Bring a touch of enchanted fantasy to Skyrim's Septims with seven vibrant coin textures and mesmerizing kaleidoscopic color cycling, inspired by the magical world of Tamriel..", runtime=runtime})
    
    add_files('src/**.cpp')
    
    add_headerfiles('src/**.h')
    
    add_includedirs('src')

    add_packages('lua', 'sol2', 'nlohmann_json', 'minhook')
    
    for _, variable in ipairs({'CLIBDT_CLIBUTIL_SOURCE', 'CLIBDT_XBYAK_SOURCE'}) do
        local root = os.getenv(variable)
        if root and #root > 0 then
            for _, include in ipairs({root, path.join(root, 'include'), path.join(root, 'include/CLIBUtil/detail')}) do
                if os.isdir(include) then add_includedirs(include) end
            end
        end
    end
target_end()
