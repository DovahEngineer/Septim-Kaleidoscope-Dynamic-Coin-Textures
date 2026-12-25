-- Verified Skyrim.esm (0x00xxxxxx) FormIDs
local FOODS = {
    { id = 0x00064B3D, name = "Sweet Roll" },
    { id = 0x00064B33, name = "Goat Cheese Wheel" },
    { id = 0x00064B34, name = "Eidar Cheese Wheel" },
    { id = 0x00064B3F, name = "Cabbage" },
    { id = 0x00064B2E, name = "Red Apple" },
    { id = 0x00064B2F, name = "Green Apple" },
    { id = 0x00064B43, name = "Apple Pie" },
    { id = 0x00065C97, name = "Bread" },
    { id = 0x000F4320, name = "Elsweyr Fondue" },
    { id = 0x000669A3, name = "Mammoth Cheese Bowl" },
    { id = 0x00034C5D, name = "Nord Mead" },
    { id = 0x000508CA, name = "Honningbrew Mead" },
    { id = 0x0002C35A, name = "Black-Briar Mead" },
    { id = 0x00064B38, name = "Honey Nut Treat" },
    { id = 0x00064B39, name = "Long Taffy Treat" },
    { id = 0x00064B3B, name = "Salmon Steak" },
    { id = 0x00064B41, name = "Potato" },
    { id = 0x00064B42, name = "Tomato" },
    { id = 0x000F431E, name = "Vegetable Soup" },
    { id = 0x000F4315, name = "Horker Stew" },
    { id = 0x000722BB, name = "Mammoth Steak" },
    { id = 0x000CADFB, name = "Spiced Beef" },
    { id = 0x00064B3E, name = "Grilled Leeks" },
    { id = 0x00057A7A, name = "Skooma" }
}

local WEAPONS = {
    { id = 0x00012EB7, name = "Iron Sword" },
    { id = 0x00013989, name = "Steel Sword" },
    { id = 0x00013991, name = "Orcish Sword" },
    { id = 0x00013999, name = "Dwarven Sword" },
    { id = 0x000139A1, name = "Elven Sword" },
    { id = 0x000139A9, name = "Glass Sword" },
    { id = 0x000139B1, name = "Ebony Sword" },
    { id = 0x000139B9, name = "Daedric Sword" },
    { id = 0x0001397E, name = "Iron Dagger" },
    { id = 0x000139B6, name = "Daedric Dagger" },
    { id = 0x000139B7, name = "Daedric Greatsword" },
    { id = 0x000139B8, name = "Daedric Mace" },
    { id = 0x000139BA, name = "Daedric War Axe" },
    { id = 0x000139B5, name = "Daedric Bow" },
    { id = 0x000139AD, name = "Ebony Bow" },
    { id = 0x0004E4EE, name = "Dawnbreaker" },
    { id = 0x000F8318, name = "Chillrend" },
    { id = 0x000240D2, name = "Mehrunes' Razor" },
    { id = 0x000233E3, name = "Mace of Molag Bal" },
    { id = 0x0002AC6F, name = "Wabbajack" },
    { id = 0x0001C4E6, name = "Wuuthrad" },
    { id = 0x0004A38F, name = "Ebony Blade" }
}

local TREASURES = {
    { id = 0x0000000F, name = "Gold" },
    { id = 0x0000000A, name = "Lockpick" },
    { id = 0x00063B47, name = "Diamond" },
    { id = 0x0006851F, name = "Flawless Diamond" },
    { id = 0x00068520, name = "Flawless Emerald" },
    { id = 0x00068522, name = "Flawless Ruby" },
    { id = 0x00068523, name = "Flawless Sapphire" },
    { id = 0x0002E4FF, name = "Grand Soul Gem (Filled)" },
    { id = 0x0002E504, name = "Black Soul Gem (Filled)" },
    { id = 0x0005AD9E, name = "Gold Ingot" },
    { id = 0x0005AD9D, name = "Ebony Ingot" },
    { id = 0x0003ADA4, name = "Dragon Bone" },
    { id = 0x0003ADA3, name = "Dragon Scale" }
}

-- Verified Skyrim.esm (0x00xxxxxx) MapMarker Reference FormIDs for MoveToFormID
local TOWNS = {
    -- Major Cities
    { id = 0x000162CE, name = "Whiterun" },
    { id = 0x0004D0F4, name = "Solitude" },
    { id = 0x00038436, name = "Windhelm" },
    { id = 0x0001C38A, name = "Markarth" },
    -- Hold Towns
    { id = 0x00017760, name = "Falkreath" },
    { id = 0x000177B0, name = "Morthal" },
    { id = 0x0001773A, name = "Dawnstar" },
    { id = 0x000177EF, name = "Winterhold" },
    -- Settlements & Villages
    { id = 0x000162A4, name = "Riverwood" },
    { id = 0x000177CC, name = "Rorikstead" },
    { id = 0x00017791, name = "Ivarstead" },
    { id = 0x00017753, name = "Dragon Bridge" },
    { id = 0x000177A1, name = "Kynesgrove" },
    { id = 0x000177D7, name = "Shor's Stone" },
    { id = 0x0001779A, name = "Karthwasten" }
}

-- Chance (0.0 to 1.0) that "Summon Mystery Item" teleports you to a random town instead
local TOWN_TELEPORT_CHANCE = 0.1

-- Combined pool for the mystery shout
local ALL_ITEMS = {}
for _, item in ipairs(FOODS) do table.insert(ALL_ITEMS, item) end
for _, item in ipairs(WEAPONS) do table.insert(ALL_ITEMS, item) end
for _, item in ipairs(TREASURES) do table.insert(ALL_ITEMS, item) end

local function SummonRandomFromList(list, label)
    local pick = list[math.random(#list)]
    print(string.format("[RandomSummon] (%s) Summoning: %s (0x%08X)", label, pick.name, pick.id))
    Player.PlaceObjectAtCrosshair(pick.id)
end

local function TeleportToRandomTown()
    local town = TOWNS[math.random(#TOWNS)]
    print(string.format("[RandomSummon] (Teleport) Moving player to: %s (0x%08X)", town.name, town.id))
    Player.MoveToFormID(town.id)
end

local function RegisterShouts()
    math.randomseed(os.time())

    -- 1. Summon Random Food
    Player.RegisterCustomShout(
        "Summon Random Food",
        "Summons a random food or drink item at your crosshair.",
        function()
            SummonRandomFromList(FOODS, "Food")
        end
    )

    -- 2. Summon Random Weapon
    Player.RegisterCustomShout(
        "Summon Random Weapon",
        "Summons a random weapon at your crosshair.",
        function()
            SummonRandomFromList(WEAPONS, "Weapon")
        end
    )

    -- 3. Summon Mystery Item (Food, Weapon, Treasure, OR Random Town Teleport)
    Player.RegisterCustomShout(
        "Summon Mystery Item",
        "Summons a random item at your crosshair—or teleports you to a random town.",
        function()
            if math.random() < TOWN_TELEPORT_CHANCE then
                TeleportToRandomTown()
            else
                SummonRandomFromList(ALL_ITEMS, "Mystery")
            end
        end
    )
end

RegisterForEvent("SaveLoaded", function()
    --RegisterShouts()
end)

RegisterForEvent("DataLoaded", function()
    RegisterShouts()
end)
