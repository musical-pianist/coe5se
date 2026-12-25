---@meta
-- CoE5SE Lua API definitions and editor hover notes for LuaLS (VS Code / Cursor), in two files.
-- coe5.lua, this file: how scripts run, the cheat sheet, the game's words and numbers, the sites
-- to wrap and observe, and the game values coe5.get and coe5.set take.
-- coe5_calls.lua: every coe5.* call, with the tables they take and return.
-- CoE5SE never executes either file: it runs only <ModName>.lua, <ModName>_commands.lua, and
-- files they load with require(). Place both beside your script for autocomplete and hover
-- documentation.
--
-- ================================================================================================
-- 1. Script files and load order
-- ================================================================================================
-- Only enabled mods run scripts.
-- - <ModName>_commands.lua loads first, before the startup mod pass reads any mod content,
--   in the same Lua state as <ModName>.lua. Keep coe5.addModCommand and command/event hooks
--   (coe5.alterCommand, coe5.alterCommandAfter, coe5.alterEventTrigger, coe5.alterEventAction)
--   here.
--   While it loads, only those calls plus coe5.log are allowed on coe5.*; any other coe5.*
--   call returns nil (lua_refused reason=commands_file). require, print, warn, and standard
--   Lua libraries work normally. If _commands.lua errors, <ModName>.lua does not load.
-- - <ModName>.lua loads on the first main menu frame after all DLLs start, and runs its
--   top-level code once. It sees globals defined by _commands.lua, and
--   require("<ModName>_commands") returns that file's return value.
--
-- ================================================================================================
-- 2. Sandbox, logging, and limits
-- ================================================================================================
-- Libraries: Lua 5.5 base (without load, dofile, loadfile, or collectgarbage; with CoE5SE's
-- sandboxed require, print, and xpcall), plus string, table, math, utf8, and coroutine.
-- There is no io, os, package, or debug. File access is limited to require() inside your
-- mod folder, per-mod INI files (coe5.readIni, writeIni, listIni, deleteIni), and
-- coe5.saveNewMod (writes a new mod folder into the mods directory).
--
-- Logging: coe5.log and print write lua_log / lua_print lines to coe5mod.log while CoE5SE's
-- "Enable copious logs" (script_log) setting is enabled (off by default). warn writes
-- lua_warning unless disabled with warn("@off"). CoE5SE lifecycle and error lines
-- (lua_script_loaded, lua_error, lua_refused) are always written. While CoE5SE's "Console"
-- setting is on, lua_refused and script-stopping errors also appear in the CoE5SE Console,
-- and print / coe5.log from a console line always show there regardless of script_log.
--
-- Step budget: Each outermost call into a script gets 20,000,000 Lua steps, counting
-- resumed coroutines, __gc finalizers, library loops (table.move, concat, unpack, sort,
-- insert, remove; string.find, match, gmatch, gsub at 1 step per element/byte/step), and
-- 10,000 steps per coe5.routeCost call. Inside a long call, the budget resets at coe5.ui.wait
-- and coe5.ui.nameBox, at next() if a frame passed while it ran, and at a nested call after
-- a frame passed. Exceeding the budget stops the script permanently
-- (lua_refused reason=step_limit); pcall, xpcall, __close, and coroutines cannot catch it.
-- Lines run in the CoE5SE Console get a separate 20,000,000-step budget: an error, step
-- limit, or memory refusal stops only that console line, never the mod state it ran in.
--
-- Memory cap: 1.5 GB per script (stops that script with memory_cap), 6 GB across all
-- scripts combined (stops the script holding the most memory with memory_total).
-- Calling coe5.* outside a script callback (such as in a __gc finalizer while CoE5SE closes
-- a stopped script) returns nil (reason=not_running).
--
-- ================================================================================================
-- 3. Battle and LAN determinism
-- ================================================================================================
-- Battles run on the host (or in single player) and are refought identically in replays:
-- - Inside a wrap or observer of any site that fires while a battle's rounds run
--   (excluding draw and screen sites),
--   math.random uses a seed derived from the battle and mod name, math.randomseed is
--   ignored, and pairs()/next() iterate keys in deterministic sorted order: numbers,
--   strings, false, true, then table/function/userdata keys in unspecified order
--   (logged as lua_battle_pairs_unordered).
-- - During a battle replay, coe5.gameData and coe5.playerData hold their pre-battle
--   snapshot and restore when the replay ends.
-- - In a LAN game, content scripts share a deterministic math.random seed per load phase,
--   and string keys iterate in the same order on every machine for identical inserts.
--
-- ================================================================================================
-- 4. Refusals and errors
-- ================================================================================================
-- Refusals return false, nil, or coe5.message.notAdded (noted per function) and write
-- api_refused or lua_refused with reason=<word> to coe5mod.log. Search for "_refused".
--
-- Errors (wrong argument type, unknown name, read-only write, step limit) log lua_error
-- and stop the script until the game restarts, the mod is toggled off and on, a LAN game
-- starts, or the next LAN turn/month rebuilds a stopped script.
-- Stopped wraps pass calls on to next (so other mods' wraps still run; a wrap that errors
-- returns whatever next() returned). An active outer call finishes without adding callbacks
-- (reason=script_stopped), and setupAutomated is cleared. Wrap risky code in pcall (only
-- step_limit, memory_cap, and memory_total cannot be caught). Tracebacks report
-- <ModName>.lua:<line> (or subfolder/file.lua:<line>), never full disk paths.
--
-- Buttons, Game Menu lines, and wraps grow dynamically with no fixed cap.
--
-- ================================================================================================
-- 5. Cheat sheet
-- ================================================================================================
--
-- -- Files, settings, and logging --
--   Require a file in mod folder   local safety = require("gatherer.safety")   (gatherer/safety.lua)
--   Log a line                     coe5.log("hello")
--   Read a .c5se setting           coe5.setting("welcome")   (on/off: bool; choice: 0-based index; key: key code)
--   Translate text                 coe5.translate("Rolled %d of %d")   (uses language blocks; falls back to input)
--   Read / write mod INI file      coe5.writeIni("last", {Player1 = {Class = 3}}), coe5.readIni("last").Player1.Class
--   Copy text to clipboard         coe5.copyText("newweapon \"Laser\"\n")
--   Save text as a new mod         coe5.saveNewMod("My Laser", "newweapon \"Laser\"\ndmg 12\n")
--   Measure elapsed time (ms)      local startMs = coe5.get("ticksMs") ... coe5.get("ticksMs") - startMs
--   Filter engine trace lines      coe5.set("traceLevel", 2); coe5.keepTraceLines({"ailog", "aiship"})
--
-- -- Hooking, game values, and LAN state --
--   Wrap a game call               coe5.wrap("PLAY_GAME_NEW_WORLD", function(next, mode) return next(mode) end)
--   Wrap outside other scripts     coe5.wrap("PLAY_GAME_NEW_WORLD", function(next, mode) return next(mode) end, 100)
--   Check which wraps changed it   coe5.wrap("AI_CONQUER", function(next, commander, battleStrength) local score, x, y = next(commander, battleStrength) for _, change in ipairs(coe5.changedBy()) do coe5.log(change.mod) end return score, x, y end, 2000000000)
--   Observe a game call            coe5.observe("MONTH_START", nil, function(result, kind, text) coe5.log(coe5.turn()) end)
--   Read / write a game value      coe5.get("society"), coe5.set("society", 3)
--   Read a player slot value       coe5.get("playerName", 0)
--   Add 10 Gold to a player        coe5.set("playerResource", player, 0, coe5.get("playerResource", player, 0) + 10)
--   Named game constants           coe5.controller.human, coe5.gameOverMode.plain, ... (tables at bottom of file)
--   Check LAN role and active seat coe5.netRole() == coe5.net.client; coe5.localPlayer()   (nil while waiting)
--   Persistent game state          coe5.gameData.count = (coe5.gameData.count or 0) + 1   (saved in saves and sent on LAN turns)
--   Per-player persistent state    coe5.playerData[coe5.localPlayer()].asked = true   (LAN client writes reach host)
--
-- -- Menus, messages, hotkeys, and UI --
--   Add a main menu button         coe5.addMainMenuButton("My Mod", openScreen)
--   Add a button after Mods        coe5.addMainMenuButton("My Mod", openScreen, coe5.mainMenu.mods)
--   Hide the Read Tip button       coe5.hideMainMenuButton(coe5.mainMenu.readTip, function() return true end)
--   Add a Game Menu line           coe5.addGameMenuLine{label = "Resign now", onClick = function() return coe5.gameMenu.resign end}
--   Add a line under Settings      coe5.addGameMenuLine{label = "My Options", onClick = openOptions, section = coe5.gameMenuSection.settings}
--   Add a line in a custom section coe5.addGameMenuLine{label = "Resources", onClick = openResources, section = "Cheats"}
--   Restart into a new game        coe5.restartGame()   (inside a Game Menu line's onClick)
--   Pick and load a save           coe5.loadGame()      (inside a Game Menu line's onClick)
--   Add a Mod Settings screen      coe5.addScreen("Open My Mod", openScreen)
--   Rebind a vanilla key           coe5.rebindKey(coe5.keyAction.mapEndTurn, string.byte("k"))
--   Send a Messages entry          coe5.sendMessage(coe5.message.everyHuman, "Hello", "Welcome back.")
--   A message with a Go to         coe5.sendMessage(player, "A Hero", "Squint has risen.", {unit = unit})   (selects a commander's)
--   Show a blocking message box    coe5.showMessageBox("Sealed Gate", "The gate is sealed.")   (human turn only)
--   Post World News                coe5.worldNews("The Ring has been found")
--   Prompt for a map square        local x, y = coe5.chooseLocation("Where shall the Ring go?", player, startX, startY, 0)
--   Prompt yes / no                if coe5.confirm("Destroy the Ring?") then ... end
--   Prompt for a number            local tribute = coe5.numberBox("Tribute", "How much gold?")
--   Open a vanilla screen          coe5.openPlaneInfo(4), coe5.openRitualScreen(unit)
--   Build a custom screen          coe5.ui.screenBegin("My Mod") ... coe5.ui.wait()
--   Draw a table row               coe5.ui.rowBegin(30, 400, 0.6, 0.5, 0.2, 0.4) coe5.ui.text(30, "Hermann") coe5.ui.columnX(200) coe5.ui.text(30, "275 (+54)") coe5.ui.rowEnd()
--   Draw a button                  coe5.ui.button(32, "Generate", 300, 28, 0.16, 0.38, 0.66)
--   Draw a resource icon in a row  coe5.ui.rowBegin(31, 400) coe5.ui.resourceIcon(31, 0) coe5.ui.tooltip("Gold") coe5.ui.text(31, "275") coe5.ui.rowEnd()
--   Draw a monster sprite row      coe5.ui.monsterRow(20, coe5.findMonster("Spearman"), "Spearman", "Recruit")
--   Read text input on a screen    coe5.ui.setTextFocus(true) each frame, then coe5.ui.takeTextEvents().events
--   Add a commander order line     coe5.addCommanderLine{label = "Rally", icon = 0x75, onClick = function() local commander = coe5.get("selectedCommander") end}
--   Add a map editor toolbox line  local id = coe5.addMapEditorLine{label = "Show grid", onClick = function() on = true end}
--   Draw over the map editor       coe5.wrap("MAP_EDITOR_DRAW", function(next) local view = coe5.mapView() coe5.ui.drawLine(view.originX, 0, view.originX, 600, 1, 1, 1, 0.3) return next() end)
--   Draw over the world map        coe5.wrap("MAP_DRAW", function(next) coe5.ui.drawRect(10, 400, 200, 60, 0, 0, 0, 0.6) coe5.ui.drawText(16, 440, 12, "Hermann", 1, 1, 1, 1) return next() end)   (Windows)
--   Draw a resource icon on map    coe5.wrap("MAP_DRAW", function(next) coe5.ui.drawResourceIcon(16, 420, 12, 5) coe5.ui.drawText(30, 420, 12, "31", 1, 1, 1, 1) return next() end)   (Windows)
--   Read hovered map square        coe5.get("mapPointerX"), coe5.get("mapPointerY")   (in MAP_SCREEN_WAIT after next)
--   Consume a map click            coe5.set("mouseButtons", 0)   (in MAP_SCREEN_WAIT after next)
--   Click custom map overlay text  coe5.wrap("MAP_SCREEN_WAIT", function(next, block, mode) local id = next(block, mode) local x, y = coe5.get("uiPointerX"), coe5.get("uiPointerY") if coe5.get("mouseButtons") == 1 and x >= 10 and x < 240 and y >= 300 and y < 336 then coe5.set("mouseButtons", 0) return 0 end return id end)   (Windows)
--   End a turn from a script       coe5.wrap("MAP_SCREEN_WAIT", function(next, block, mode) local id = next(block, mode) if skipping then return coe5.mapAction.endTurn end return id end)
--   Close the Messages screen      coe5.wrap("MESSAGES_WAIT", function(next, block, mode) if skipping then return coe5.box.messagesOk end return next(block, mode) end)
--   Dismiss End Turn Warning       coe5.wrap("MESSAGE_BOX_WAIT", function(next, block, mode) if skipping and coe5.get("messageBoxText"):find("AP left") then return coe5.box.firstButton end return next(block, mode) end)   (Windows)
--   Override top bar income text   coe5.wrap("TOP_BAR_INCOME", function(next, player, resource, income) next(player, resource, income) return coe5.get("playerAiIncome", player, resource) end)   (Windows)
--   Wrap square panel icons        coe5.wrap("SQUARE_PANEL_LINE_BREAK", function(next, right, limit, line) next(right, limit, line) return line < 3 and 1 or 0 end)
--
-- -- World, planes, portals, and events --
--   Edit squares during world gen  coe5.wrap("PLAY_GAME_NEW_WORLD", function(next, mode) local result = next(mode) coe5.set("squareTerrain", x, y, terrain) coe5.set("squareName", x, y, "Old Tower") return result end)
--   Skip random terrain decoration coe5.wrap("GEN_DECORATE_SQUARE", function(next, x, y) if coe5.get("squareTerrain", x, y) ~= terrain then next(x, y) end end)
--   Check square plane and portals coe5.get("squarePlane", x, y), coe5.get("squarePortal", x, y), coe5.portalExits(x, y)
--   Block a portal crossing        coe5.onPortalCrossing(function(crossing) if crossing.portal == 1234 then return false end end)   (humans, AI, and routes)
--   Same spot on another plane     coe5.planeSameSpot(2, x, y)
--   Tint a plane's map             coe5.setPlaneTint("Inferno", 1, 0.5, 0, 0.2), coe5.clearPlaneTint("Inferno"); local red, green, blue, strength = coe5.get("planeTint", 4)
--   Reveal the map for a turn      coe5.revealMap(coe5.get("activePlayer"))   (one plane: coe5.revealMap(player, coe5.planeIndex("Inferno")))
--   Center the camera on a square  coe5.centerMap(x, y)   (switches plane too)
--   Disable random world events    coe5.setRandomEventsOff{"meteor", "drought"}; local off = coe5.randomEventsOff()
--   Queue a world event at turn end coe5.queueGameEvent("drought")   (coe5.gameEvents() lists names)
--   Run a mod event immediately    local event = coe5.modEvents()[1]; coe5.runModEvent(1)   (squareevent: coe5.runModEvent(index, x, y))
--   Keep a Seven Seal from breaking coe5.wrap("SEAL_BREAK", function(next, slot, seal) if seal ~= 3 then return next(slot, seal) end coe5.set("eventVar", 300, 1) end)
--   Replace a seal's monthly event coe5.wrap("SEAL_EVENT", function(next, slot, seal) if seal ~= 3 then return next(slot, seal) end coe5.set("eventVar", 300, 1) end)
--   Configure custom terrain art   coe5.setTerrainArt{terrain = "Dungeon Wall", ground = "Cave Wall", picture = "./wall.tga"}   (at load)
--   Give forests a mod's trees     coe5.setSpritePack("Fangorn", "./fangorn/"); coe5.setTerrainScatter("Forest", {{pack = "Fangorn", count = 40, size = 50}})   (at load)
--   Make a terrain a forest        coe5.setTerrainForest(593, {fullforest = true})   (at load)
--   Add a battle map for a terrain coe5.addBattleMap{file = "./maps/moria_halls.coem", terrains = {"Moria Deeps"}, weight = 20}   (at load)
--   Set terrain battle scatter     coe5.setBattleScatter{terrain = "Moria Deeps", objects = {{"Mithril Vein", 20}}}   (at load)
--   Add a decked vehicle           coe5.addTransport{monster = "War Wagon", battlemap = "./maps/wagon.coem", heart = "Wagon Driver Seat"}   (at load)
--   Add a site-carrying vehicle    coe5.addTransport{monster = "Sky Galleon", terrain = "Port"}   (at load)
--   Add a land/air carrier         coe5.addTransport{monster = "Sky Galleon", land = true, air = true}   (at load)
--   Add an independent faction     coe5.addFaction{name = "Ash Court", like = "Inferno", home = "Ash Plane", color = {0.8, 0.3, 0}}   (at load; coe5.factionPlayer("Ash Court") in play)
--
-- -- Units, commanders, rituals, and ceremonies --
--   Spawn a unit on a square       coe5.spawnUnit(player, coe5.monsterVariant(coe5.findMonster("Spearman")), x, y)
--   Teleport a commander's army    coe5.teleportCommander(commander, x, y)   (coe5.mayEnterSquare(commander, x, y) checks walkability)
--   Apply a custom affliction      coe5.giveAffliction(unit, "Chestburster Embryo")   (newaffliction in .c5m)
--   Get a commander's square       local unit = coe5.get("commanderUnit", commander); coe5.get("unitX", unit), coe5.get("unitY", unit)
--   Get a unit's commander         coe5.get("unitCommander", unit)   (-1 for none)
--   Walk every unit on a square    for _, unit in ipairs(coe5.squareUnits(x, y)) do local strength = coe5.get("unitBattleStrength", coe5.get("unitOwner", unit), unit) end
--   Check unit visibility          coe5.get("unitVisibleTo", unit, player)   (stealth, invisibility, spiritsight; squareSeen for fog)
--   List armies visible to player  for _, army in ipairs(coe5.armies(player)) do coe5.log(army.x .. "," .. army.y .. " " .. army.owner .. " " .. army.units) end
--   Check flying / sea movement    coe5.get("monsterMoveFlags", coe5.get("unitMonster", unit)) & 1 ~= 0; coe5.get("commanderMoveFlags", commander) & 192 ~= 0   (unitMoveFlags adds items)
--   Read ability by mod command    coe5.get("monsterAbility", monster, "aihold"), coe5.get("unitAbility", unit, "mr")
--   Read class recruits            coe5.get("classRecruitName", coe5.get("playerClass", player), 0)   (nil past last)
--   Read a commander's rituals     coe5.get("commanderRitual", commander, 0), coe5.get("ritualString", ritual, 0)   (nil past last)
--   Read ritual costs and effects  coe5.get("ritualCostType", ritual, 0), coe5.get("ritualTerrainName", ritual), coe5.get("ritualEffect", ritual, 0)
--   Check if caster can pay cost   coe5.get("commanderCostOnHand", commander, coe5.get("ritualCostType", ritual, 0)) >= amount
--   Read caster ritual level       coe5.get("commanderRitualLevel", commander)   (school: commanderRitualSchool)
--   Check terrain income / match   coe5.get("terrainIncome", coe5.get("squareTerrain", x, y), 3); coe5.terrainMatch(coe5.get("ritualTerrain", ritual), x, y)
--   Modify square library level    coe5.get("squareLibraryLevel", x, y); coe5.wrap("SQUARE_LIBRARY_LEVEL", function(next, player, x, y) return next(player, x, y) + 1 end)
--   Treat a square as water        coe5.wrap("SQUARE_WATERLIKE", function(next, x, y) return next(x, y) or (x == 12 and y == 30) end)
--   Check if commander pressed Space coe5.get("commanderDone", commander)
--   Block or extend a ceremony     coe5.wrap("CEREMONY_PERFORM", function(next, ceremony, commander, target) if coe5.get("ceremonyName", ceremony) ~= "Call the Inquisition" then next(ceremony, commander, target) end end)
--   Change a ceremony's cost       coe5.wrap("CEREMONY_COSTS", function(next, commander) next(commander) coe5.set("ceremonyCost", ceremony, 30) end)   (match ceremony via ceremonyName)
--
-- -- Battles and AI --
--   Read unit battle coordinates   coe5.get("unitBattleX", unit), coe5.get("unitBattleY", unit)
--   Aim an attack at a battle cell coe5.wrap("BATTLE_TARGET_CELL", function(next, unit, spell, weapon, type, value) if weapon == dart then return 1, x, y end end)
--   Strike sooner                  coe5.wrap("BATTLE_ATTACK_INITIATIVE", function(next, unit, slot, weapon, init) return next(unit, slot, weapon, init) + 2 end)
--   Summon a unit mid-battle       coe5.battleSummon(coe5.findMonster("Wolf"), player, x, y)   (5th arg true: stays after battle)
--   Modify a unit's armor          coe5.wrap("UNIT_ARMOR", function(next, unit) return next(unit) + 5 end)
--   Check AI route cost            coe5.routeCost(commander, x, y)   (nil for no route; inside an AI site wrap only)
--   Redirect AI exploration        coe5.wrap("AI_EXPLORE", function(next, commander, battleStrength) local score, x, y = next(commander, battleStrength) return score, x, y end)
--   Veto an AI attack              coe5.wrap("AI_CONQUER", function(next, commander, battleStrength) local score, x, y = next(commander, battleStrength) if risky(x, y) then return -999 end return score, x, y end)
--   Move a resting AI commander    coe5.wrap("AI_RALLY", function(next, commander, battleStrength) local score, x, y = next(commander, battleStrength) if score <= 0 then return 1, homeX, homeY end return score, x, y end)
--   Inspect AI conquest choice     local score, x, y = coe5.aiConquerStep(commander, battleStrength)   (Windows only for now)
--   Veto an AI ritual plan         coe5.wrap("AI_RITUAL_CANDIDATE", function(next, commander, ritual) if blocked(commander, ritual) then return false end return next(commander, ritual) end)
--   Redirect an AI ritual target   coe5.wrap("AI_RITUAL_TARGET", function(next, commander, ritual) local found, x, y = next(commander, ritual) if found == 1 then x, y = better(commander, ritual, x, y) end return found, x, y end)
--   Plan / scrap an AI ritual      coe5.aiPlanRitual(commander, coe5.get("commanderRitual", commander, 0)); coe5.aiScrapRitualPlan(commander)   (inside AI sites; aiPlanRitual requires no current plan)
--   Release / transfer AI follower coe5.aiReleaseFollower(unit); coe5.aiTransferFollower(unit, commander)   (inside AI sites)
--   Control AI troop gathering     coe5.wrap("AI_GATHER_TROOPS", function(next, commander) if not leader(commander) then next(commander) end end)
--   Block AI loner pickup          coe5.wrap("AI_PICK_UP_LONE_COMMANDER", function(next, commander, unit) if busy(unit) then return 0 end return next(commander, unit) end)
--   Change AI army split threshold coe5.wrap("AI_SPLIT_ARMY", function(next, commander, minUnits) next(commander, 30) end)
--   Adjust AI routing strength     coe5.wrap("AI_MOVE_BATTLE_STRENGTH", function(next, commander) return next(commander) + helpers(commander) end)
--   Allow AI across frozen water   coe5.wrap("AI_TERRAIN_HAZARD_STEP", function(next, commander, dx, dy) if frozenAhead(commander, dx, dy) then return 0 end return next(commander, dx, dy) end)
--   Change AI guard count          coe5.wrap("AI_MAKE_GUARDS", function(next, player, x, y, count) next(player, x, y, count * 2) end)
--   Hold independent armies        coe5.wrap("MOVE_INDEPENDENT_OR_STUPID_ARMY", function(next, player, x, y) if x < 100 then return end return next(player, x, y) end)
--   Pick a random enemy (AI way)   coe5.aiRandomEnemy(player)   (-1 for none)
--   Read next-turn & AI income     coe5.get("playerIncome", player, 3); coe5.get("playerAiIncome", player, 0) + coe5.get("playerAiTrade", player, 0)
--   Run vanilla AI after human     coe5.observe("HUMAN_TURN", nil, function(_, player) coe5.runAiTurn(player) end)
--   Read recruitment offers        for _, offer in ipairs(coe5.shopOffers(player)) do coe5.log(offer.name .. " " .. offer.gold) end
--   Read magic items for sale      for _, offer in ipairs(coe5.shopOffers(player, true)) do if offer.item then coe5.log(offer.name .. " " .. offer.gold) end end
--   Buy magic items for AI         coe5.wrap("AI_RECRUIT", function(next, player) for _, offer in ipairs(coe5.shopOffers(player, true)) do if offer.item then local square = coe5.recruitSquares(player, offer.offer)[1] if square then coe5.buyShopOffer(player, offer.offer, square.x, square.y) end end end next(player) end)
--   Override AI recruiting         coe5.wrap("AI_RECRUIT", function(next, player) local square = coe5.recruitSquares(player, offer)[1] if square then coe5.buyShopOffer(player, offer, square.x, square.y) end end)   (skipping next skips vanilla buying)
--   Buy from Recruit screen        coe5.wrap("RECRUIT_WAIT", function(next, block, mode) local screen = coe5.recruitScreen() ... coe5.buyShopOffer(screen.player, offer, screen.x, screen.y) return 0 end)
--   Modify / add shop offers       for _, offer in ipairs(coe5.builtinOffers()) do if offer.name == "Sage" then coe5.replaceBuiltinOffer(offer.id, {gold = 20}) end end; coe5.addShopOffer{name = "Spearman", count = 10, gold = 60, chance = function(player) return coe5.guildCount(player, "Mercenaries Guild") * 10 end}
--   Inspect AI buy history         for _, action in ipairs(coe5.aiScriptActions(player)) do coe5.log(action.mod .. " " .. action.call) end
--   React to Horror spawns         coe5.observe("POP_HORRORS", function(chance) coe5.log("chance " .. chance) end)
--
-- -- Content records and custom commands --
--   Read a content record field    coe5.get("monster", monster, "hp"), coe5.get("terrain", terrain, "citadel"), coe5.get("class", class, "startplane")
--   Edit a content record          coe5.set("weapon", weapon, "dmg", 12)   (saved in saves)
--   Edit records when mods load    coe5.observe("MODS_READ", nil, function() coe5.set("monster", monster, "hp", 30) end)
--   Check which mod added a monster coe5.get("monsterMod", monster)   (nil for vanilla)
--   Add a custom .c5m/.c5se word   coe5.addModCommand("mymod_gold", function(args, mod, level) ... end)   (_commands.lua only)
--   Alter a vanilla command        coe5.alterCommand("hp", function(line) if line.args == "0" then return "hp 1" end end)   (_commands.lua only)
--   Override an event trigger      coe5.alterEventTrigger("minunitshere", function(line) return enoughUnitsHere(line.x, line.y, line.args) end)   (_commands.lua only)
--
-- -- Test field and preview world --
--   Run a standalone test battle   coe5.testBattle(coe5.findMonster("Old Wizard"), -1, coe5.findMonster("Spearman"), 40)
--   Open a test field with armies  local ok, units = coe5.openTestField{commander = wizard, enemies = {{spearman, 5}, {wolf, 4}}}
--   Open an empty editor field     local ok, units = coe5.openTestField{emptyEditor = true, terrain = 2}   (Forest; coe5.testFieldState())
--   Build a preview world          coe5.startPreviewWorld{plane = "Agartha", seed = 7, mapSize = coe5.mapSize.medium, society = 0, seats = {0, 0}}   (main menu; Windows)
--   Dock UI panels over preview    coe5.setPreviewDocks({{x = 0, y = 0, w = 220, h = 574}})   (Windows; uiWheel, uiPointerX, mouseButtons in MAP_SCREEN_WAIT; textWidth in MAP_DRAW; setPreviewKeyField / takePreviewFieldKeys for input)
--   Show army battlefield view     coe5.viewArmy(x, y)   (Windows)
--   Switch player sight view       coe5.showSight(seat, player) ... coe5.restoreSight(seat)   (human seat; Windows)
--   Route battle reports to seat   coe5.reportBattlesTo(seat)   (with Battle reports on; Windows)

-- ================================================================================================
-- 6. Game words and numbers
-- ================================================================================================
-- The notes below use the game's words. Each is the game's or its manual's meaning:
--   ability           a numbered trait a class, a monster or an item carries: each .c5m ability word stands for one, 0 to 1501
--   affliction        a state of a unit, one bit of its state bits (listed below)
--   benefit           a boon on a unit, one bit of a second word: what a bentarg ritual or a makeben event gives (the manual's
--                     Special Benefits table)
--   battle strength   the strength the game sums for a unit, a square's units or a commander's army, which the AI and battles
--                     compare. It is not a unit's Strength (unitStr)
--   blessing          up to 24 pairs of an ability and a value on a player, which its blessed units add to their abilities
--   ceremony          a rite of a Voice of El priest, on the Ceremonies screen: Convert Settlement, Break Seal, Increase Divine
--                     Favor, Bolster Devotion, Start Crusade, Call the Inquisition, and the Ceremonies of Mastery
--   Common Cause      the Advanced Options checkbox: a player only loses when no one on its team has a citadel or a commander
--   Divine Favor      a Voice of El player's level, 0 to 4, which sets how likely El's help is once a seal is broken
--   enchantment       what a ritual's squareench puts on a square. The enchant... values list the active ones. enchantType is
--                     the enchantment's number, and its ritual names it: coe5.get("ritualName", coe5.get("enchantRitual", enchant))
--   freespawn         free units from El for a Voice of El player at its turn start, once a seal is broken
--   guard             a unit the AI holds on a square, which never leaves it
--   holdit            the event command that makes the independent units on a square hold
--   Horror mark       an affliction that draws Horrors to a unit
--   loner             a unit with the loner move word, which moves by itself and never in a group
--   magic path        a school of magic a spell belongs to (numbered below)
--   mastery           a commander's level in its ritual school. A ritual of mastery (levelup) turns the commander into the
--                     monster its mastery word names
--   Mirror Cloaking   a Vanara leader's ability, which makes the units on its square look like apes
--   overrun           a mover that far outnumbers the enemy on a contested square kills it without a battle
--   ritpow            a ritual school. ritualSchool and commanderRitualSchool hold the manual's school number plus 500: 501 necro,
--                     505 druid
--   seals             the Seven Seals, broken one at a time by the Break Seal ceremony, an item, or the game at a month's end
--   society           Random Map Settings' Society: 0 Random, 1 Dark Ages, 2 Agricultural, 3 Empire, 4 Fallen Empire,
--                     5 Monarchy, 6 Dawn of a New Empire, 7 to 11 the sub-societies
--   special site      a terrain that does something when a commander uses it: a Stonehenge, the Nexus, a Crystal Globe
--   stars             the astrology readings the game rolls for the whole world (the stars... values)
--   stupid            the move word of a unit its player cannot control, which moves like an independent unit
--   tagalong          a unit that changed sides in a battle. The game finds it a commander when the fight ends
--   tainted magic     a world event of some months (magicTaintedMonths), while a ritual is likely to draw Horrors
--   terrain units     a battlefield's trees, scenery and ship parts: units of player 31, made for the battle
--   wanderer          a commander with the wander word, which follows its objective by itself
--
-- Players: 0 to 23 are players. The independent factions are 24 Independents, 25 Special monsters, 26 Horrors, 27 Hades,
-- 28 Inferno, 29 Celestial and 30 Kingdom/Empire. 31 holds a battle's terrain units. 32 to 47 are mods' factions.
--
-- Magic paths: 0 none, 1 Infernal Magic, 2 Elemental Magic, 3 Pyromancy, 4 Hydromancy, 5 Storm Magic, 6 Geomancy, 7 Hedge Magic,
-- 8 Unlife, 9 Dark Magic, 10 Foul Magic, 11 Blood Magic, 12 Crystal Sorcery, 13 Garnet Sorcery, 14 Jade Sorcery, 15 Onyx Sorcery,
-- 16 White Magic, 17 Spiritism, 18 Fortune Magic, 19 Solar Magic, 20 Mysticism, 21 Serpent Magic, 22 Dawn Magic, 23 Iron Arcana,
-- 24 Kuro Do, 25 Prayers, 26 Enchantment, 27 Frost Magic, 28 Dark Prayers, 29 Wizardry, 30 Shamanism, 31 War and the Sun,
-- 32 Night, 33 Rain, 34 Bloody Mother, 35 Nahualli Magic, 36 Command, 37 Black Magic, 38 Necromancy, 39 Druidism, 40 Witchery,
-- 41 Troll Magic, 42 Void Magic, 43 Illusionism, 44 Sage Magic, 45 Dwarf Magic, 46 Maladies, 47 Beast Wards, 48 Warrior Wards,
-- 49 Paladin Magic, 50 Famine Magic, 51 High Arcana, 52 Moon Magic, 53 Silver Arcana, 54 Forest Magic, 55 Alchemy, 56 Gold Arcana,
-- 57 Metal Arcana, 58 Sky, 59 Death, 60 Tree Magic, 61 Astrology, 62 Defilement, 63 Bile Magic, 64 Divine Magic, 65 Sidhe Magic,
-- 66 Akashic Magic, 67 Destruction, 68 Maya Manipulation, 69 Apothecary. 70 to 469 are mods' paths (newspellpath).
--
-- A unit's state bits (unitStateFlags, UNIT_STATE_FLAGS), each as 2 to the power of its number: 0 Diseased, 1 Cursed, 2 Decaying,
-- 3 Asleep, 4 Paralyzed, 5 Burning, 6 Stunned, 7 Profuse bleeding, 8 Earth gripped, 9 Entangled, 10 Imprisoned in ice,
-- 11 Weakened, 12 Tree form, 13 Insane, 14 Horror marked, 15 the strong Horror mark, 17 a temporary unit of a battle (removed
-- after it), 18 Confused, 19 Turned into gold, 20 and 21 Lost an eye, 22 Chest wound, 23 Never healing wound, 24 Battle fright,
-- 25 Feebleminded, 26 Blind, 27 Temporary insanity, 28 Death wish, 29 Debilitating wound, 30 Festering wound, 31 Afraid,
-- 32 Stuck in net, 33 a tagalong, 34 made stationary by an event (makestationary), 35 Exhausted, 36 Petrified, 37 flying over
-- water (the unit stats screen's Fatigued), 38 Slimed, 39 a guard, 40 Shackled, 41 Panicked, 42 a copy removed after the
-- battle, 43 Numbness, 44 reached by a ship's collapse, 45 an AI sailor, 46 has attacked. The game uses none of 47 to 63.
--
-- A ritual's flag bits (ritualFlags), by .c5m word: 1 free, 2 nostart, 4 nodemon, 8 rarestart, 16 notforpoor, 32 start,
-- 64 nexttoo, 128 noundead, 256 nofemale, 512 afterprev, 1024 gathergems.
--
-- A terrain's flag bits (terrainFlags), by .c5m word and bit number: 0 citadel, 1 burnable, 2 water, 3 desert, 4 cave,
-- 5 nostdrec, 6 ownable, 7 smoke, 8 goldboost, 9 ironboost, 10 tradeboost, 11 harvest, 12 invisible, 13 forest, 15 deepspawn,
-- 16 mountain, 17 melts, 18 nostart, 19 woodencitadel, 20 forestcitadel, 21 useable, 22 rare, 23 mine, 24 farsight, 25 nosight,
-- 26 temple, 27 void, 28 unique, 29 swamp, 30 nodrown, 31 el, 32 settlement, 33 voidret, 34 library1, 35 library2, 36 hoburg,
-- 37 snowok, 38 desertok, 39 invseason, 40 spreadcold, 45 tempimmune, 46 cityname, 48 town1, 49 town2, 51 nosnowpen, 52 farvis,
-- 53 ug, 54 nevercold, 57 hardfly, 58 port, 59 realport, 60 misty, 61 anchored, 62 seepast. coe5.get("terrain", terrain, word) reads
-- one by its word.
--
-- Terrain codes (0 to 1999 a terrain number matched by name, so another terrain sharing that name counts; -1 any terrain;
-- -1000 to -1499 mod terrain groups from selectterrgroup; -2 to -120 standard terrain groups below; 8500 to 11999 negated
-- as 10000 + code, so 9998 is not temples). Negated codes and bad_terrain refusals apply to coe5.randomTeleport,
-- aiNearestTerrain, randomSquareOfTerrain, nearTerrainSquare, revealTerrainOnPlane, and countTerrainCode; coe5.terrainMatch
-- takes no negated codes and returns nil with no log line; ritualTerrain takes no negated codes (above 1999 is out_of_range);
-- ritualString "(N)" is unchecked. Standard terrain groups (-2 to -120):
--   -2 temples, -3 libraries, -4 mines, -5 mountains, -6 forests/jungles, -7 mountains/forests/jungles, -8 villages and smaller,
--   -9 fortified citadels, -10 forests/jungles/swamps, -11 forests, -12 greater mines, -13 farms, -14 human settlements,
--   -15 ancient forests/old battlefields, -16 village size, -17 near water, -18 temples/pyramids, -19 gold/silver mines,
--   -20 swamps/bogs, -21 outdoors, -22 capitals, -23 citadels, -24 villages/smaller settlements, -25 north, -26 mid, -27 south,
--   -28 towns/cities, -29 hamlets or larger, -30 gem deposits/crystal forests, -31 fortified, -32 villages or larger,
--   -33 somewhat important, -34 blessable, -35 citadels/graveyards, -36 infernal citadels, -37 hades citadels,
--   -38 forests/jungles, -39 magic locations, -40 hamlets, -41 hamlets/tent villages/villages, -42 land, -43 underwater,
--   -44 fire elemental plane, -45 water, -46 air, -47 earth, -48 fire citadels, -49 water citadels, -50 air citadels,
--   -51 earth citadels, -52 ice citadels, -53 void gateways, -54 second suns, -55 damned capitals, -56 level 2 libraries,
--   -57 level 3 libraries, -58 gold income, -59 non-mines, -60 anything except forest citadels (plains and sea included),
--   -61 forge, -62 ancient forests/any grove, -63 ancient forests/sacred groves, -64 farms/hamlets, -65 any sacred grove,
--   -66 groves of gaia/primal forests, -67 forests/ancient forests, -68 none (matches nothing on 5.43), -69 normal location,
--   -70 graveyards, -71 flat terrains, -72 kokytos, -73 pandemonium, -74 inferno, -75 abyss, -76 void plane,
--   -77 Celestial (excludes Sea, Void, Clouds, Flames), -78 Hades (excludes Sea of the Dead, Void), -79 unsiegable,
--   -80 stonehenges/ancient forests, -81 rubies, -82 sapphires, -83 diamonds, -84 emeralds, -85 forests/jungles/swamps/caves,
--   -86 not sky plane, -87 terrains suitable for ant hills (Plain, Forest, farms, Dead Forest, Jungle, Desert, Savanna, Ash Waste;
--   not ant hills themselves), -88 rubies or citadel, -89 sapphires or citadel, -90 diamonds or citadel, -91 emeralds or citadel,
--   -92 trade, -93 ports, -94 temples/fortified, -95 citadels/settlements, -96 lakes, -97 ancient forests/similar,
--   -98 Elysium (excludes sea and void), -99 forest-like, -100 forest/jungle-like, -101 snowy, -102 near fresh water,
--   -103 plain-like, -104 hills/coal mines, -105 non-void, -106 sky plane, -107 deep earth gems, -108 Baron castles,
--   -109 buildings of power, -110 desert-like, -111 iron producing, -112 non-iron producing, -113 cities,
--   -114 Elemental Planes (excludes void), -115 hamlet or larger (dead/ruined too), -116 Deep Sea and Deep Sea Gem Deposits only,
--   -117 any Inferno square, -118 Red/White Corals/Pearls, -119 pirate ports, -120 gives gold or iron. Use squarePlane to test
--   which plane a square is on. Numbers -121 to -999 are accepted and match nothing (their negations match everything) with no
--   log line; below -1500, 2000 to 8499, and 12000+ are refused (bad_terrain) by the six calls above.
--
-- Trait flag bits (unitTraitFlags, monsterTraitFlags, UNIT_TRAIT_FLAGS), tested as flags & (1 << bit) ~= 0:
--   0 fire immune, 1 cold immune, 2 poison immune, 3 human, 4 undead, 5 spiritsight, 6 sleepres, 7 charmres, 8 noheal,
--   9 fastheal, 10 regeneration, 11 animal, 12 tiny, 13 small, 14 holy, 15 shock immune, 16 acutesenses, 17 stealth,
--   18 diseaseres, 19 combatcaster, 20 immortal, 21 illusion (drain weapons heal nothing), 22 invisible, 23 bluntres,
--   24 slashres, 25 pierceres, 26 ethereal, 27 shield, 28 largeshield, 29 causes fear, 30 badsight, 31 magicshield,
--   32 invul, 33 demonic, 34 nocombat, 35 allitemslots, 36 weaponslots, 37 treelook, 38 female, 39 noleader, 40 berserker,
--   41 desertstealth, 43 noslots, 44 foreststealth, 45 inanimate, 46 curseditem, 47 nobootslots, 48 lucky, 49 nonmaginvul,
--   50 swallowres, 51 banishsurv, 52 size1x1, 53 size2x2, 54 unaging, 55 coldblood, 56 snowstealth, 57 clumsy, 58 nozoc,
--   59 unimportant, 60 frontpos, 61 rearpos, 62 battlefield object (42, 63 unused).
--
-- Name lists (0 to 61, for autoNameLastIndex, coe5.autoName, coe5.monsterNameType):
--   0 Misc male, 1 Abysian, 2 Anglo-Saxon male, 3 Anglo-Saxon female, 4 Germanic male, 5 Undead, 6 Roman male, 7 Greek male,
--   8 Greek female, 9 Pangaea male, 10 Pangaea female, 11 Early Persian male, 12 Early Persian female, 13 Egyptian male,
--   14 French/Spanish, 15 Old Nordic male, 16 Old Nordic female, 17 Deep Ones, 18 Roman female, 19 Misc female,
--   20 Egyptian female, 21 Chinese male, 22 Chinese female, 23 Mesoamerican male, 24 Mesoamerican female, 25-26 African,
--   27-28 empty, 29 Indian male, 30 Indian female, 31 Early Germanic male, 32 Early Germanic female, 33-34 Japanese,
--   35 Amazon, 36 Sauromatian, 37 Celtic male, 38 Celtic female (empty), 39 Angelic, 40 Demonic, 41 Inuit, 42 Gaelic male,
--   43 Gaelic female, 44 Nature beasts, 45 Wooden beasts, 46 Russian male, 47 Russian female, 48 Middle Eastern male,
--   49 Rephaite, 50 Middle Eastern female, 51 Pale Ones male, 52 Pale Ones female, 53-54 places/ports, 55 Ancient Forests,
--   56 Scourge Lords, 57 Kobolds, 58 castles/towers, 59 keeps, 60 evil keeps, 61 cities. coe5.monsterNameType can also
--   return 62+ for a mod's list: check 0 to 61 first, as coe5.autoName refuses 62+ and autoNameLastIndex raises an index error.

---Runs `<name>.lua` from your mod's folder, the one holding <ModName>.lua, and returns what it
---returns (true when it returns nothing). Each dot is a subfolder: require("gatherer.safety") runs
---gatherer/safety.lua. A file runs once, in your script's Lua state (its globals, step budget, and
---memory), and gets its name as `...`; a later require of the same name returns the first one's
---value. It works at load time and later. A name is 1 to 200 bytes of letters, digits, and _, a
---single dot between folders, in the case the files are stored in (on Windows too). Refused, with
---lua_refused call=require and an error to the caller: any other name (empty_name, name_too_long,
---bad_character, bad_name, reserved_name for a Windows device name such as con), a file or folder
---in another case (wrong_case), a link or junction on the way (link), and the mod's main <ModName>
---(main_script). A missing file and a loop (a file that requires itself through others) are errors
---too, and a file of bytecode doesn't load. There is no package table.
---@param name string
---@return any
function require(name) end

-- ---- Sites (wrap and observe) -----------------------------------------------------------------

-- Reading a site's name. A site is one call the game makes, and its name says which:
--   <SCREEN>_WAIT              one frame of a screen while it waits for a click or a key; next returns the id clicked.
--                              It gets (block, mode), both to pass on. block 1 holds until something is clicked; block 0
--                              returns after one frame, with 0 for no click. coe5.keyAction numbers are for coe5.rebindKey,
--                              not the ids waits return. mode is what the game draws behind the screen:
--                              0 as before, 1 the map, 2 a battle, 3 Transfer troops, 6 the army view, 9 the Game Over
--                              fog, 10 the menus and setup screens
--   <THING>_DRAW               one frame's drawing of a screen's map or of one piece of it, where coe5.ui.drawText and drawRect draw
--   <SCREEN>_ROW               one row of a screen as the game lays it out
--   <NAME>_SCREEN, _WINDOW, _MENU   a screen, a window or a menu opens
--   UNIT_<STAT>                a number the game works out for a unit (UNIT_ARMOR, UNIT_MORALE): return another to change it
--   SQUARE_<...>, COMMANDER_<...>   as UNIT_<STAT>, for a square or a commander's army
--   PLAYER_<RESOURCE>_INCOME   what a player gets of one resource at its next turn start
--   AI_<STEP>                  one step or choice of an AI player's turn
--   BATTLE_<STEP>              one step in a fight, including steps another screen reuses (such as BATTLE_ATTACK_INITIATIVE)
--   PLAYER_TURN_<STEP>         one step of a player's turn
--   MONTH_<STEP>               work done once per month across the map
--   ORDER_<ORDER>              a commander's order on the map, a player's or the AI's
--   GEN_<STEP>                 a step that builds the world (including steps shared with map files and the editor); POPULATE_<PLANE>, CREATE_<PLANE>_PLANE and LOAD_<PLANE>_PLANE kept their form
-- In names, a cell is a position on the battlefield and a square is a position on the world map.
-- LEARN_START_RITUALS and SET_UNITS_TO_HOLD are named after the calls that do the same (coe5.learnStartRituals, coe5.setUnitsToHold).
-- Names that sit close:
--   DAMAGE_UNIT is a hit's damage, with the death it causes. SUBTRACT_UNIT_HP is Hit Points lost with none of a
--   hit's checks. KILL_UNIT is a death in an overrun or an elimination. REMOVE_UNIT is a unit leaving the game
--   without dying.
--   AI_MAKE_GUARDS turns units on one square into guards. AI_MAKE_DEFENDERS is the AI's step that leaves them
--   after its moves.
--   BATTLE_BUILD_FIELD builds the battlefield. BATTLE_START_EFFECTS is the start of the fight on it.
-- Every renamed site keeps its older name as an archived alias at the end of this file.
-- A site in coe5.Site is wrapped. A site in coe5.ObservedSite is watched with coe5.observe, and wrapped where
-- its note says what a wrap may change.
-- coe5.observe(site, fn) runs fn before each call, with the call's arguments. coe5.observe(site, nil, fn) runs it
-- after, with the result first and then the arguments. A name that is only in coe5.Site is an error there, which
-- stops the script; BATTLE_ATTACK and BATTLE_ADVANCE_UNIT take both.
-- A "ritual" in a ritual site (RITUAL_CAN_CAST, RITUAL_COST_PERCENT) is the ritual's number, the one ritualName takes.
-- UNIT_MOVE_FLAGS is how a unit moves (the value unitMoveFlags reads), UNIT_TRAIT_FLAGS what it is (the value
-- unitTraitFlags reads, the manual's resistance bitmask).

---The game calls a script can run code around with coe5.wrap. Each note gives the function you
---pass and what `next` returns. A "frame" site runs once per frame of its screen, and its `next`
---returns the id clicked in that frame (0 for none). Lines a script draws with coe5.ui.text inside
---a wrap go onto the game's screen. A site marked "Windows only" isn't found on the Mac build
---yet: coe5.wrap returns false there.
---@alias coe5.Site
---| "MAIN_MENU_WAIT"            # fn(next, block, mode): each frame of the main menu. next returns the clicked id (coe5.mainMenu).
---| "MAIN_MENU_PLAY_GAME"       # fn(next, server): Start New Game or Load Game on the main menu (not LAN or command-line loads; runs again after coe5.restartGame or coe5.loadGame). server is always 0 here (single player and hotseat; pass it unchanged; loadedGame tells load from new). next returns 1 after a played game or 0 on cancel. Skipping next starts no game and returns to the menu.
---| "PLAY_GAME_NEW_WORLD"       # fn(next, mode): new game setup for coe5.newGame.normal, .network or .skipParticipants. Never runs on load. next returns 1 for a world made, 0 for Cancel on either screen. Skipping next and returning nothing also gives 0. On 0 single player and hotseat return to the menu, but the network host's game closes. Returning 1 without next starts play without making a world.
---| "MAP_SETTINGS_SCREEN"      # fn(next): Random Map Settings. next returns coe5.newGame.mapScreenOk on Ok, 0 on Cancel.
---| "NEW_WORLD_INIT_PARTICIPANTS"  # fn(next, online): the default single-player slots, set before Setup Participants draws; after next returns, the slot values are what the screen opens with. Pass online on unchanged. next returns nothing.
---| "NEW_WORLD_CREATING_WORLD"  # fn(next, kind, text): "Creating World", before the classes are rolled. next(kind, text) shows the text; other text is shown as it is (a % in it isn't read as a format). next returns nothing.
---| "MAP_SETTINGS_WAIT"         # fn(next, block, mode): each frame of Random Map Settings. next returns the clicked id; coe5.newGame.mapSettingsOk is Ok.
---| "PARTICIPANTS_WAIT"         # fn(next, block, mode): once per click on Setup Participants (block 1). next returns the clicked id; coe5.newGame.participantsOk is Ok.
---| "PARTICIPANTS_DIFFICULTY_WAIT"  # fn(next, block, mode): each frame of the Difficulty Level popup, which opens from an AI player's difficulty on Setup Participants. The game passes block 1 and mode 0. next returns the clicked id: 101 to 110 pick difficulty 1 to 10 (the levels aiLevelName names), 1 is Cancel. Return 100 + a level to pick that level. "newWorldUniqueRandom" is nil here (the popup is a separate call).
---| "PARTICIPANTS_BUTTON_ROW"   # fn(next, style): starts Setup Participants' Ok row. Lines drawn before next go above the row; lines drawn after it go into the row, above Ok. next returns an integer. On Mac CoE5SE makes the row itself (the game has no call for it there), and next works the same.
---| "GAME_MENU_SAVING_SECTION_END"  # fn(next): closes the Game Menu's "Saving & Exiting" section. Lines drawn before next go at the end of the section. next returns an integer.
---| "GAME_MENU_WAIT"            # fn(next, block, mode): each frame of the in-game Game Menu (F10). next returns the clicked id; coe5.gameMenu.resign resigns. CoE5SE's wrapper, which runs the Game Menu lines, runs first.
---| "RITUAL_SCREEN_ROW"         # fn(next, id, costRightEdge, costColumns, name, costType1, cost1, costType2, cost2, costType3, cost3, costType4, cost4, hover, apCost, castable, mirrorMonster, mirrorText): one row of the ritual screen. id is the ritual's number (the slot, which ritualName takes) + coe5.ritual.rowCastable, or + coe5.ritual.rowGreyed when greyed out; hover is the reason text, and the costs are already scaled for the caster; costRightEdge is the x where the cost columns end and costColumns how many 40-wide cost columns the screen keeps this frame (the most any listed ritual needs; the Ceremonies screen's 2), both to pass on unchanged. A costType is -1 for none, 0 to 13 a resource (resourceName), 14 humanoid corpses, 15 gems, 16 expendable units, 17 corpses, 18 goblins (incomeName names all 19); apCost is the ritual's action point cost (1 draws no icon); castable is 1 when castable and 0 when greyed (drawing only; wrap RITUAL_CAN_CAST or RITUAL_LOCATION_CHECK to change castability); mirrorMonster is -1 with mirrorText "" when no mirrortarg monster is needed, else that monster's number. Skip next to hide the row. A ritual in a ritualmenu reaches the wrap as a separate row; CoE5SE, inside every wrap, then draws its menu's line or nothing in its place. Each frame of the menu's picker calls this site again for each of its rituals with the game's arguments, so a wrap changes each row once a draw. hover and mirrorText may be nil; name may not. In next, a mirrorMonster past the last monster or a costType above 50 is refused (lua_refused reason=out_of_range) and the game's value kept. next returns nothing the game uses (nil).
---| "RITUAL_SCREEN_WAIT"        # fn(next, block, mode): the ritual screen waiting for a click, once a frame. The game passes block 0: the screen lays its rows out again every frame, so RITUAL_SCREEN_ROW runs every frame too. next returns the clicked id, 0 when nothing was clicked, which the screen then acts on: coe5.ritual.rowCastable + a slot casts that ritual as a click on its row does (the action point and cost checks, then the cast and its target pick), 1 is Exit, and a row's id made negative is a right click on that row (the ritual's description); any other id goes back to the frame's start. Return another id and the screen acts on it. A wrap may draw a custom screen (coe5.ui) before it returns: the ritual screen comes back scrolled as it was. A right click whose ritual is past the ritual table becomes 0 (lua_refused reason=ritual_past_table). A click on a ritualmenu line is coe5.ritual.rowMenu + n; CoE5SE, outside every wrap, then opens that line's picker and gives the screen the picked ritual's id, or 0.
---| "MAP_SCREEN_WAIT"           # fn(next, block, mode): each frame of the map screen, after the game has bound its shortcuts. next returns the clicked id; coe5.mapAction.gameMenu opens the Game Menu. A commander's button is 20000 + its index (negated too); an id for a commander past the game's last becomes 0 (lua_refused, reason=commander_past_table). After next, "mapPointerX" and "mapPointerY" hold the square under the pointer and "mouseButtons" the frame's buttons (set it to 0 to keep a click from the map). A line drawn here isn't shown: the map lays out its lines before this wait. Also runs on the map a LAN client sees while waiting for its turn. There the ids differ from coe5.mapAction. 1 asks to exit, 2 asks to switch a player to AI, 3 opens score graphs and 4 shows square info.
---| "MAP_MENU_BUTTON_TEXT"      # fn(next, text): the map's "(F10) Menu" button text. next(text) draws it; pass other text to draw that. next returns nothing the game uses (nil).
---| "SQUARE_INFO_SCREEN"        # fn(next, player, x, y, mode): the whole square info window, "(i) terrain info", for square (x, y), from its opening to Ok: the i key on the map. player is whose view it shows, and mode is 0 from the map, to pass on. Also runs on the map a LAN client sees while waiting for its turn: once a frame while the window is open, with mode 1, and next draws that one frame. Skip next to keep the window shut (on the waiting screen, to close it), or pass another square. Nothing may wait for the player on the waiting screen, and a box is refused there (wait_screen). A wrap that opens a screen of its own (coe5.ui.screenBegin, coe5.ui.wait) or keeps asking a box there ends for that frame, and the game's window is drawn: call next when mode is 1. To add lines, keep the square here, draw them in SQUARE_INFO_BUTTON_ROW before its next, and take their clicks in SQUARE_INFO_WAIT: a line drawn around this next doesn't reach the window. In next, a player that isn't a slot (0-31) is refused (lua_refused reason=out_of_range) and the vanilla value kept, and so is mode 0 on the waiting screen (reason=argument_kept). next returns nothing the game uses (nil), and what the wrap returns is not read.
---| "SQUARE_INFO_BUTTON_ROW"    # fn(next, style): starts the square info window's Ok row. Lines drawn before next go above the row. next returns an integer. On Mac CoE5SE makes the row itself (the game has no call for it there), and next works the same.
---| "SQUARE_INFO_WAIT"          # fn(next, block, mode): waits on the square info window (once per click with block 1 from the map; every frame with block 0 on a LAN client's waiting screen). next returns the clicked id: 1 (coe5.screen.squareInfoOk; Enter, Esc, i) closes the window, 2 ("Recruit here") opens Recruit for that square (ignored on the client's waiting screen), 0 no click. Any other id redraws.
---| "LOAD_GAME_BROWSER"         # fn(next, title): Load Game's save list only (main menu, LAN host Setup Server, coe5.loadGame; other file-browser screens don't fire this site, though FILE_BROWSER_* runs for all of them). title may be changed. next returns 1 if a save was picked, 0 on Cancel, or -1 for shortcuts (?), which opens Keyboard Shortcuts and reopens the list. Skipping next without returning a number cancels.
---| "FILE_BROWSER_ROW_DATE"     # fn(next, id, text): one row's date column in the file browser. Row n's id is coe5.screen.fileBrowserRowFirst + n; the row is 450 wide. next(id, text) draws it; draw more after it with coe5.ui.columnX and coe5.ui.text. next returns an integer.
---| "FILE_BROWSER_WAIT"         # fn(next, block, mode): each frame of the file browser. Returning coe5.screen.fileBrowserDelete deletes the row the "hoveredId" value names (the browser reads it right after the wait), after the game's question. A row id past the browser's last listed row becomes 0, no click (lua_refused, reason=row_past_list or hovered_row_past_list).
---| "FILE_BROWSER_HOVERED"      # Windows only until CoE5 5.41, which inlined it as Mac always had: on neither build now, so coe5.wrap returns false. The browser reads "hoveredId" right after its wait; set it in a FILE_BROWSER_WAIT wrap to pick the row to delete.
---| "MOD_BANNER_DRAW"           # fn(next, path, x, y, width, height, alpha): one enabled mod's banner in the column on the right of the menu screens. x is the screen width - 210, y the screen height - 60 - 60 * row, width 200. Skip next to hide the banner. Pass path to next as it came: another path is refused (lua_refused reason=path_changed) and the game's banner drawn. next returns nothing.
---| "GAME_OVER_WAIT"            # fn(next, block, mode): once per click or key on Game Over (block 1; pass block 0 to next to run every frame). The game passes mode 9 (coe5.gameOverMode.fog). Mode 8 uses the credits' fog and particle colours, coe5.gameOverMode.plain draws nothing and other modes clear to black. next returns the clicked id: 1 Exit (e, q), 2 View Score Graphs, 3 Reveal Map (2 and 3 return to Game Over); any other id redraws.
---| "TRANSFER_TROOPS_WAIT"                 # fn(next, block, mode): each frame of Transfer troops (block 0, mode 3). next returns 0 for none or a key id: 1 leave (Esc, Enter, t), 2 all (a), 3 type under pointer (m), 4 slow (s), 5 fast (f), 6 battle-afflicted (b), 7 wounded (w), 8 shortcuts (?), 9 drop landlubbers (l), 12 and 13 select or deselect 10 under pointer (+ and -), 14 select menu (F1, F2), 15 drop lower action points (c), 16 highlight items (i), 17 horror marked (h). Call coe5.ui.bindKey(id, key) before next every frame (the screen clears keys each frame); ids 10, 11 and 18+ are free, while keys the screen already binds keep the game's action (first match wins). Unit clicks and drags use the mouse after the wait, not ids.
---| "BATTLE_WAIT"               # fn(next, block, mode): each drawn frame of a watched battle (block 0, mode 2; unseen or skipped battles don't run it). next returns 0 for none or a key id: 1 faster (s), 2 normal (n), 3 pause (Space, p), 4 fast forward (f), 5 and 6 log back or forward one line (- and +), 7 shortcuts (?), 8 slow motion (z), 9 skip battle or end replay (q, Esc), 10 grid (g), 11 terrain (t), 12 battle log (l), 13 and 14 log 25 lines (Page Up, Page Down), 15 unit list (F1). Speed buttons and unit clicks use the mouse, not ids.
---| "MAP_EDITOR_WAIT"           # fn(next, block, mode): each frame of the map editor. next returns the clicked id (coe5.mapEditor, or a coe5.addMapEditorLine id). A key bound with coe5.ui.bindKey before next counts for that frame, toolbox hidden or not.
---| "MAP_EDITOR"                # fn(next): the whole map editor, opened from the Mods screen's Start Map Editor or the --mapeditor launch option; next returns when the player quits it. With --mapeditor the editor opens before the main menu: the scripts load just before it, and the game exits when it closes.
---| "MAP_EDITOR_DRAW"           # fn(next): once per frame of the map editor's map, after the map's squares and before the toolbox, the plane buttons, and the hover box. Draw with coe5.ui.drawLine, drawText and drawRect: before next lands over the map and under the toolbox, after next over everything but the hover box. coe5.mapView says where each square is. next returns nothing.
---| "MAP_DRAW"                  # fn(next): once per frame of the world map in a player's turn, after the squares and the units and before the top bar, the commander panel, and the hover box. Draw with coe5.ui.drawLine, drawText and drawRect: before next lands over the map and under the game's panels, after next over everything but the hover box. coe5.mapView says where each square is. next returns nothing. Windows only for now: on Mac coe5.wrap returns false.
---| "BATTLE_DRAW"               # fn(next): once per frame of a battle's screen, after the battlefield and its units and before the battle's GUI. Draw with coe5.ui.drawLine, drawText and drawRect here; after next, over everything. Take a click on what you drew in a BATTLE_WAIT wrap, after next, with uiPointerX, uiPointerY and mouseButtons.
---| "MESSAGES_WAIT"             # fn(next, block, mode): each frame of the Messages screen, as a human turn starts (View messages shares it). next returns the clicked id; return coe5.box.messagesOk to close it, as the player's Ok does.
---| "WARN_WAIT"                 # fn(next, block, mode): once per click on a notice such as "<name> has been eliminated" (block 1). Only a timed box runs each frame (block 0). The End Turn warning is a message box, MESSAGE_BOX_WAIT. next returns the clicked id; return coe5.box.warnOk to press its Ok.
---| "MESSAGE_BOX_WAIT"          # fn(next, block, mode): each frame of the game's message box (the End Turn Warning, and any question the game asks with one or two buttons). next returns the clicked id, 0 for none; return coe5.box.firstButton, secondButton or cancel to answer it as the player would. Its text reads as messageBoxText meanwhile. Windows only for now: on Mac coe5.wrap returns false.
---| "TOP_BAR_INCOME"            # fn(next, player, resource, income): the "+income" the map's top bar draws after one of the player's resources (0 Gold to 13 Lifeforce, as playerResource; not the gems or the trade points). Return the number to draw; next returns the game's. Only the drawn number changes: the income the game pays, which the AI reads, stays the game's. Windows only for now: on Mac coe5.wrap returns false.
---| "SQUARE_PANEL_LINE_BREAK"         # fn(next, right, limit, line): an icon of the resource row in the square's panel at the bottom of the map (one icon for each unit of the square's income) would end at right, past limit, the screen's width, in the game's screen units, on line number line of the row (1 the first). Return 1 to start a new line with it, 0 to keep it on the line; next returns the game's 0. The panel grows up a line for each.
---| "UNIT_ARMOR"                # fn(next, unit): the unit's armor as the game works it out for this call (its unit stats screen, a weapon's hit, the battle's setup and every strength sum read it). Return the armor the game uses; next returns the game's. Another unit in next is refused (unit_changed).
---| "UNIT_RETURNS"              # fn(next, unit): whether the unit comes back from death (immortal, reforming), as the AI's conquest and gather and the damage step ask it. Return true or false (or 1 or 0); next returns the game's 1 or 0. Another unit in next is refused (unit_changed).
---| "AI_COUNT_CITADELS"         # fn(next, player): the citadels the AI counts for a player, for its gather, its move (desperate play, conquest) and the month's and the game's statistics. Return the count the game uses; next returns the game's. Another player in next is refused (player_changed).
---| "MOVE_INDEPENDENT_OR_STUPID_ARMY"     # fn(next, player, x, y): one step at most per turn for an independent army or a human or AI player's `stupid` units. The game passes its move flags on without showing them to the script. Don't call next and the army stays where it is this turn, as a hold or a stationary army does. Another player or square in next is refused (player_changed, square_changed). The result is nil.
---| "SQUARE_CITADEL"            # fn(next, player, x, y): whether the square is a citadel for the player (-1 for any class), as the game's citadel counts, the AI's recruiting and its conquest ask. next returns the game's answer, true or false; return true or false for the game to use. On Mac a wrap takes the uses that pick a random square for a mark and for a ritual; the game's other uses keep its answer.
---| "SQUARE_FORT_PARTS"         # fn(next, x, y): the fortification of a square: its terrain's, as some enchantments change it. The low byte is the battle map's number (batmap), 512 the walls, and the gates follow: 1024 woodengate, 2048 irongate, 4096 enchantedgate, 8192 bramblegate, 16384 barricade, 32768 earthbarricade, 65536 cloudgate. The game counts no walls as fort level 0, walls with an iron, enchanted or cloud gate as 2, and other walls as 1. The battlefield, the square's battle strength, the overrun check, the square info window and the AI's troop and recruit choices ask it; a ritual's fortreq and nofortreq don't. next returns the game's bits; return the bits the game then uses.
---| "SQUARE_WATERLIKE"          # fn(next, x, y): whether the square counts as water for world generation, the AI's routes and the battles (true off the map). next returns the game's answer, true or false; return true or false for the game to use.
---| "SQUARE_OPEN_LAND"          # fn(next, x, y): whether the square is open land, as world generation picks squares for its sites. next returns the game's answer, true or false; return true or false for the game to use.
---| "SQUARE_LIBRARY_LEVEL"      # fn(next, player, x, y): the library level at the square for the asking player: its terrain's library bits plus that player's library enchantments there (the squareLibraryLevel value uses the square owner's instead); 4 and up halves the library's gold. next returns the game's level; return the level the game then uses.
---| "BATTLE_EDITOR_WAIT"        # fn(next, block, mode): each frame of the battle map editor, which opens only with the --batmapeditor launch option. The game passes block 0 and mode 2. next returns the clicked id, 0 for none: 1 quit, 2 Random Terrain (opens the terrain picker and reloads the field), 3 home, 4 select monster, 5 clear all, 6 center line, 8 load, 9 save, 20 to 23 shift the field's contents one cell, 24 the shortcut list, 25 ground edit mode, 26 Choose Background, 27 to 31 edit the cell under the pointer or change mode. Return another id to act on it.
---| "RECRUIT_WAIT"              # fn(next, block, mode): each frame of Recruit (block 0, mode 0). next returns 0 for none or: 1 leave (Esc, Enter, r), 2 shortcuts (?), 3 and 4 clear auto-recruit here or everywhere (c, v), 5 and 6 previous or next location (Left, Right), 100 + n offer n (coe5.shopOffers; buys only with a real left click, so use coe5.buyShopOffer with coe5.recruitScreen and return 0), 300 + n toggle auto-recruit for offer n, 1000 + n location n (keys 1 to 9). Right clicks are negated: -(100 + n) opens the monster card, -(1000 + n) selects and centres on the location.
---| "VIEW_ARMY_WAIT"            # fn(next, block, mode): each frame of the army view, the battlefield of one square's army with both sides deployed: a right click on an army, coe5.viewArmy, and a LAN client's waiting screen. No battle follows. The game passes block 0 and mode 6. next returns the clicked id, 0 for none: 1 leaves (Enter, Esc), 3 the shortcut list, 4 highlights the units with magic items.
---| "BATTLE_UNIT_LIST_WAIT"            # fn(next, block, mode): the battle's unit list (F1). next returns 0 for no click, 1 or -1 to close, 2 to toggle Show all (terrain units too), 3 to toggle Only show commanders, 4 for keyboard shortcuts. Ids 10 to 89 sort by column, repeated clicks reverse the order. Windows also runs this for clicks that only sort. A unit row opens its stats (100000 + unit index, or its negative). An index past the last unit gives 0 (lua_refused reason=unit_past_table). Other ids close the list.
---| "KEYBOARD_SHORTCUTS_WAIT"   # fn(next, block, mode): the Keyboard Shortcuts screen waiting for a click: the Game Menu's, and the ? key's on each screen that has one. The game passes block 1 and mode 0, so it runs once a click. next returns the clicked id: 1 closes the screen, any other draws it again.
---| "TOOLTIP_LINE_DRAW"         # fn(next, text, index, red, green, blue, alpha): one line of the hover text box at the bottom of the screen, on every frame it shows. text is the line as the game cut the hover text to the box's width, index its place (0 the top line; the game draws them from the last up), and red, green, blue, alpha its colour, 0 to 1 (the game's white, 1 1 1 1). next(text, index, red, green, blue, alpha) draws it in the colour you pass. Pass text and index as they came: other ones are refused (lua_refused reason=text_changed or index_changed) and the line's kept. next returns nothing.
---| "AI_EXPLORE"                # fn(next, commander, battleStrength): an AI player's exploration target for one commander, during its moves; battleStrength is the commander's strength. next(commander, battleStrength) returns the game's choice: score, x, y (x and y coe5.aiMove.noSquare for none). Return score, x, y to send the commander to any square of the world, on any plane (the game routes it, through portals too); return score alone to keep next's square; return nothing to keep next's choice. The game runs this only while the commander's earlier steps (rally, friendly move, conquest) scored below coe5.aiMove.exploreBelow, and keeps the square only when the score is above their best (commanderAiMoveKind is coe5.aiMove.target when one of them picked a square, at commanderAiTargetX and Y); a score of coe5.aiMove.farExploreBelow or more also skips the game's far exploration. A square off the world or on no plane, a score above 0 with no square, or values that aren't whole numbers are refused (lua_refused reason=off_map, no_plane, no_square, not_a_score, not_a_square, out_of_range) and next's choice kept; another commander in next is refused (commander_changed).
---| "AI_RALLY"                  # fn(next, commander, battleStrength): the AI's rally step for one commander, the first of its steps: a square of the player's where its other commanders' armies could join this one. Takes and returns what AI_EXPLORE does, with the same refusals; the game keeps the square when the score is above 0, and the move is then coe5.aiMove.target.
---| "AI_FRIENDLY_MOVE"          # fn(next, commander, battleStrength): the AI's move to a square a teammate owns, after AI_RALLY; the game drops a square where an enemy army near it is much stronger than battleStrength. Kept when the score is above the rally's; as AI_RALLY otherwise.
---| "AI_CONQUER"                # fn(next, commander, battleStrength): the AI's conquest step, after AI_FRIENDLY_MOVE: a square to attack or take, among those the player has seen; -999 for none. Kept when the score is above the earlier steps' best; as AI_RALLY otherwise.
---| "AI_FAR_EXPLORE"            # fn(next, commander, battleStrength): the AI's far exploration, after AI_EXPLORE, run only while the best score is below coe5.aiMove.farExploreBelow: an unseen square anywhere. Kept when the score is above the best, and the move is then coe5.aiMove.explore. As AI_RALLY otherwise.
---| "AI_RITUAL_CANDIDATE"       # fn(next, commander, ritual): one candidate of the AI's ritual plan choice for a commander with no plan (commanderRitualPlan 0), after the game's income, "rare", "never plan this" and other data reasons passed it. next(commander, ritual) runs the game's pointless check of it (the corpses and resources the ritual needs at the caster's square), and CoE5SE's (a ritual with raisecorpses or a far raise whose raises find no corpse there, as an AI's raise takes them), and returns true when the ritual isn't pointless, false when it is. Return false to veto the candidate (the game drops it as "pointless" and draws the next); return true or nothing to keep it, which leaves the decision to the game: a kept candidate always gets next's answer, called for you if the wrap didn't, so a wrap can veto but never plan what the game drops. A kept candidate is not yet planned: after the wrap the game still checks it is not bad for the AI, can be cast, has the ritual's terrain seen near enough, and meets its time and location rules, and drops it if any fails. Another value is refused (lua_refused reason=not_a_boolean) and keeps; another commander or ritual in next is refused (commander_changed, ritual_changed). A wrap that errors keeps. coe5.aiScrapRitualPlan works inside it.
---| "AI_RECRUIT"               # fn(next, player): an AI player's recruiting step, once a turn inside AI_TURN's next and before its commanders move. next(player) runs the game's buying: from the player's offers (coe5.shopOffers) at its citadels, keeping gold for the game's save target (10 turns of gold income, at most 250). Skip next and the game buys nothing this turn. coe5.buyShopOffer buys inside it, before or after next. next returns nothing.
---| "AI_GATHER_TROOPS"         # fn(next, commander): the AI's troop pick-up for one commander, before each of its move steps: next(commander) takes the free troops on its square that may join it, or leaves some ranged troops behind if none are free. It leaves 20% on a citadel (60% with fewer than 2 citadels), at least 10% on terrain giving 4 gold or more, at least 50% where one of the player's immortals reforms, and no share elsewhere. Don't call next to skip it: the commander takes and leaves nothing this step, and the troops stay free for another commander there. Another commander in next is refused (commander_changed). A wrap that errors runs it. coe5.aiScrapRitualPlan works inside it.
---| "AI_PICK_UP_LONE_COMMANDER"          # fn(next, commander, unit): the AI's pick-up of one lone commander (unit is its unit) into the army of commander, a caster of a higher ritual level on its square, after the game's checks passed it: from then on the lone commander and its followers follow commander and never move independently again. next(commander, unit) joins them and returns how many units joined; don't call it (return 0) to keep the lone commander free. Another commander or unit in next is refused (commander_changed, unit_changed). A wrap that errors runs it. coe5.aiScrapRitualPlan works inside it.
---| "AI_SPLIT_ARMY"             # fn(next, commander, minUnits): the AI's split of a commander's army, at the end of its routine before its moves, in 25% of the calls: with minUnits units or more following it (the vanilla value is 240), the best commander that follows it leaves with some of its troops (each troop of strength up to 100 to 299 with a 10% chance, in two passes, until the larger of a fifth and 40 to 99 units went). minUnits is the game's minimum for this call; next(commander, minUnits) runs the split with the minimum given, 1 or more, for this call only (lua_refused reason=out_of_range keeps the game's). Don't call next to skip it. No commander follows another unless the AI picked it up (AI_PICK_UP_LONE_COMMANDER), so with none nothing splits. Another commander in next is refused (commander_changed). A wrap that errors runs it. coe5.aiScrapRitualPlan works inside it.
---| "AI_MOVE_BATTLE_STRENGTH"            # fn(next, commander): the strength the AI commander's route takes for one move step, right after AI_GATHER_TROOPS and before the game routes it to the square its steps kept. next(commander) returns the game's, the strength of the commander's army. The route won't end on a square whose army is stronger than the strength allows (times 100, divided by aiAttackOddsIndependent, aiAttackOddsAi or aiAttackOddsHuman by that army's owner, less 15, aiAttackMargin's value), so return a larger one, such as several commanders' strength together, to let it route onto a stronger army; the square itself was picked by the steps. Returns a whole number from -1 to 21474836, as coe5.routeCost's battleStrength; another value is refused (lua_refused reason=not_a_number or out_of_range) and next's kept. Return nothing for next's. Another commander in next is refused (commander_changed). coe5.routeCost works inside it. A wrap that errors gives the game's.
---| "AI_TERRAIN_HAZARD_STEP"         # fn(next, commander, dx, dy): whether an AI commander's step from its square by (dx, dy) is refused ("aborted dangerous move"), in the AI's move loop and in the independents' wandering moves: the Void off its plane, frozen water in Winter or Spring with 2 or fewer turns of the season left, an army with burnforest 100 or more entering flammable terrain while the commander's fire resistance is below 100, Dispersing Clouds without flying, the sky or water while Fatigued. The game takes the highest burnforest among commander and followers. In Winter the fire test waits until the commander has spent action points. Fire resistance, flying and Fatigued come from the commander alone. next(commander, dx, dy) returns the game's answer, 1 to refuse and 0 to let the step go; return either. Another commander or step in next is refused (commander_changed, step_changed). A wrap that errors gives the game's.
---| "AI_MAKE_GUARDS"            # fn(next, player, x, y, count): turns count units into guards that stay on (x, y). At game start (-1, -1) means anywhere. Each player gets 2 plus the army scale divided by 5, rounded down. Humans and low AI levels get 4. AI scale is twice the level plus 6, at least 10 (level 5 gives 5 guards). The AI also makes 1 guard on each square defended with Enchanted Gate, Mirror Wall, Wall of Torment or Murderous Mist. Pass next a count of at least 1, or skip it for none. A lower count (out_of_range), another player or square (player_changed, square_changed) or a wrap error keeps the game's choice.
---| "AI_RITUAL_TARGET"          # fn(next, commander, ritual): the square an AI commander casts its planned ritual at, from up to 25,000 random squares of Elysium, the Sky and Agartha: aitarg 1 needs a seen square with an enemy player's army (slots 0 to 23). aitarg 2 needs a seen square with at least 5 corpses and either terrain group -33 (somewhat important) or an enemy player's army in view there now. Other values take the first square. For every aitarg, effect 1115 sets a minimum battle strength on the square. next(commander, ritual) returns 1, x, y for a square found, 0 for none (the plan waits). Return 1, x, y for a square on a plane, or 0 for none; 1 with no square, a square off the map or off every plane, or another value is refused (lua_refused reason=no_square, off_map, no_plane, out_of_range, not_a_score, not_a_square) and next's kept. Return nothing for next's. Another commander or ritual in next is refused (commander_changed, ritual_changed). A wrap that errors gives the game's.
---| "GEN_DECORATE_SQUARE"           # fn(next, x, y): one square's random special terrain by its terrain (villages, farms, mines, ports; towers, castles and ancient ruins only on Elysium): in world building, a map file's random squares, and the map editor's Create Fancy Terrain. next(x, y) places them; don't call it to keep the square as it is. Another square in next is refused (square_changed). A wrap that errors runs it.
---| "WEAPON_HIT"                # fn(next, attacker, target, weapon, damage, value, dmgtype): one hit's damage, after MR checks and weapon flags and before double-damage rules: in a battle, on the map for a square's fire, lightning (Terrain Shock) and poison (inside SQUARE_UPKEEP), and for the seventh seal's apocalypse (one hit on each living unit on Elysium). attacker is -1 for hits with no unit (check attacker >= 0 first): map fire (weapon 202 Terrain Fire, value half square fire strength), lightning (807 Terrain Shock, value 5), poison (715 Terrain Poison, value 5), apocalypse (weapon 15, dmgtype 12, value 1 Diseased), and battle traps, walls and clouds (35 Poison, 738 Disease Cloud, 824 Desolation Cloud). value is the attack row's dmg (999 on the kill spells; a mask of bits only for damage type 12, afflictions, or 13, benefits, low 32 bits); dmgtype is the weapon's damage type, and a type the game doesn't have takes its plain damage. Return the damage the hit does: 0 makes the hit and its effect do nothing. next returns CoE5SE's answer (killres, polymorphres, petrifyres, doesntaffect and the rest). Runs on every hit: keep it quick.
---| "BATTLE_TARGET_CHECK"       # fn(next, unit, type, weapon, value, target): the battle AI asking whether a target is worth a spell or a mind weapon (a weapon with the mind flag, charm and enslave among them), each battle round and in a replay. unit is the caster or attacker, weapon its weapon and target the unit aimed at; type and value are the attack's, to pass on. target is below 0 when the game draws the target itself inside the check: the wrap still runs, and can't tell which unit was drawn. next returns the game's and CoE5SE's answer: coe5.target.useful (1); -2 for a target already affected, immune, too brave for fear or too healthy for a heal; coe5.target.notAffected (-3) when the weapon wouldn't affect it; -10 for no target. Return coe5.target.notAffected to make casters pass the target over.
---| "BATTLE_TARGET_CELL"      # fn(next, unit, spell, weapon, type, value): the battle cell an attack or spell aims at, for every unit of every side: each weapon attack (up to 5 tries), each spell (up to 50 spell picks), each later shot of a weapon or spell, and a strike sent to cell 999, 999. spell is -1 for a weapon's attack and weapon -1 for a spell's; type and value are the attack's (value its low 32 bits). next(unit, spell, weapon, type, value) returns the game's pick, useful, x, y, already including scatter and a blind attacker's shift (x, y -1, -1 for no cell). Return useful, x, y to aim there: useful above 0 (coe5.target.useful) sends the shot straight to that cell with no scatter or range recheck (though the hit can still fail from bad sight, blindness, flying, air shield, ethereal, luck, mirror image, magic resistance, or the unit moving before WEAPON_HIT); 0 or below looks again, then gives up. useful alone keeps next's cell; return nothing for next's. Invalid cells or values are refused (lua_refused) and next's kept. Draw no random numbers in the wrap: a LAN client fights the battle again and must pick the same cells.
---| "BATTLE_SPELL_PICK"         # fn(next, unit, path): the spell a caster's spell attack casts in a battle, picked at random among its memorized spells of that path (path is a magic path's number, listed under Game words and numbers); the attack asks again, up to 50 times, until the spell has a target. Return another spell (any spell the table holds, known or not) or -1 for none; nothing for next's. Another number is refused (not_a_spell, not_a_number) and next's kept; another unit or path in next is refused (unit_changed, path_changed). A wrap that errors gives the game's.
---| "CEREMONY_PERFORM"          # fn(next, ceremony, commander, targetPlayer): one of the Voice of El's ceremonies, a player's (the Ceremonies screen, a map order) or the AI's. ceremony is the game's number for it: match it by coe5.get("ceremonyName", ceremony), never by the number. targetPlayer is the player a Start Crusade goes against, -1 for every other ceremony. next(ceremony, commander, targetPlayer) is the game's: it checks the rank, limits and cost (and does nothing when one fails), charges the cost and action points, and does the ceremony. Skip next and none of it happens: no cost, no action points, no effect, and no message. Code after next adds more effects. Another ceremony, commander or target in next is refused (ceremony_changed, commander_changed, target_changed) and the game's kept. A wrap that errors runs it.
---| "CEREMONY_COSTS"            # fn(next, commander): the game works out every ceremony's cost for a priest of El: at the top of the Ceremonies screen, before a map order's ceremony, and before the AI's. After next(commander), coe5.get("ceremonyCost", ceremony) holds each one and coe5.set("ceremonyCost", ceremony, value) changes it: the screen shows that cost, the ceremony checks and charges it, and the AI weighs it, until the next time the game works them out. The game multiplies some: Break Seal's by the seal's number (1 for the first), Bolster Devotion's by one more than the player's earlier Bolster Devotions, Increase Divine Favor's by the level it raises the favor to, Convert Settlement's by a fifth of the square's gold income (its action points too). Each is gold, or relics for Break Seal, Bolster Devotion and Increase Divine Favor. Another commander in next is refused (commander_changed).
---| "SEAL_BREAK"                # fn(next, player, seal): one of the Seven Seals breaking, by a player's Break Seal ceremony or an item, player that player; seal is the seal it breaks, 1 to 7. Inside the wrap the seals broken are still seal - 1; next(player, seal) breaks it, as the game does. Skip next and the seal stays unbroken, so none of what follows from it happens (its event, SEAL_EVENT; El's minions for the Voice of El players get no stronger), and the next Break Seal ceremony breaks the same seal again. The ceremony's cost and action points are spent either way. To break the seal but replace its event, wrap SEAL_EVENT instead. The seals the game breaks by itself at a month's end ("Cardinal Intervenes", "Heavenly Surge of Power") don't come here. Another player or seal in next is refused (slot_changed, seal_changed). A wrap that errors breaks it.
---| "SEAL_EVENT"                # fn(next, unusedPlayer, seal): a broken seal's event, at a month's end: the month after it broke, one seal a month in order when several broke, whoever broke it (a ceremony, an item, or the game at a month's end), once per seal. seal is 1 to 7; the game's events: none for the first two, an Apocalyptic Rider for the third to the sixth ("The apocalypse is coming closer"), the Apocalypse for the seventh. unusedPlayer is always -1: the game keeps no record of who broke a seal. next(unusedPlayer, seal) lets the game run its event, which it does once every wrap has returned (so code after next runs before the event); next returns nothing. Skip next to replace the event with the script's: the seal stays broken, its event counts as done and never comes back, and the next seal can be broken as before. What the wrap returns isn't read. Another player or seal in next is refused (slot_changed, seal_changed). A wrap that errors runs it.
---| "UNIT_BATTLE_STRENGTH"     # fn(next, unit, monster, hp): the battle strength of one unit as the game sums it, 0 to 1000: unit -1 counts the bare monster (no armor, items or afflictions), monster -1 the unit's. hp is current Hit Points, except the game uses maximum Hit Points to pick which unit to show on a square. For unit -1 it uses the visible monster and caps current Hit Points at that monster's maximum. The starting value is hp * (100 + 40 * armor) / 100. hp doesn't affect the attack contribution. Below 1 hp every unit gives 0. A ship with at least 1 hp gives 1. Every unit's, square's and commander's battle strength adds it up, the AI's too. next returns the game's; return another whole number for the game to use. A unit or monster outside the tables is refused (lua_refused reason=out_of_range) and the game's kept. The reads unitBattleStrength, squareBattleStrength and commanderBattleStrength show a wrap's numbers; a call of the site from the wrap's code goes to the game unwrapped.
---| "SQUARE_BATTLE_STRENGTH"   # fn(next, player, x, y): the battle strength of the player's team on (x, y) (0 for enemies alone, player -1 counts every unit), raised by the fort when over a tenth of them are ranged: what the AI's conquest, routes and strength memory ask. next returns the game's; return another whole number for the game to use. A player, x or y outside the game's tables is refused (lua_refused reason=out_of_range) and the game's kept. The sums of unit battle strength inside it take UNIT_BATTLE_STRENGTH's answers. The AI's strength memory (squareRememberedBattleStrength) stores a wrap's number, and the squareBattleStrength read shows it. A call from the wrap's code goes to the game unwrapped.
---| "COMMANDER_BATTLE_STRENGTH" # fn(next, commander, flags): the battle strength of the commander's unit plus each unit following it, as the game asks it for the AI's plans, ritual and army checks: every call but the move loop's route, which AI_MOVE_BATTLE_STRENGTH keeps. flags is the game's second argument on Windows (0 counts every follower, else only those whose move flags hold every bit); Mac's copy takes the commander alone. next returns the game's; return another whole number for the game to use. A call from the wrap's code goes to the game unwrapped.
---| "PLAYER_ABILITY"           # fn(next, player, ability, sum): a player's value of an ability as the game reckons it. An ability is a numbered trait a class, a monster or an item carries, and ability is the number of its .c5m word, 0 to 1501 (the value playerAbility and playerAbilitySum read). The class's value counts first, then the largest (sum 0) or the total (sum 1) over its living units. The income functions, the AI, the shops and the recruit screen ask it. next returns the game's; return another whole number for the game to use. A player outside the slots is refused (lua_refused reason=out_of_range) and the game's kept.
---| "UNIT_STATE_FLAGS"         # fn(next, unit): the unit's state bits with its items' (the value unitStateFlags reads; every bit is listed under Game words and numbers), as the game tests them for armor, moves, battles and the AI. next returns the game's; return another whole number for the game to use. A unit outside the table is refused (lua_refused reason=out_of_range) and the game's kept.
---| "COMMANDER_MOVE_FLAGS"          # fn(next, commander): the move flags of a commander's army as the AI's explore, conquest and routes test them (the value commanderMoveFlags reads). next returns the game's; return another whole number for the game to use. A commander outside the table is refused (lua_refused reason=out_of_range) and the game's kept.
---| "SQUARE_MOVE_COST"              # fn(next, commander, x, y, tunnelMode): cost to enter (x, y) on a step or route, including AI and displayed routes. 1000 is 1 action point, 99999 impassable. A step costs min(10, cost / 1000). Forest Move and Jungle Move take off 2000 (1000 for a huge army), down to 1000. tunnelMode matters only for cost 99 terrain (Cave Wall, Moist Cave Wall, Impassable Mountains). Routes pass 1 for tunnelling armies (5000 straight, no diagonal), otherwise 0 (3000 with passwall, else 99999). After checking entry, the game steps with -1 (5000 with tunnel, 3000 with passwall, else 1000). Pass tunnelMode unchanged. next returns the game's cost. Return a whole number to change it, at least 1000 for entry. An invalid commander or off-map square keeps the game's cost (lua_refused reason=out_of_range).
---| "UNIT_PATH_LEVEL"          # fn(next, unit, path): the best level of the unit's spell attacks of a path (-1: any path) with the path's boosts, as the game's library and memorized spells reckon it (the value commanderSpellLevel reads): 0 for a unit with no spell attack of the path, since boosts never give a path. A spell attack in battle asks UNIT_PATH_BONUS, not this. next returns the game's; return another whole number for the game to use. A unit outside the table is refused (lua_refused reason=out_of_range) and the game's kept.
---| "UNIT_VISIBLE_TO"          # fn(next, player, unit, x, y): whether player sees the unit standing on square (x, y): 1 for one of the player's units or one without stealth, else by scrying and spiritsight, as the map's army draw, the army screens, the spy catch and the AI decide it (the value unitVisibleTo reads). next returns the game's, 1 or 0; return another whole number for the game to use. A player, unit or square outside the game's tables is refused (lua_refused reason=out_of_range) and the game's kept.
---| "RESOURCE_AVAILABLE"       # fn(next, player, costType, x, y): what a player has of a cost type where the game's screens ask (the top bar, the Recruit screen, can-afford), cost types 0 to 18 as commanderCostOnHand reads them, except 14 (humanoid corpses) and 17 (all corpses), which always read 0 here. Changes what the screens show; a ritual's cost check stays vanilla and a cast pays what it checked. next returns the game's; return another whole number for the screens to use. A player, cost type or square outside the game's tables is refused (lua_refused reason=out_of_range) and the game's kept. On Mac a wrap takes only the Recruit screen's checks of expendable units and goblins (cost types 16 and 18) when an offer is bought; the game's other uses read the stock directly and keep its answer.
---| "UNIT_TRAIT_FLAGS"         # fn(next, unit): what the unit is: its trait flags (the value unitTraitFlags reads: human, undead, stealth, the shields), the manual's resistance bitmask that resrestrict and resreq test; how a unit moves is UNIT_MOVE_FLAGS. The trait flags are its monster's with its items' and benefits' bits. next returns the game's; return another whole number for the game to use. Windows and Mac hook the function itself when a script first wraps it, so a wrap runs for every call of it that isn't inlined into its caller: keep it short. A unit outside the table is refused (lua_refused reason=out_of_range) and the game's kept. A shield, large shield or magic shield (2^27, 2^28, 2^31) a wrap adds also counts in the battle's deploy score, as the monster's does; one the game already gives the unit (an item's) stays the game's.
---| "UNIT_MOVE_FLAGS"               # fn(next, unit): how the unit moves: its move word (the value unitMoveFlags reads: flying 1, fast 16, stationary 2^35); the trait flags unitTraitFlags reads are UNIT_TRAIT_FLAGS. The move word is: its monster's with its items' and some abilities' bits. next returns the game's; return another whole number for the game to use. Windows and Mac hook the function itself when a script first wraps it, so a wrap runs for every call of it that isn't inlined into its caller: keep it short. A unit outside the table is refused (lua_refused reason=out_of_range) and the game's kept. Fast (16) or battlefast (2^33) a wrap adds gives a second move each battle round, and teleport (2^39) the battle's blink, as the monster's words do; one the game already gives the unit (an item's) stays the game's.
---| "RITUAL_CAN_CAST"          # fn(next, commander, ritual): every cast check of a ritual, where ritual is the ritual's number: the ritual screen's for a row, the AI's for its plans, a repeated ritual's. next returns the game's answer with castermaxcast: 1, or a reason at 0 or below (coe5.ritual.reasonMirror needs a mirror monster, reasonMaxcast cast as often as maxcast allows, reasonImmortal an immortal caster, reasonMastery no more rituals at this mastery level, reasonPlane the wrong plane). In Lua, 0 and negative numbers count as true, so test == 1. Return 1 to let the commander cast, a reason to hold it back; the ritual screen shows the reason's text. A commander or ritual off the tables in next is refused (out_of_range) and the vanilla value goes on.
---| "RITUAL_LOCATION_CHECK"    # fn(next, commander, ritual, x, y): every location check of a ritual, where ritual is the ritual's number (its terrain, the units and enchantments its rules count, its trade and guild rules): the ritual screen's, the AI's, a repeated ritual's, the castable-anywhere test's. x and y are the square asked about, -999 and -999 for the caster's square. next returns the game's answer: 1, or a reason at 0 or below (-2 needs a certain type of unit, -3 more trade points than guilds, -4 no guild here). In Lua, 0 and negative numbers count as true, so test == 1. Return 1 to let the ritual be cast there, 0 or below to hold it back. The ritual screen tests the ritual's terrain itself (ritualTerrainAt), so a row it greys for the terrain is opened at RITUAL_SCREEN_ROW. A square that is neither -999, -999 nor on the map in next is refused (out_of_range).
---| "CEREMONY_SCREEN_ROW"       # fn(next, id, costRightEdge, costColumns, name, costType1, cost1, costType2, cost2, costType3, cost3, costType4, cost4, hover, apCost, castable, mirrorMonster, mirrorText): one row of the Voice of El's Ceremonies screen, with RITUAL_SCREEN_ROW's arguments (the game draws both screens' rows alike). id is the ceremony + coe5.ceremony.rowUsable when the priest may perform it (the number CEREMONY_PERFORM gets, which ceremonyName names), or + coe5.ceremony.rowGreyed when greyed out (the game gives a greyed row no id; CoE5SE numbers it while a script wraps here, so coe5.get("hoveredId") tells the rows apart). hover is a greyed row's reason, the game's words, and "" on most rows the priest may perform; each cost is gold (costType 0) or relics (12), as the game charges it; castable is 1 when usable and 0 when greyed (drawing only); mirrorMonster is always -1 with mirrorText "", apCost is 1 (no icon), costColumns is 2, and costType3 and costType4 are -1; pass costRightEdge and costColumns unchanged. Skip next to hide the row. On Windows the game draws five of the rows with a separate copy of the row code, over which CoE5SE writes the call, so a wrap sees every row on both builds. In next, a mirrorMonster past the last monster or a costType above 50 is refused (lua_refused reason=out_of_range) and the game's value kept. next returns nothing the game uses (nil).
---| "CEREMONY_SCREEN_WAIT"      # fn(next, block, mode): waits on the Ceremonies screen (block 1, so CEREMONY_SCREEN_ROW runs once per click; call next(0, mode) and return its result to lay out rows every frame). next returns: 1 Exit (Esc, Enter, p), 9 priest unit stats (-9 right click), coe5.ceremony.rowUsable + ceremony (11 to 29; returning it performs the ceremony after action point checks), a negative row id for description, or coe5.ceremony.rowGreyed + ceremony (redraws, like 0).
---| "UNIT_STRENGTH_BONUS"         # fn(next, unit): the bonus to the unit's Strength (unitStr), not its battle strength: what its items, afflictions and benefits add to its monster's str, added to each hit's damage unless the weapon has nostr; its stats screen shows the two together as Strength. Diseased, Weakened, Chest wound, Exhausted, Numbness, Debilitating wound and Death wish change it inside the game's function. next returns the game's; return another whole number for the game to use. The unit stays the game's (unit_changed).
---| "UNIT_MORALE"               # fn(next, unit): the unit's morale, as each hit, the battle's fear check and the battle AI read it. Battle fright and Feebleminded change it inside the game's function. next returns the game's; return another whole number for the game to use. The unit stays the game's (unit_changed).
---| "UNIT_MR"                   # fn(next, unit): the unit's magic resistance, as each spell hit, confusion's recovery and lifeforce drain read it. Feebleminded changes it inside the game's function. next returns the game's; return another whole number for the game to use. On Mac the primal animal test sums a separate copy, which keeps the game's answer. The unit stays the game's (unit_changed).
---| "UNIT_BATTLE_RANK"          # fn(next, unit): the unit's rank in battle, 1 front, 0 middle, -1 back, as the battle's setup and its target picks read it. Death wish and Battle fright change it inside the game's function. next returns the game's; return another whole number for the game to use. The unit stays the game's (unit_changed).
---| "UNIT_MAX_HP"               # fn(next, unit): the unit's most hit points, as hits, healing, the turn's upkeep, the AI and the battle token read it. Chest wound and Never healing wound change it inside the game's function. next returns the game's; return another whole number for the game to use. Windows and Mac hook the function itself when it is first wrapped, so a wrap runs for every call of it. The unit stays the game's (unit_changed).
---| "UNIT_PATH_BONUS"           # fn(next, unit, path): what the unit's boosts add to its level in a magic path: its magicboost and the path's pathboost, from its monster and items, less 1 when it is Feebleminded. A Triple Entity such as the Hooded Spirits loses 1 more per missing part on its square (up to 2) except in its special path. The bonus can be negative. A spell attack in battle asks it at each cast, and so do the unit stats screen and UNIT_PATH_LEVEL (the library, memorized spells, the AI), so a wrap here changes both. next returns the game's; return another whole number for the game to use. The unit and path stay the game's (unit_changed, path_changed).
---| "UNIT_BLINDNESS"            # fn(next, unit): 0 when the unit sees, 1 with one eye left, 2 blind, as each hit, each target pick and sight read it. Lost an eye and Blind change it inside the game's function. next returns the game's; return another whole number for the game to use. The unit stays the game's (unit_changed).
---| "UNIT_INCAPACITATED"        # fn(next, unit): whether the unit can't move, attack or weapon-attack this round (asleep, paralyzed, stunned, held, tree form, turned to gold, petrified, shackled), as each round and the battle token ask it. next returns true or false; return true, false or a whole number (0 false). The unit stays the game's (unit_changed).
---| "UNIT_FIRE_RESISTANCE"      # fn(next, unit): the unit's fire resistance, as fire hits, burning and the AI's routes read it (the value coe5.unitFireResistance reads). Tree form changes it inside the game's function. next returns the game's; return another whole number for the game to use. The unit stays the game's (unit_changed).
---| "BATTLE_ATTACK"                  # fn(next, unit, slot, spell): one unit's attack in battle rounds from 0 (item spells with slot -1, then attack slots 0 to 15 with spell -1 by initiative; unable-to-act checks run inside). Skip next to skip the attack. unit, slot and spell stay the game's. Exception to the general observe rule: coe5.observe before and after still run even when a wrap skips next.
---| "UNIT_BANISHABLE"           # fn(next, unit, weapon, attacker): what a banish hit (dmgtype 23) does to the unit, as the hit, the battle AI's target picks and the unit's Banishable line ask it. weapon and attacker are the hit's, or a target pick's weapon and caster; -1 for the unit stats screen. next returns the game's: 1 for an undead or demon off its home plane with banishsurv, 2 without, 0 for any other. Return coe5.banish.noEffect, .banished or .damage; anything else is refused (out_of_range) and the game's kept. The unit, weapon and attacker stay the game's.
---| "BANISH_DESTINATION"        # fn(next, unit, weapon, attacker): where a unit banished in a battle lands after it, by dmgtype 23 or coe5.battleBanishUnit. weapon and attacker are the hit's that banished it, -1 for none. next returns the game's plane, x and y: first the plane named by coe5.battleBanishUnit, then the unit's banish ability if no plane was given, otherwise the Inferno (4) for demons or Hades (5) for others. Without a chosen square the game picks a fitting one at random. Return a plane, 0 to planeLastIndex including mod planes, and a square of it, or a plane alone for a random fitting square; a square off the map or on another plane is refused (off_map, wrong_plane) and the game's kept. Runs on the host in a LAN game.
---| "IMMORTAL_REFORM"           # fn(next, unit, plane, applied): where, as what and for whom a dead immortal reforms. applied is true at the turn's reform, false when the AI asks where its returning units would reform as it plans its moves; give both the same answer. plane is the plane of the unit's square (at the reform, the square it died on), -1 for none. next returns the game's x, y, monster and owner: x and y -1 when it stays dead, monster and owner -1 when it keeps its current value. Return x and y, then a monster and an owner, each -1 or left out to keep the unit's; -1, -1 keeps it dead. A square off the map or on no plane, a monster the game makes no units of, or an owner that isn't a player slot is refused (off_map, no_plane, bad_monster, bad_player) and next's answer kept. The unit, plane and applied stay the game's. Runs on the host in a LAN game.
---| "UNIT_HEAL_RATE"            # fn(next, unit): how the unit heals between turns, as its player's turn start asks it of each unit that doesn't regenerate and isn't on Hades' no-heal path. next returns the game's rate: coe5.healRate.never for noheal without falselife, .fast for fastheal or an army heal spell (heallivingarmy, healhumanarmy, heal<trait>army), else .usual. Return coe5.healRate.never, .usual or .fast; anything else is refused (out_of_range) and the game's kept. The game works out the hit points from the rate; the unit stats screen and regeneration keep the game's. The unit stays the game's (unit_changed). Runs on the host in a LAN game.
---| "BATTLE_ATTACK_INITIATIVE"               # fn(next, unit, slot, weapon, init): the initiative of the unit's attack in slot (its place in the unit's weapon list). A high initiative strikes before attacks with a lower one. weapon is -1 for a spell attack. next returns the game's: the weapon's init, 1 for a spell, 8 for a Combat Caster's. Each battle round asks it of every attack and strikes from 10 down to 0, so an answer above 10 strikes at 10 and one below 0 at 0; the unit stats screen's Init column shows the answer as it is. The unit, slot and weapon stay the game's (unit_changed, slot_changed, weapon_changed).
---| "BATTLE_ADVANCE_UNIT"       # fn(next, unit, keepGatesShut): one unit's move in battle rounds from 0, before fear, auras, traps and attacks (fast units move twice; battleslow odd rounds, battleslow2 every fourth; BATTLE_CLOUD_STEP follows). keepGatesShut is 1 while siege defenders hold behind shut gates (defenders on their half stay on that side and don't teleport or burrow), else 0 (not an ambush; see battleAmbush). Neither unit nor keepGatesShut can be changed (unit_changed, ambush_changed). Skip next to hold the unit still this call; before and after observers still run when skipped (exception to the general rule).

---The game calls a script can watch with coe5.observe, and change with coe5.wrap. With coe5.observe,
---before(...) gets a copy of the arguments before the call, and after(result, ...) the call's result
---and the arguments after it (result nil where the call has none); what they return doesn't reach
---the game. With coe5.wrap, fn(next, ...) gets the same arguments: next may take other units,
---commanders, players, squares, monsters, items, rituals, planes, weapons and spells, each inside its
---table as it stands now (else lua_refused reason=out_of_range and the vanilla value goes on), and other
---amounts and switches; an argument marked `:kept` in the list stays the game's (reason=argument_kept).
---Where a site's result is nil, next returns nil to the script, an integer returned by a wrap still
---reaches the game unless the line ends with `Result kept.`, and returning nothing passes the game's
---answer (or 0 when next was skipped). Where a line ends with `Result kept.`, returning another value
---is refused (reason=result_kept) and skipping next gives the game 0; otherwise the wrap's result
---reaches the game (NEW_UNIT and RITUAL_FAR_SUMMON_UNITS take a unit or -1, BATTLE_RESOLVE a player, -1
---or -2). A wrap that skips next keeps the call from running, and its observers don't see it (except
---BATTLE_ATTACK and BATTLE_ADVANCE_UNIT, where observers still run).
---@alias coe5.ObservedSite
---| "RITUAL_SCREEN_LOCATION_CHECK"  # (commander, ritual:kept, x:kept, y:kept): the ritual screen's location check for one row, right before the row is drawn. ritual is the ritual's number, and x and y are -999, the caster's square. The result is 1, or a reason at 0 or below as RITUAL_LOCATION_CHECK gives it, after that site's wraps: wrap RITUAL_LOCATION_CHECK to change the answer. Result kept.
---| "RITUAL_SCREEN_CAN_CAST"    # (commander, ritual): the ritual screen's cast check for one row, right before the row is drawn. ritual is the ritual's number. The result is 1, or a reason at 0 or below (coe5.ritual.reasonMirror, ...) as RITUAL_CAN_CAST gives it, after that site's wraps: wrap RITUAL_CAN_CAST, which is every cast check, to change the answer. Result kept.
---| "GAME_START"                # (a:kept, b:kept): once before the first turn of every new or loaded game, single player and on a LAN host (loadedGame tells load from new, and "turn" holds the saved month). a and b are always 0 and 0. No result.
---| "MONTH_START"               # (kind:kept, text:kept): the "New Month" progress text, once a month after the month's update and before the new month's turns; "turn" already holds the new month. `kind` is always 0 (0 or more draws at once, below 0 throttles) and `text` is "New Month". Skipping next only hides the text; the update is already done. The result is nil.
---| "PLAYER_TURN_START"         # (player, quick): one player's start-of-turn step, humans, AI and independents (slots 24-30) alike; quick is 1 for AI and independents. No result.
---| "HUMAN_TURN"                # (player): a human player's turn; after runs when they end it. The result is nil.
---| "CLIENT_TURN"               # (player): a LAN client's turn, once its turn file has loaded; after runs when they end it. The result is nil.
---| "MODS_READ"                 # (): the game has read the mods (startup, leaving the Mods screen, a load, joining a LAN game). Content writes made here are made alike on every machine, and run again at each reading. No result.
---| "AI_TURN"                   # (player): an AI player's moves. No result.
---| "PLAYER_TURN_END"           # (player): the first step after a player has moved, where the game deletes that player's messages: once for each slot that moved, humans, AI players and the independents, in slot order. MOVE_WANDERING_MONSTERS, the loners, MOVE_STUPID_UNITS, the repeated rituals and the battles follow it. Result kept.
---| "GAME_OVER"                 # (winner): Game Over screens outside autorun and LAN games. winner is gameWinner, the last player's slot or one member of the winning team (see playerTeam). 999 means everyone was defeated, a negative number an unknown winner. A wrap can change winner to a slot from 0 to 31, or 47 with mod factions. No result.
---| "GAME_SAVE"                 # (path:kept, name:kept): the Game Menu's Save and both autosaves. A result above 0 means the game was saved; after can write the mod's data next to it.
---| "GAME_LOAD"                 # (path:kept, keepMods:kept): Load Game (main menu, LAN host setup, coe5.loadGame) or a save named on the command line (not a LAN client's turn load); GAME_START follows. keepMods is always 0 here (applies and reloads the save's mods). Result is 1 on load (an unreadable file exits the game).
---| "AFTER_GAME_TURN"           # (): once a month at month end, before MONTH_START (host only in LAN; turn already holds the new month). Inside next, season and seasonTurnsLeft update (read the old season before next, the new after, or wrap SEASON_NEWS to act between season change and world events), world events run, the month's two DO_ALL_FIGHTS run, units drown or crash-land, and squares are cleaned up. Skipping next drops the whole update. No result.
---| "DO_ALL_FIGHTS"             # (): fights every contested square (host only in LAN). Runs three times after each slot's moves (with RETURN_IMMORTALS after the first; skipped when the next slot is a teammate, so consecutive teammates share the three runs after the last), and twice inside AFTER_GAME_TURN (where activePlayer is 32, versus the slot number after a slot's moves). Count from 0 in PLAYER_TURN_END (the third run is last before AUTO_RECRUIT); after AFTER_GAME_TURN's next (or in RECYCLE_UNITS / MONTH_START), every fight of the month is over. No result.
---| "MOVE_ALL_INDEPENDENTS"     # (player): Moves one independent faction's armies (slots 24 to 30). This ends the Celestial move. Hades can still raise dead around Monuments and an active Inferno can still send or gather demons. No result.
---| "CONQUER_SQUARE"            # (x, y, player): a player takes the square: an army that took it (world population included), the month's update, a ritual, or a unit's step. The result is nil.
---| "BATTLE_RESOLVE"           # (x, y): one battle on the square, its rounds to a winner; the field is built and both sides deployed before it. The result is the winner's player, -1 for none, -2 when no side is left.
---| "BATTLE_ROUND"              # (): a battle round starts (battleRound holds it), before starvation, movement and attacks; a replay's rounds too (battleReplay). No result.
---| "DAMAGE_UNIT"               # (unit, damage): damage comes off a unit's hp (below 0 heals); its death runs inside when the hp falls to 0 or below. In battle and out of it; a replay's too (battleReplay); not a meteor's kills. The result is nil.
---| "BATTLE_ATTACK"                  # (unit, slot, spell): one unit's attack in battle rounds from 0 (attack slot 0 to 15 with spell -1, or slot -1 with an item's spell; DAMAGE_UNIT runs inside for hits). Result is nil. A wrap may skip it (coe5.Site); unlike other observed sites, before and after observers still run on skipped calls.
---| "EXECUTE_RITUAL"            # (casterUnit, ritual, x, y, percent, pay): a ritual is cast: the Rituals screen, the AI, repeated rituals, a cast by name, world building on Elysium. casterUnit is the caster's unit, not its commander number (find the commander by matching commanderUnit against casterUnit; unitCommander is the commander a unit follows, which is different). x and y are the target square, which only a ritual with chooseloc, chooseterrloc or choosefxtarg reads: any other works at the caster's square, and x -999 lets the caster pick. percent is the cost percent, 100 normally and the Sacrifice Level for a varcost ritual. pay is nonzero when the cast pays the costs, 0 when the caller paid first, as every AI cast does. The result is 1 for a cast, or a negative number when nothing was cast: -1 refused, -2 or -3 nothing to work on (-3 most often no target unit or place), and rarer failures down to -9.
---| "NEW_UNIT"                  # (x, y, player, commander, monster): Creates a unit for player at (x, y) under commander (-1 for none), including recruits, summons, population and splits. Check before indexing. Recruitment previews use (-1, -1) and commander -2 until the stats close. Terrain units (player 31) and gate swaps use commander -3. Windows LAN spare units use player -2 at (-1, -1). The result is the new unit, -1 when the table is full.
---| "REMOVE_UNIT"               # (unit): a unit leaves the game without dying: the event killunit at 9999 and above, killsquare, a mirror image's end, units the game clears. A death by damage is DAMAGE_UNIT's. The result is nil.
---| "PLAYER_TURN_UNIT_UPKEEP"          # (player): once per player's turn start for each living unit of player, after SQUARE_UPKEEP and before dead units' items are handed on (host only in LAN). Handles unit-side effects (disease, melt, dmgonterr, alone, Hades damage, all through DAMAGE_UNIT), between-turn healing, experience, insanity rolls, affliction curing, UNIT_HP_SHAPE_CHANGE, ability spawns, colonies, terraforming, soul contracts, promotions, and UNIT_CLEAR_COMBAT_EFFECTS (SQUARE_UPKEEP handles square fire, shock, poison fog, Void, and temperature). Skipping next drops healing and all other upkeep for that player. The result is nil.
---| "SQUARE_UPKEEP"             # (player, commander:kept, x, y): At turn start, player is the slot taking its turn. Before unit upkeep, commander is -1 for the whole army on each square with an army of that team. After a step it's the moving commander's number and only that commander and its followers count. Fire hits units without full fire resistance on burning ground, Magma or Flames. Thunder Clouds shock, poison fog poisons and the Void harms units without voidship and drives them insane. Units can heat or cool the square. The result is nil.
---| "RECRUIT_BUY"               # (player, offer:kept, x, y): a human player's buy of shop offer `offer` at square (x, y): the Recruit screen and the auto-recruit. Its units reach NEW_UNIT inside it. The result is 1.
---| "PROMOTE_UNIT"              # (owner, unit, monster, asCommander): a unit becomes `monster`, and with asCommander nonzero a commander: the event actions promote and promoteunits, a ritual's promotion, the month's growth, and coe5.promoteUnit. The result is nil.
---| "MASTERY_TRANSFORM"         # (unit), the commander's unit: A commander changes into its next form by mastery: a ritual of mastery (levelup) or a library's mastery turns the unit into the monster its mastery word names, and it learns 2 spells of each spell level gained. unit is the commander's unit. The result is nil.
---| "BATTLE_BUILD_FIELD"              # (x, y, mode:kept): builds a battlefield for (x, y) before BATTLE_DEPLOY_SIDE. mode is 0 for a full field with its fort (battles, replays, the army view, distant summons; use BATTLE_RESOLVE to tell a real battle), 1 for the same square without siege walls (Transfer troops, ritual and summon backdrops), or 2 for the battle map editor (160 columns or more). Skipping next leaves the previous field's values. The result is nil.
---| "BATTLE_DEPLOY_SIDE"         # (player, x, y, side:kept, filter:kept): places one side's units on the field after BATTLE_BUILD_FIELD: defender (side 1, right half from battleWidth / 2 + 2 up) first, then attacker (side 0, left half from battleWidth / 2 - 4 down), front rank nearest the middle (an ambush runs BATTLE_DEPLOY_AMBUSH_SIDE instead). filter is -1 in every battle and replay, else a player for only units that player sees. In a real battle or replay, unitBattleX and unitBattleY read nil and refuse writes (not_on_field) until BATTLE_ROUND round -15: move units there before next (before round 0 movement, pushing up to 16 units aside; use no random numbers so replays and LAN match). The result is nil.
---| "BATTLE_DEPLOY_AMBUSH_SIDE"       # (player, x, y, side:kept, filter:kept): one side's units are placed for an ambush, in place of BATTLE_DEPLOY_SIDE and with its arguments: the ambushed (side 1) in a block with its commanders first, then each ambusher (side 0) beside the nearest defender. The result is nil.
---| "BATTLE_ADVANCE_UNIT"       # (unit, keepGatesShut): one unit's move in battle rounds from 0, before fear, auras, traps and attacks (fast units twice; BATTLE_CLOUD_STEP follows). keepGatesShut is 1 while siege defenders hold behind shut gates, else 0 (not an ambush; see battleAmbush). A wrap may skip it (coe5.Site); before and after observers still run when skipped. The result is nil.
---| "BATTLE_TURN_EFFECTS"       # (unit, aftermath): Applies regeneration, decay and other effects to one unit each round. `aftermath` is 0 during the fight and nonzero afterwards. next returns the time added to the round's pause to show the effects. Changing it affects only the display. Return a whole number to replace next's result. Returning nothing keeps it, or gives 0 if you skipped next.
---| "BATTLE_TRANSFORM"          # (unit, monster, attacker): a hit turns `unit` into `monster` on the attacker's side: mutate, replicate, ghoulify. The result is nil.
---| "GIVE_ITEM_TO_RANDOM_COMMANDER"                # (x, y, item): hands out `item` on square (x, y) for conquered ground items (CONQUER_SQUARE), overrun drops (OVERRUN_CHECK), battle loot (DO_ALL_FIGHTS), or dead units' leftover items (turn start / month end); distinguish the case with outer-wrap flags tested in that exact order (test CONQUER_SQUARE before DO_ALL_FIGHTS, because CONQUER_SQUARE can run inside DO_ALL_FIGHTS). Picks a random living commander of any player there with a free slot, then any other living unit there; if none has room, or if next is skipped, the item is lost. Compare unitItem 0 to 19 of coe5.squareUnits(x, y) before and after next to see who got it. The result is nil.
---| "REMOVE_DEAD_PLAYERS"       # (): the game takes out every player with no citadel or commander left ("has been eliminated"): after each round of moves, in the month's update, after battles, when a square is taken. Which players went shows in the slots before and after. No result.
---| "GEN_PLACE_EXTRA_START_TERRAIN"            # (searchX, searchY, terrain:kept, player, makeHome:kept): Searches for a square for the player's terrain, starting at (searchX, searchY). Tries 1 to 1000 stay within 3 squares of the start, 1001 to 5000 within 6. Tries 5001 to 10000 have no distance limit. Runs for a class's createcit with startplane (makeHome 1 sets the home), then each addstartterr (up to 4, makeHome 0). Ordinary hometerr skips this site. Only searchX, searchY and player can change. For another terrain, write squareTerrain after next. Skip next or exhaust 10000 tries and nothing is placed. Compare squares before and after next, or read playerHomeX and playerHomeY afterwards for makeHome 1. The result is nil.
---| "INQUISITION_SPAWN"         # (player): the Inquisition's army arrives for the player (Call the Inquisition). The result is nil.
---| "ANIMAL_SUMMONING"          # (commander, value): a druid ritual with specpow summons animals by the terrain of its caster's square. commander is the caster's commander number, and value is the ritual's specpow: 1 Minor Animal Summoning, 2 Major Animal Summoning. The result is nil.
---| "ORDER_SLAVE_HUNT"          # (commander): a commander's slave hunt on its square: the map's order, the AI's, and the repeated rituals'. The result is nil.
---| "ORDER_EAT_VILLAGE"         # (commander): a commander eats the village on its square: the map's order and the AI's. The result is nil.
---| "UPDATE_VOID"                # (): Each month every player loses sight of every Void square. Terrain stays unchanged. An army in slots 0 to 23 whose top unit lacks voidsanity moves to a random square at least 5 squares inside the Void. This always happens within 5 squares of the edge and has a 25% chance elsewhere. The result is nil.
---| "VOID_SHUFFLE"               # (): The month's shuffle of the Void: fifteen swaps of two random squares. The result is nil.
---| "PLANESHIFT_UNIT"            # (unit, plane, noSight): One unit moves to the same spot on another plane; an army makes one call per unit. noSight 0 updates sight 3 squares round arrival at once; nonzero skips sight (the game usually passes 1). A wrap accepts 0 to planeLastIndex including mod planes, while coe5.planeShiftUnit accepts only 0 to 10. Skipping next leaves the unit behind. Windows only for now (coe5.planeShiftUnit works on both). The result is nil.
---| "NEW_PORTAL_PAIR"            # (x1, y1, x2, y2, twoWay): Two squares are linked with a new portal number: startplane's home portal, the Strange Portals, and the rituals that open a portal. Windows only for now. The result is nil.
---| "PLANE_DISCOVERED_PASS"      # (): The month's check of which vanilla planes a human player has seen enough of, which sets planeFlags bit 0. The result is nil.
---| "MOVE_INFERNO_PLAYER"        # (): The Inferno's move each month, slot 28's armies included. The result is nil.
---| "MOVE_HADES_PLAYER"          # (): Hades' move each month, slot 27's armies included. The result is nil.
---| "MOVE_CELESTIAL_PLAYER"      # (): The Celestial Plane's move each month, slot 29's armies included. The result is nil.
---| "POPULATE_CELESTIAL"         # (): World generation places the Celestial Plane's independents. The result is nil.
---| "POPULATE_SKY"               # (): World generation places the Sky's independents. The result is nil.
---| "POPULATE_AGARTHA"           # (): World generation places Agartha's independents. The result is nil.
---| "POPULATE_INFERNO"           # (): World generation places the Inferno's independents. The result is nil.
---| "POPULATE_HADES"             # (): World generation places Hades' independents. The result is nil.
---| "POPULATE_AZTLAN"            # (): World generation places Aztlan's independents. The result is nil.
---| "POPULATE_PRIMAL"            # (): World generation places the Primal Plane's independents. The result is nil.
---| "POPULATE_ELEMENTAL"         # (): World generation places the Elemental Planes' independents. The result is nil.
---| "PLANE_RISE_TO_ELYSIUM"         # (plane, percent, chance, monster): A plane sends units of a monster up to Elysium, as Hades sends its Dispossessed Spirits only on turns when Elysium has a Monument of Hades. `percent` is the chance for each square of the plane, `chance` the chance for each living unit of the monster on a chosen square, and `monster` is the monster's name, a string ("Dispossessed Spirit"). A wrap can pass 0 to planeLastIndex including mod planes on Windows. Mac keeps plane 5. The result is nil.
---| "ENLARGE_PLANE"              # (plane, width:kept, height:kept, dx:kept, dy:kept, terrain:kept): World generation grows the last plane by 4 squares each way, its squares moved 2 east and 2 south and the new frame filled with terrain: twice for a random map, once for the Inferno. width and height are 4, dx and dy 2, and the game reads none of the four. plane must be the last plane: with any other the game stops with a fatal error. The result is nil.
---| "GEN_FLOOD_PLANE"            # (plane): One flood pass in world generation or after digging into Agartha. Dry squares next to wet ones flood. next returns how many flooded. The game repeats until it gets 0 or reaches 100 passes. Always returning a positive number forces all 100. A wrap can pass 0 to planeLastIndex including mod planes.
---| "PLACE_PLANE"                   # (name:kept, width:kept, height:kept): A plane is placed beside the map, from world generation or a map file; the result is its number. Result kept.
---| "LOAD_MAP_PLANE"             # (path:kept, name:kept, plane): Reads a plane from a map file during world generation (and map editor loads on Mac). name is the plane's name ("Sky", "Agartha", ...); plane filters lines (0 or more after plane <n>, -2 all lines for Aztlan and Primal files, -1 all lines with gaps for the editor). A wrap can change plane to 0 through planeLastIndex including mod planes. Result on Windows: 1 read, 0 couldn't open (meaningless on Mac).
---| "UNIT_ADD_XP"                # (unit, xp): A unit gains experience. Windows only for now. The result is nil.
---| "USE_SPECIAL_LOCATION"           # (x, y, commander): A commander uses the special site on its square: the o key on the map ("Use location's special power"), and the AI's commanders at a Stonehenge, Ship Stones, Temple Pyramid, Colossus or Crystal Globe. A special site is a terrain that does something when used, those and the Nexus, the Mirror Pool, the Sealed Chamber and the Floating Cube among them. Nothing happens when the commander may not act. The result is nil.
---| "LONER_STEP"                 # (unit): One step of a loner, a unit with the loner move word, which moves by itself and never in a group. Each loner takes three steps in its player's end-of-turn steps, each toward a terrain it loves or likes, never onto an army of its team and onto another only at up to 3 times its strength. The result is nil.
---| "BATTLE_REMOVE_TEMP_UNITS"            # (): The units a battle made temporary are removed. The result is nil.
---| "MOVE_WANDERING_MONSTERS"    # (): The active player's wandering monsters move, right after PLAYER_TURN_END. A wandering monster is a commander with the wander word, which follows its objective by itself (walk randomly, a crusade, visit citadels, a dragon's raids); the independent factions' move by indwander, infwander, hadeswander and celwander. The result is nil.
---| "MOVE_STUPID_UNITS"        # (): The active player's stupid units move, after its wandering monsters and loners and before its repeated rituals. stupid is the game's move word for a unit its player cannot control, which moves like an independent unit. The result is nil.
---| "OVERRUN_CHECK"              # (player, x, y): The check for an overrun after a move onto a contested square: a mover with as many units and 10 times the Hit Points kills every enemy unit there without a battle, when none is a commander, each has battle strength 17 or less, and their battle strengths plus 2 each add to 30 or less. Their items drop on the square. The result is how many units the overrun killed, 0 for none. Result kept.
---| "KILL_UNIT"                  # (unit): A unit dies of 999 damage in an overrun or an elimination. The result is nil.
---| "SUBTRACT_UNIT_HP"           # (unit, damage): A unit loses Hit Points with none of a hit's checks: the damage DAMAGE_UNIT doesn't see, a meteor's kills among it. Windows only for now. The result is nil.
---| "CONTINUE_MOVE_ORDERS"       # (player, commander): Continues a human player's stored move orders (End Turn, Continue All, or Continue Moving; never AI). commander is -1 for all eligible commanders (as on End Turn), or one commander. The result is how many commanders were set walking, even if a step failed. Skipping next leaves all orders standing.
---| "HUMAN_MULTI_MOVE"           # (commander, x, y, mode:kept): A human commander walks a route to (x, y) via GROUP_MOVE (from MOVE_ORDER_ROUTE). mode is 0 for clicking a shown route (first step may enter a seen enemy) or 1 for a stored order carrying on. The result is -1 for no or insane commander, 0 for a seen enemy ahead, or 1 for everything else (arrived, failed step, death, or 21-step limit; check its square to confirm arrival). Result kept.
---| "GROUP_MOVE"                 # (group:kept, x, y): The selected commanders take one step together to square (x, y), which is beside them or a portal's far end: the map's arrow keys and Enter Gateway, and each square of HUMAN_MULTI_MOVE. Human players only. group is the order group the commanders share, the value selectedCommanderGroup holds. The result is 0 or more when they moved, -1 for no group, -4 insane, -5 engaged in combat, -6 can't enter the square, -7 immobile, and -9 when one of several couldn't move, so none did. Result kept.
---| "MOVE_ORDER_ROUTE"           # (commander, x, y): A human player's move order to a square: the game finds the route, stores the order and shows it, and no step is taken. HUMAN_MULTI_MOVE then walks it. The result is 1 with a route, -1 without one. Result kept.
---| "UNIT_REMOVE_ITEM"            # (unit, itemId): Removes the first copy of itemId (the number itemName takes) for starting equipment, transfers, AI distribution, soul contracts and network moves. next returns its unitItem slot (0 to 7), or -1 if absent. If you skip next, return -1 for absent. Skipping next and returning nothing gives 0, so a transfer can give the item to the recipient while the first unit keeps it. Windows only for now.
---| "MEMORIZE_SPELL"             # (unit, spell): A unit memorizes a spell. The result is nil.
---| "LEARN_RANDOM_SPELL"         # (unit, path:kept, level:kept): A unit learns one random spell it doesn't know, then picks its memorized spells again: a ritual's newspell1 to newspell3, a summoning ritual that teaches, and the AI's library use. path is a magic path's number, -999 for the unit's first path. level is a spell level, -999 for a random one from 1 to its level in the path. The result is the spell learned, -1 when none was found. Result kept.
---| "LEARN_START_RITUALS"          # (commander): A commander learns the rituals its schools start it with: a new commander or a promotion. The result is nil.
---| "COMMANDER_LEARN_RITUAL"     # (commander, ritual): A commander learns a ritual. Windows only for now. The result is nil.
---| "PLAYER_RANDOM_BLESSING"      # (player, kind:kept, show): Gives a player a random blessing effect: `kind` 0 blessing (Bolster Devotion, gainbless, Celestial world creation), 1 dark blessing (gaindarkbless), or 2 to 9 tattoos (2 Wind Guide, 3 Fast, 4 Strength and Morale, 5 Fire Resistance and Strength, 6 Poison and Magic Resistance, 7 Regeneration, 8 Hit Points, 9 Pierce and Slash Resistance). `show` nonzero shows the gain message box, 0 hides it. Adds 1 to playerBlessingRolls only when a blessing was given. The result is nil.
---| "ADD_PLAYER_BLESSING"         # (player, ability:kept, add, cap): Adds a blessing or raises it by `add` up to `cap`. next returns 1 if added or raised, 0 if already at the cap. On 0 PLAYER_RANDOM_BLESSING draws again, up to 1000 tries. Each try runs this site. coe5.addPlayerBlessing doesn't. Return a whole number to replace next's result. Returning nothing keeps it, or gives 0 if you skipped next.
---| "REMOVE_ENCHANT"             # (owner:kept, type:kept, x, y): The game ends the enchantments that match a player, a type and a square: a guild upgrade's remsquareench, purgeguilds, and a LAN client's request. owner is the player who owns the enchantment, -1 for any player. `type` is the enchantment's number (enchantType), below 0 for any type and -2 for the guilds only. The result is the last one removed, -1 when none matched. Result kept.
---| "RITUAL_PAY_COSTS"           # (player, commander, ritual, percent, show): Pays a ritual's costs. `player` is -1 for the caster's owner; `percent` is Sacrifice Level for varcost rituals (100 otherwise); `show` nonzero displays missing-resource text (1 for humans, 0 for AI). Skipping next skips payment: human casts still go free; return 1 after skipping so AI and repeated casts go free too. The result is nil.
---| "RITUAL_FAR_SUMMON_UNITS"    # (casterUnit, monsterName:kept, count, player, x, y): A ritual summons units on a far square. casterUnit is a unit, monsterName is a monster name string, and count -1 makes one commander. The result is the first unit.
---| "VOICE_OF_EL_FREE_UNITS"           # (player): Runs at every player's turn start. Only Voice of El can receive units, and only after the first seal breaks. The chance is (playerDivineFavor + 2) * 10 percent, from 20% to 60%. The number of broken seals determines which units arrive. Check the class before adding units in a wrap. The result is nil.
---| "EVENT_KILL_SQUARE"          # (x, y): Runs for the event command killsquare: removes every living unit on (x, y) via REMOVE_UNIT without damage, leaving no corpses, death effects or messages. Skipping next spares them. The result is nil.
---| "GIVE_ITEM_BY_NAME"          # (unit, itemName): Gives an item by name during rituals. The newitem event command also runs this site on Mac only. The result is nil.
---| "TAKE_ITEM_BY_NAME"          # (unit, itemName): The event word removeitem runs. The result is nil.
---| "GIVE_RANDOM_ITEM"           # (unit, kind:kept, percent, level:kept): Gives a random item at `percent` chance (new units' random starting items and event randitem and randmisc). `kind` is 1 weapon, 3 helm, 4 armor, 5 glove, 6 boots, 7 misc, or -1 by the unit's slots. `level` is the percent chance (0 never, 100 always) that a rare item may be picked, not item strength. Read unitItem after next to see what was given. Windows only for now. The result is nil.
---| "SQUAREEVENT_START"          # (): Runs at each .c5m or map squareevent block for activePlayer; no arguments identify which event. Marks every square of every plane as matching; later triggers clear non-matching squares, then actions run on those still marked. Skipping next keeps the previous event's marks. Windows only for now. The result is nil.
---| "TERRAIN_PRESENT_RESCAN"     # (): Rebuilds the list of terrains present on the map, before each mod's or map's events and after an event's alterterrain. Only the plain-number event trigger terrain (+terrain, -terrain) reads it, ending the event at once if that terrain isn't listed; a terrain placed mid-event pass isn't seen until the next rescan. The result is nil.
---| "SHOP_OFFER_MESSAGE"         # (player): A player gets the message for the newest shop entry: a Recruitment Offer or a Magic Item for Sale. The result is nil.
---| "WORLD_FIRE_UPDATE"          # (): The month's update of burning squares. The result is nil.
---| "RITUAL_WRITE_EVENT_VAR"          # (variable:kept): After a ritual's seteventvar, cleareventvar, addeventvar or subeventvar, eventVar already holds the new value. Write eventVar to change or undo it. next only sends the value from a LAN client to the host. Skipping it stops that update and has no effect on the host, in single player or in hotseat. The result is nil.
---| "CONSCRIPTION"               # (player): Runs once a year in Summer's first month for each Baron slot (works for any slot if player is changed). Gives each vassal commander Spearmen, Archers and a Knight, and if the player or a teammate holds the home citadel, adds Spearmen, Knights and special terrain troops there with a Conscription Report. Skipping next gives no troops. The result is nil.
---| "GAME_STATISTICS"            # (): Each player's row of the score graphs is written for the turn. The result is nil.
---| "ALTER_TERRAIN"              # (player, x, y, from:kept, from2:kept, to:kept): Changes (x, y) to terrain `to` when it holds `from` (-1 any) or `from2` (-1 none), used by rituals, tunnel digs, gateways and ruined squares (including burned-out world fires and map-editor ruin, which go through RUIN_SQUARE; not event alterterrain, seasons, the Void, or other direct map-editor changes). `player` matters only on a LAN client (0+ asks host, -1 local; doesn't set owner). Result: 1 changed (also if `to` is past terrainLastIndex), 0 no match or refused. Result kept.
---| "RUIN_SQUARE"                # (player, x, y): Ruins (x, y) via ALTER_TERRAIN for destroyterr, fires, miasma, reformdestroy and the map editor. player matters on LAN clients only (-1 for fires and miasma). Clears the square's hold flag even if the terrain stays. See coe5.ruinSquare for the terrain changes in order. Skip next to leave the square alone. The result is nil.
---| "DESTROY_GATEWAY"            # (player, x, y, alsoClearLinked): Destroys a Gateway on (x, y), turning Gateway terrains into Destroyed Gateway and clearing any terrain's portal number. player is named in news and passed to ALTER_TERRAIN (LAN client only); alsoClearLinked nonzero also destroys squares sharing squarePortal, 0 keeps linked ends. Result: 1 changed, 0 nothing to do. Windows only for now (use ALTER_TERRAIN on Mac). Result kept.
---| "DIG_TUNNEL_SQUARE"          # (player, x, y): A Cave Wall is dug out; the result is 1 when it was. On Mac the result is nil.
---| "MONTH_CLEAR_SQUARE_RECRUITED_FLAGS"         # (): Last step of the month's update, right before MONTH_START: clears each square's monthly recruited mark (which blocks further non-mercenary troop recruiting there that month), and also runs the monthly ownership check and ends invalid square enchantments. Skipping next stops all of those. The result is nil.
---| "ROLL_CLASS"                 # (player, unique): Rolls a random class during world generation for each human or AI slot still set to Random. unique nonzero forbids classes another human or AI slot already holds, 0 allows repeats. On Windows, skipping next and returning a class number assigns it (Mac ignores returned numbers; set playerClass beforehand on both). The result is nil.
---| "RESET_INCOME_CACHES"        # (): Every player's income is marked to be counted again. The result is nil.
---| "GEN_PICK_TEAM_STARTS"       # (): Once per attempt to build a world with Clustered start positions. next picks the teams' squares and runs GEN_SPREAD_TEAM_STARTS and GEN_SWAP_TEAM_STARTS. No call or value exposes the team squares. Skipping next reuses the last clustered starts since launch or stops the game with a fatal error if there were none. The result is nil.
---| "GEN_SPREAD_TEAM_STARTS"        # (): World generation moves the teams' start positions further apart ("Trimming World"), after GEN_PICK_TEAM_STARTS: it tries random moves and keeps a layout that scores better. It changes no terrain. Skip next to keep the positions the setup picked. The result is nil.
---| "GEN_SWAP_TEAM_STARTS"        # (): Clustered starts only, after GEN_PICK_TEAM_STARTS and GEN_SPREAD_TEAM_STARTS: trades existing team start squares among teams to better match class preferences (likesnorth, likessouth, likescoast), without moving onto any new square (SPREAD moves positions, SWAP only trades them). Skipping next keeps SPREAD's layout. The result is nil.
---| "GEN_PICK_RANDOM_START"       # (player, class:kept): Picks one start square per player with Random start positions, skipping fixed starts and existing homes. Places no terrain. West / East uses GEN_PICK_WEST_EAST_START and Clustered uses GEN_PICK_TEAM_STARTS. Always call next or the start can be wrong or off the map, stopping the game. Read playerHomeX and playerHomeY once the world is built. Windows only for now. The result is nil.
---| "FIX_PORTALS"                # (): Runs once a month (after RUN_HATREDS, before RESPAWN_VOID): turns Inactive Gateway into Gateway if another square shares its portal number (active), or Gateway into Inactive Gateway if alone. Result (nil on Mac): total squares with squarePortal above 0, not how many changed. Skipping next leaves Gateways unchanged. Result kept.
---| "VOID_FLUCTUATIONS"          # (): At month's end there's a 50% chance to change the ring two squares in from Elysium's edge. Void squares there have a 50% chance to become Deep Sea and Deep Sea a 10% chance to become Void. UPDATE_VOID runs every month and changes no terrain. The result is nil.
---| "PLANESHIFT_COMMANDER"       # (commander, plane): A human player's planeshift order on the map to the Inferno (4), Hades (5) or back to Elysium (0). Units that can't follow stay alive on the original square and lose their commander. AI moves, rituals and events skip this site. A wrap can pass 0 to planeLastIndex including mod planes. The result is nil.
---| "MIST_SPREAD"                # (): Runs once a month after SANDSTORM_CLOUD_UPDATE: clears strange mist (which blocks seeing out from the square for its owner and units there) at 25% per square, then misty terrains (Cloud Castle, Cloud Forest) spread mist nearby on the same plane. Does not stop the mist world event. Result (nil on Mac): squares cleared plus spread attempts. Result kept.
---| "TEMPERATURE_CHANGE"          # (): Squares change terrain by their temperature, then every square's temperature offset fades by a third: each month, and once before the first turn. On Mac the result is nil. Result kept.
---| "ELEMENTAL_ANOMALY_SPAWN"     # (): The Elemental Anomaly's elementals appear near gem producing squares, once a month while the anomaly lasts. The result is nil.
---| "UNIT_SWALLOW"               # (swallower, victim): A unit swallows another. The result is nil.
---| "UNIT_UNSWALLOW"             # (swallower): Swallowed units come out, the swallower's or, with -1, everyone's. The result is nil.
---| "BATTLE_DRAIN_UNIT_LIFEFORCE"       # (attacker:kept, unit, amount): A unit is drained of lifeforce; the result is what it gave.
---| "BATTLE_CELL_CATCH_FIRE"            # (x:kept, y:kept): Fire spreads to a battlefield cell: the unit in it and the terrain unit there each catch fire when not burning already and with fire resistance below 0, at that resistance in percent. x and y are the cell's column and row. The result is how many caught fire, 0 to 2. Result kept.
---| "BATTLE_CRUSH"                 # (unit): Runs for every unit each round. A unit at least 3 cells tall deals 100 damage to each unit and terrain unit in its cells except walls. On Windows, next returns the time added to the round's pause. Return a whole number to replace it. Returning nothing keeps it, or gives 0 if you skipped next. On Mac, the game gives no result. Ignore the leftover number next returns. Whatever your wrap returns has no effect.
---| "REMOVE_BAD_FOLLOWERS"       # (): Runs after a player is eliminated and after monthly Sky crash landings (not every month): checks every commander and frees followers that are dead, on another square, another player's, or following a dead or missing commander. Never checks leadership limits. The result is nil.
---| "OVERPOP_CULL"               # (): Runs once a month before the month's fights: at 97,000 units or more, kills random living units of any player (humans, AI and independents alike, leaving no corpses) on crowded squares to free unit or commander slots. Result (nil on Mac): units killed. Skipping next kills nobody. Result kept.
---| "MIRROR_CLOAKING"               # (player): Mirror Cloaking is renewed at the end of a player's turn: the disguise is cleared from the player's units, then each unit with Mirror Cloaking disguises itself and as many others on its square as its Mirror Cloaking value. Windows only for now. The result is nil.
---| "RECYCLE_UNITS"              # (): Runs once a month after the month's fights, right before MONTH_CLEAR_SQUARE_RECRUITED_FLAGS: frees dead unit records (except unique monsters and units referenced by a living unit's temporary ability) so new units can reuse their unit numbers. Result (nil on Mac): records freed. Result kept.
---| "RANDOM_TELEPORT"            # (unit, terrain:kept, followers:kept): Teleports a unit using a teleport or plane-travel item to a random square matching terrain code (see Game words and numbers; e.g. -98 Elysium; Cave Walls excluded). followers nonzero (1 for army scrolls) brings a commander's followers on its square, 0 moves the unit alone. Result (nil on Mac): 1 teleported, 0 none found. Skipping next moves nobody, though the item is still used. Result kept.
---| "POP_HORRORS"                # (chance): At month's end each Horror-marked unit rolls `chance` percent for Horrors on its square. A strong mark multiplies the chance by 10. On voidret terrain multiply by 5, to at least 25. Both increases carry over to every later marked unit in unit order. The game starts at 1, or 25 for a second pass while magic is tainted. A wrap can change the starting chance. The result is nil.
---| "BATTLE_REMOVE_TERRAIN_UNITS"         # (): Clears the battlefield after a fight. The game has already removed player 31's living terrain units (trees, boulders, walls and ship parts). Skipping next leaves the grid uncleared and saves no units. The result is nil.
---| "BATTLE_REMOVE_SUNKEN_SHIPS"          # (x, y): A sea battle's sunken ships are removed. The result is nil.
---| "BATTLE_CREATE_BOATS"               # (): Runs inside BATTLE_BUILD_FIELD (after BATTLE_ENCHANT_TRAPS, before deploy) for every battle or replay (does nothing on land; not for army screens): builds both sides' ships in one call from ship parts. Read battleX, battleY, battleAtSea and battleWidth after next; coe5.battleObjectAt is refused here (nil) until the first round (read ship parts in a BATTLE_ROUND observer). Skipping next leaves no ships. Windows only for now. The result is nil.
---| "BATTLE_TRAPS"               # (): A siege's traps fire, each battle round: a unit on a trapped cell sets the trap off, takes its effect (gas, fire, cold, shock or decay), and the trap is used up. The defender's side and flying or floating units set off none. BATTLE_ENCHANT_TRAPS laid them at the battle's setup. The result is nil.
---| "BATTLE_ENCHANT_TRAPS"       # (): At every battle's setup the game checks for trap enchantments. If present, it places the traps on random free cells before the field's middle. BATTLE_TRAPS fires them each round. Skip next and the battle has no traps. Windows only for now. The result is nil.
---| "BATTLE_SUMMON_FROM_ITEM"       # (): runs in battle rounds from 0 before attacks when a unit holds an item with combatsum (mode -1 round 0 only, mode 1 every round; no battle spell reaches this site). Takes no arguments; watch NEW_UNIT and BATTLE_DEPLOY_UNIT inside next for the units created. Returns the number of units summoned (0 for none); skip next to summon nothing (call coe5.battleSummon to replace it). Result kept.
---| "BATTLE_PAY_SPELL_LIFEFORCE"        # (): Runs inside BATTLE_ATTACK for every targeted battle spell (get caster and spell from outer BATTLE_ATTACK or BATTLE_SPELL_PICK; DAMAGE_UNIT shows drained units). Only defiler or Defilement scourgedefiler casters pay (1, 3 or 9 lifeforce for spell levels 1, 2 or 3+); others return 1 at once. next returns nonzero if the spell casts or 0 if it fails; a wrap can only make the spell fail by skipping next (even for casters who owe nothing). Windows only for now. Result kept.
---| "WORLD_NEWS"                 # (text:kept): A World News line goes out to every human player. Windows only for now. The result is nil.
---| "SEASON_NEWS"                # (season:kept): Announces the new season in World News. The game passes the previous season plus 1, so 1 is Autumn, 2 Winter, 3 Spring and 4 Summer. A test for 0 misses Summer. The result is nil.
---| "GAME_RESULT_NEWS_AFTER_ELIMINATION"             # (): Runs just after each player is eliminated. Posts the victory news or "Everyone was defeated" if the game is over. Skip next to suppress that news. The separate check for a winner each turn has no site. The result is nil.
---| "SPY_CAUGHT"                 # (): A player's units on a square find and kill the enemy units there that fight no battle, its spies, when they can see them: at each turn start, and after an army's step onto a square it then holds. A script gets no arguments. Skip next and no spy dies there. The result is nil.
---| "TOGGLE_AUTO_RECRUIT"        # (player, x, y, monster): A player's auto recruit of a monster on a square switches. Windows only for now. Result kept.
---| "UNITS_TURN_TO_HADES"             # (x, y, monsterName, fromOwner): Turns matching units on (x, y) to slot 27 (Hades), in the Monument of Hades founding event ("" and 24) and each Hades turn while a Monument stands ("Dispossessed Spirit" and -1 on Elysium). monsterName "" matches all monsters; fromOwner is a slot or -1 for any owner. Result: units turned. Result kept.
---| "VOID_SPREAD"         # (x, y): Part of Elysium unravels into the Void, at a month's end: from square (x, y) the game walks at random over Void squares and turns the first other square it reaches into Void, once for each square it changes, 10 the first time and 1 to 4 after. The result is nil.
---| "RESPAWN_VOID"               # (): Runs once a month (after FIX_PORTALS, before UPDATE_VOID): on Void squares not owned by a human or AI player, spawns new monsters (not dead ones returning) by chance: in half the months near Color out of Space squares, and in 5% of months on one random empty Void square. Skipping next spawns none. The result is nil.
---| "BATTLE_SIEGE_UNIT"          # (unit): Runs only for units with siegetunnel: in round -15 of a siege, attackers burrow underground at their siegetunnel chance (does nothing for defenders or non-sieges), and in rounds 0 and up inside BATTLE_ADVANCE_UNIT, underground units have a 50% chance to emerge near a random enemy, inside the fort too. Does not damage walls. Skipping next in round -15 keeps the unit on the field. The result is nil.
---| "BATTLE_SHIPS_CLOSE_FOR_BOARDING"               # (): In a battle with ships, each ship part steps one row toward the enemy's ships, so the fleets line up for boarding: on odd rounds, for ten rounds after the ships stop advancing. The result is nil.
---| "BATTLE_ADVANCE_SHIPS"              # (): Runs on odd rounds from 1 before moves (below round 10 if both sides have ships, below 22 otherwise; runs on land too, doing nothing; BATTLE_SHIPS_CLOSE_FOR_BOARDING follows): moves every ship part of both sides and units aboard one column toward the middle. Read battleRound, battleAtSea and coe5.battleObjectAt. Skipping next moves no ships. The result is nil.
---| "MOVE_ENCHANTS"              # (x1, y1, x2, y2): Active ritual effects move from one square to another; the result is how many. On Mac the result is nil.
---| "MOVE_GEMS"                  # (x1, y1, x2, y2): A square's gems move to another. The result is nil.
---| "TAINTED_RITUAL_EFFECT"      # (commander, ritual): After every ritual and ceremony: while magic is tainted and the ritual has a cost, the caster's unit gets the Horror mark at 50%. ritual is the ritual's number, -2 for a ceremony. Skip next and no mark is given. The result is nil.
---| "SWAP_SQUARE_UNITS"              # (x1, y1, x2, y2): The units on two squares swap places. On Mac the result is nil. Result kept.
---| "BHUTA_POSSESSION"             # (commander, maxBodies:kept): A ritual's possession: Bandar and Vanara spirits possess the corpses on the caster's square, which rise as Possessed Longdead or Possessed Soulless. commander is the caster and maxBodies the most bodies raised. The result is how many rose, 0 for no corpses; on Mac it is nil. Result kept.
---| "RITUAL_ASK_DIRECTION"      # (): The box "Target ritual where?", which asks a human player which way Dig moves its caster. The result is the button: 10 up a plane, 11 down a plane, 20 north, 21 south, 22 west, 23 east, -1 Cancel; a result below 1 aborts the cast. Skipping next aborts the cast. Result kept.
---| "GET_TITHES"                 # (): Once a year, at the end of Summer's first month, the Tithe of El is shared out: the gold in tithePool goes to the players with Voice of El priests. Skip next and the pool carries over. The result is nil.
---| "ELIMINATE_PLAYER"           # (player): A player is removed from the game. The result is nil.
---| "GEN_PICK_WEST_EAST_START"          # (player, class:kept): Every world first passes player -1 to set team angles without picking a square. Test for -1 before indexing by player. Only West / East then calls once per player without a fixed start or existing home to pick a square. Always call next or an invalid start can stop the game. Read playerHomeX and playerHomeY once the world is built. The result is nil.
---| "TROLL_FOREST_SPAWN"         # (x, y): Runs monthly for every square, acting only on Troll Forest and Ancient Troll Forest (made by Troll King rituals). When owned by a Troll King or fungus gatherer, may raise Carrion units from corpses or grow plants for the square's owner; for any other owner or unowned, spawns nothing and may revert to Forest or Ancient Forest at 10%. Skipping next stops both. The result is nil.
---| "AI_MAKE_DEFENDERS"          # (player): An AI player leaves guards after its moves. The result is nil.
---| "AI_REDISTRIBUTE_ITEMS"      # (player, x, y): An AI player hands items around a square. The result is nil.
---| "AI_SHIPS"                   # (commander): Runs before every AI commander's move with action points left. next returns 0 off a port. At a port a commander whose army fits aboard takes ships and sailors and drops spare crew. Check the square before adding port effects. Skip next to prevent this ship handling. Windows only for now. Result kept.
---| "AI_SHIP_DROP_CREW"          # (commander): At a port with more units than places aboard, the AI captain frees one follower without transport at a time, marked sailors first. next returns 1 for one freed, 0 for none. Compare unitCommander for coe5.squareUnits on the commander's square before and after next to find the unit. A wrap can change commander. Skipping next gives 0 and ends the picks. Windows only for now. Result kept.
---| "AI_TAKE_SHIP"          # (commander): At a port an AI commander takes one ship when at most 2 places are free, otherwise one crew member. A ship must be a living, mobile unit of that player on the square, following nobody, with transport above 0 and without stupid, loner or adventurer. next returns 1 for one ship linked, 0 for none. Compare unitCommander for coe5.squareUnits on the commander's square before and after next to find the unit. A wrap can change commander. Skipping next gives 0 and ends the picks. Windows only for now. Result kept.
---| "AI_SHIP_TAKE_CREW"          # (commander): At a port with more than 2 places free, an AI captain takes one free unit as in AI_TAKE_SHIP, but without transport, one battle cell in size and no guard. Ordinary troops qualify. Units marked as sailors come first. next returns 1 for one follower linked, 0 for none. Compare unitCommander for coe5.squareUnits on the commander's square before and after next to find the unit. A wrap can change commander. Skipping next gives 0 and ends the picks. Windows only for now. Result kept.
---| "RELEASE_INVALID_FOLLOWERS"       # (commander): checks one commander's followers (after rituals, teleports, and per commander inside REMOVE_BAD_FOLLOWERS). When commander is alive, frees each follower that is dead, on another square, or another player's; when dead, frees every unit in the game following a dead, missing, or other-player commander. Skipping next keeps the links. The result is nil.
---| "STEP_BURN_FOREST"           # (player, x, y): Tries to ignite flammable terrain after a step (army fire ability at least 100), a teleport with fire or the Burn Forest order. Monthly fires also call twice with player -1. Check before using it as a slot. Windows only for now. The result is nil.
---| "ORDER_BURN_FOREST"          # (unused, commander): A commander burns the forest on its square. The result is nil.
---| "ORDER_CHOP_FOREST"          # (unused, commander): A commander chops the forest on its square. The result is nil.
---| "LIFEFORCE_DRAIN_SQUARE"     # (player, x, y, radiusSquares): runs at turn start for owned lifeforce-draining squares (when player gathers lifeforce, e.g. Pillar of Power) and for desolator units (player is -1, raises no Ghouls). Drains random squares within radiusSquares of (x, y) (1 for Pillar of Power, 0 for desolator; drain count isn't passed), which may raise Ghouls for player and eventually degrade terrain. Skipping next leaves the land unharmed while lifeforce income still arrives. The result is nil.
---| "SPEND_ALL_AP_AT"            # (player, x, y): Runs when units enter a contested square (after a step, teleport, summon, takeover or swap ritual): spends all action points of living units there belonging to player, or everyone's with -1, stopping them from moving before battle. Skipping next lets them keep their action points. The result is nil.
---| "SWAP_SQUARES"               # (x1, y1, x2, y2): Two squares trade records, as the Void's shuffle does. On Mac the result is nil. Result kept.
---| "TELEPORT_UNIT"              # (unit, x, y): One unit teleports to a square. The result is nil.
---| "UNIT_CLEAR_COMBAT_EFFECTS"        # (unit): clears a unit's battle afflictions and benefits (keeping lasting ones) in three cases: inside DAMAGE_UNIT only when a returning or immortal unit dies (not ordinary deaths), at the end of a living unit's step in PLAYER_TURN_UNIT_UPKEEP, and after a completed fight for every unit in the game, living or dead (not after battleStopRequested). Tell them apart with outer-wrap flags around DAMAGE_UNIT (test first) and PLAYER_TURN_UNIT_UPKEEP. Skipping next also keeps secondshape, mirror images, and Hit Points above maximum. The result is nil.
---| "GAME_MENU"                  # (): The Game Menu opens. Windows only for now. The result is nil.
---| "ARMY_COMMANDS_MENU"         # (commander): The army screen's menu opens. The result is nil.
---| "CEREMONY_SCREEN"            # (commander): The Ceremonies screen opens for a priest. Windows only for now. The result is nil.
---| "INCOME_DETAIL_SCREEN"       # (player, resource:kept): The map's income popup opens for a resource. Windows only for now. The result is nil.
---| "BATTLE_CREATE_TREES"        # (x, y): A battle's field gets its trees, bushes and boulders by the square. Windows only for now. The result is nil.
---| "BATTLE_DEPLOY"              # (filter:kept, x, y): The units of a fight are placed on the battlefield, the defender's side first, or both by the ambush layout. filter is -1 to place every unit, or a player, to place only the units that player sees. x and y are the battle's square. It also runs where no battle is fought: Transfer troops, the army view, a replay, and rituals that summon or promote. The result is nil.
---| "BATTLE_FIGHT_MOVE"          # (unit, x:kept, y:kept, mode:kept, animateMove:kept): An advance, siege engine move, tunneller surfacing, blink or landing at column x, row y. Mode 1 is an ordinary move, 3 allows pushing into an enemy cell. animateMove 1 slides the unit, 0 places it instantly. Only unit can change. next returns above 0 for a move, 0 to try another cell or move. On 0 a flier tries one cell shorter each time and walks if every landing fails. Choose its landing in BATTLE_FLY_MOVE. Return a whole number to replace next's result. Returning nothing keeps it, or gives 0 if you skipped next.
---| "BATTLE_FLY_MOVE"            # (unit): Inside BATTLE_ADVANCE_UNIT, a flier on its half of the field can fly up to 3 cells forward via BATTLE_FIGHT_MOVE mode 1. Excludes ambushes, confusion, flight from battle and pursuit of a chosen enemy. next returns 1 to end the move or 0 to walk this turn. To choose the landing, skip next, write unitBattleX and unitBattleY and return 1. The move pushes up to 16 units aside. Or write after next and keep its result. To hold the flier still skip BATTLE_ADVANCE_UNIT. Return a whole number to replace next's result. Returning nothing keeps it, or gives 0 if you skipped next.
---| "BATTLE_FLEE"                # (unit): A unit flees the battlefield. The result is nil.
---| "BATTLE_FEAR_CHECK"          # (): Each round's fear check of every unit on the field. The result is nil.
---| "BATTLE_CLOUD_STEP"          # (unit): Runs right after each unit's BATTLE_ADVANCE_UNIT and once per living unit in rounds below 0: units with poisoncloud, diseasecloud or desolcloud lay clouds within (value - 1) cells, hurting units inside at round end in BATTLE_WALL_EFFECTS via WEAPON_HIT with attacker -1. Skipping next lays no new cloud. The result is nil.
---| "BATTLE_ENSNARE_CHECK"       # (unit): Runs once a round before a unit's first attack (or after attacks if none; skips incapacitated units): tests whether Strength is at least a random roll to break free before attacking: 8 to 13 for Earth gripped, 7 to 12 for Stuck in net, 6 to 11 for Entangled (otherwise BATTLE_ENSNARE_RELEASE checks after attacking). Skipping next keeps the holds for the attack. The result is nil.
---| "BATTLE_ENSNARE_RELEASE"     # (unit): Once per unit each round, after its first attack or even if it never attacks, and again each closing round. Each hold gets a separate roll to wear off. All can stay. The result is nil.
---| "BATTLE_WALL_ENCHANTS"       # (): Applies wall enchantments to wall cells at the start of every battle, each round and after the fight. The result is nil.
---| "BATTLE_WALL_EFFECTS"        # (): Applies wall and field effects such as Wall of Fire and Lightning each round, including each closing round after the fight is decided. The result is nil.
---| "BATTLE_START_EFFECTS"         # (): Runs once at fight start (after deploy, before round -15; replays too): clears old battle counters and mirror images, then applies mirrorimages, twistfate, and (for the defender's units only) sleeper and snowsleeper (on snowy or cold squares) to put them Asleep. Skipping next skips all of it, clearing included. The result is nil.
---| "BATTLE_TUNNEL_MOVE"         # (unit): A unit with tunnelmove burrows if on the field or surfaces near a target if burrowed. Without an advance rank it does neither. next returns above 0 to end the move, 0 to continue on foot. Return a whole number to replace next's result. Returning nothing keeps it, or gives 0 if you skipped next.
---| "BATTLE_BANISH"              # (unit): A unit is banished from the field. The result is nil.
---| "BATTLE_DEPLOY_UNIT"         # (unit, x:kept, y:kept): Places a unit at battle column x (0 to battleWidth minus 1) and row y (0 to 19), including summons and splits during the fight. The game passes its placement mode on without showing it to the script. The result is nil.
---| "BATTLE_AFTER_FIGHT_UPKEEP"  # (x, y): After a fight on a square: tagalong commanders, survivors' experience, charge refills. The result is nil.
---| "BATTLE_AFTERMATH_RETURN"    # (x, y, winner): winner is the square's army owner after the fight. Only burrowed and fled units on that player's team return. The others take 9999 damage. With winner below 0 all of them take that damage. The result is nil.
---| "BATTLE_MR_ROLL"             # (unit): A unit's magic resistance roll against a weapon with the mr flag or any hit of damage type 6 (stun). The unit resists when the roll is below its magic resistance. A script reads no result (nil), but a wrap that returns a whole number gives it to the game: 1 resists, 0 doesn't. Windows only for now.
---| "BATTLE_SUMMON_WEAPON"       # (): Runs when a weapon with damage type 18 ("Summon <monster>"; from maxsum or 25 onward each further summon has a 50% chance to fail, and one failure stops that monster from being summoned again in the battle; units leave after battle) or damage type 11 ("Release ...") strikes a cell, usually inside BATTLE_ATTACK. Get the summoner from outer BATTLE_ATTACK and each summoned unit and monster from NEW_UNIT inside next. Skipping next summons nothing (nextwep still fires; use coe5.battleSummon to replace). Windows only for now. The result is nil.
---| "BATTLE_GATE_SWAP"           # (): Runs at least once at every battle's setup. At a siege it runs once per gate type in the fort to replace Wooden Gates on the battle map (Iron Gate for irongate, Enchanted Gate for enchantedgate). With no gate to place the game removes the Wooden Gates. Skip next to leave them in place. The result is nil.
---| "BATTLE_SPREAD_COLLAPSE"     # (): A ship sinks part by part: when a ship part that holds others up dies in a battle, the parts of the same ship on the eight cells around it are marked to sink. A script gets no arguments. Skip next and those parts stay up. The result is nil.
---| "UNIT_CURE_AFFLICTION"       # (unit): Clears one affliction on the unit, the first found in this order: Diseased, Festering wound (a lifeless unit loses both together first), Blind, Feebleminded, Death wish, Battle fright, Debilitating wound, Chest wound, Lost an eye (one eye per call), Temporary insanity, Never healing wound; with none of those, cures one mod-declared affliction instead. Only the unit is passed; compare unitStateFlags (or coe5.hasModAffliction for mod afflictions) before and after to see which was cleared. next returns 1 for a cure, 0 for nothing to cure. Only an immortal's reform uses the result. Return a whole number to replace next's result. Returning nothing keeps it, or gives 0 if you skipped next.
---| "UNIT_HP_SHAPE_CHANGE"        # (unit): checks a living unit's current Hit Points against shrinkhp (next monster) and growhp (previous monster), possibly stepping through multiple forms. Runs inside every DAMAGE_UNIT (including healing), once per battle round after regeneration, and at the player's turn start after between-turn healing (even if unhealed). Skipping next keeps the current monster until the next check. The result is nil.
---| "SET_UNIT_BERSERK"                # (unit, on): With `on` set to 1 the unit goes berserk and gains a fifth of its monster's Hit Points. With 0 it stops and takes those points back as damage, which can kill. Every battle transformation passes 0 even for a unit that wasn't berserk. Skip next to prevent the change. Windows only for now. The result is nil.
---| "UNIT_RANDOM_AFFLICTION"     # (unit): Runs for a new unit with minorstartaff and for the event command makeminoraff: gives one of five injuries at 20% each (Lost an eye, Battle fright or Death wish, Chest wound, Never healing or Festering wound, Debilitating wound). Compare unitStateFlags before and after next to see which was given. The result is nil.
---| "REVEAL_TERRAIN_ON_PLANE"    # (player, plane, terrain:kept): A player sees every square of a terrain code on a plane. A wrap accepts 0 to planeLastIndex including mod planes, while coe5.revealTerrainOnPlane accepts only 0 to 10. Result kept.
---| "NEAR_TERRAIN_SQUARE"        # (plane, terrain:kept, x, y): During WANDERER_PICK_TARGET, searches outward from (x, y) for the terrain code, accepting each match at 30%. The game can pass a negative plane for the whole map. A wrap can change plane to 0 through planeLastIndex including mod planes. The result is nil so the square can't be read here. coe5.nearTerrainSquare draws again (planes 0 to 10, also -1 on Windows for the whole map). Skipping next keeps any earlier square from this pick. Usually there's none and the wanderer tries other targets.
---| "PLAY_SAMPLE"                # (sample:kept, volumeChange): Plays a sound effect (runs even if muted or unseen; music is START_TUNE). sample is 0 to sampleHighest (as .c5m sound and flysound: e.g. 1 Spear, 8 Sword, 14 Bow, 16 Fire, 24 Lightning, 39 Frost, 57 Summoning; 125 to 150 class tunes, 155 to 168 general tunes, 170+ mod samples); volumeChange is percent added to sound volume (0 normal, -50 half, -100 silent, 100 double). Skip next to mute, or skip and call coe5.playSample for another sound. Windows only for now. The result is nil.
---| "SQUARE_SPAWNS_AND_GROVE_REVERSION"            # (x, y): The month's step for one square's forest: a grove enchantment of the square's owner spawns a Forest Shepherd at 33%, the square's other spawns run (revels, wild animals, storms, the troll forest), any Recuperating Ancient Forest turns into Ancient Forest at 20%, and off the Primal Plane a Sacred Grove, Grove of Gaia or Primal Forest whose owner has no grove power reverts to Ancient Forest at 10%. It runs for every square at each month's end. The result is nil.
---| "GEN_RARE_SQUARE"            # (x, y): World generation puts a rare terrain on a square. The result is nil.
---| "RANDOM_ITEM_PICK"           # (unit, itemType:kept, rarePercent, ability:kept, abilityValue:kept): The game picks a random item: a shop's offers, start equipment, a random item gift, ground items and grave robbing. unit will hold it, -1 for none. itemType is the item type wanted (itemSlotType's numbers), -1 for any. rarePercent is the chance the pick may take a rare item. ability is an ability the item must have, 0 for none, and abilityValue the value that ability must have. The result is the item, -1 when none was found. Don't skip next: the game then takes item 0. Windows only for now. Result kept.
---| "GEN_RANDOM_MAP"          # (): World generation builds the random map. The result is nil.
---| "GEN_NORTH_SOUTH_TERRAIN"         # (): World generation's polar and tropical pass, when the north or south part is above 0: a cold Plain becomes Tundra, a hot Plain Savanna, a hot Forest or Ancient Forest Jungle. Skip next for no tundra or jungle by temperature. Windows only for now. The result is nil.
---| "GEN_REMOVE_SMALL_ISLANDS" # (): World generation fills in small islands of sea. The result is nil.
---| "GEN_RIVER_CROSSINGS"     # (): World generation places the fords and bridges. On Mac the result is nil. Result kept.
---| "GEN_ANCIENT_FOREST"      # (): World generation places one Ancient Forest. On Mac the result is nil. Result kept.
---| "GEN_CLEAR_AREA"          # (x, y): Runs during Elysium generation right before placing the Capital (terrain 207): walks randomly over 10 nearby squares from (x, y), turning land features such as villages and forests into bare ground (Plain, Savanna, Desert or Tundra) and mountain features into plain Mountains. Changing x, y moves the clearing, not the Capital. On Mac x or y below 0 isn't seen. The result is nil.
---| "GEN_ADJUST_TEMPERATURE"  # (): World generation adjusts each square's temperature by what is near it. The result is nil.
---| "GEN_MARK_RIVER"                 # (x1, y1, x2, y2, mark:kept, mode:kept): World generation finds a river's course, the cheapest path from (x1, y1) to (x2, y2) or to the first water on the way, and marks the path with `mark` starting one square after (x1, y1). Its caller then lays River or lava on the marked squares. `mode` is the cost rule: 0 plain, 1 the Inferno's, 2 with walls dear. The result is 1. Result kept.
---| "GEN_DIAGONAL_FIX"           # (plane): Runs when Agartha (plane 3) is built or a home there is dug out: wherever two open cave squares touch only at a corner between two Cave Walls, fills a Rock Ground square there with Cave Wall. Result (nil on Mac): squares filled. A wrap can pass 0 to planeLastIndex including mod planes on Windows. Mac keeps plane 3. Result kept.
---| "GEN_UPDATE_MOIST_WALLS"     # (plane): Runs on Agartha (plane 3) when built, when a home is dug out, or after a dig floods a square: turns every Cave Wall next to water (excluding Lake, Enchanted Lake, Mirror Pool) into Moist Cave Wall (350), turns others back to Cave Wall, and redraws ground. A wrap can pass 0 to planeLastIndex including mod planes. The result is nil.
---| "GEN_TERRAIN_BLOB"           # (terrain:kept, x, y, walks, onto:kept, maxDistance:kept): World generation lays a patch of a terrain: `walks` is how many random walks go out from (x, y), each laying `terrain` on the first square it finds that may take it. `onto` is the terrain it may replace, -1 for any, and maxDistance how far from the start a walk goes. The result is how many squares were laid. Result kept.
---| "CREATE_CELESTIAL_PLANE"     # (): World generation builds the Celestial Plane. The result is nil.
---| "CREATE_SKY_PLANE"           # (): World generation builds the Sky. The result is nil.
---| "CREATE_AGARTHA_PLANE"       # (): World generation builds Agartha. The result is nil.
---| "CREATE_INFERNO_PLANE"       # (): World generation builds the Inferno. The result is nil.
---| "CREATE_HADES_PLANE"         # (): World generation builds Hades. The result is nil.
---| "CREATE_ELEMENTAL_PLANE"     # (): World generation builds the Elemental Planes. The result is nil.
---| "LOAD_AZTLAN_PLANE"          # (): World generation loads Aztlan. The result is nil.
---| "LOAD_PRIMAL_PLANE"          # (): World generation loads the Primal Plane. The result is nil.
---| "AUTO_RECRUIT"               # (): The auto recruit of the player whose turn it is runs. The result is nil.
---| "USE_LIBRARY"                # (unit): Tries to use a library. unit is the commander's unit. The AI tries on a 20% roll on any square. Nothing happens without a library, a commander able to act and a magic path. The result is nil.
---| "ADD_GROUND_ITEMS"           # (x, y): Runs only during world generation when populating planes' treasure sites (never during play): puts random items of any type into the square's 6 ground slots (extras are lost; count and rarity aren't passed). Read squareItem 0 to 5 after next to see them, or skip next and write squareItem 0 to 5 directly (coe5.gen.addGroundItems is refused here; it works only while building a mod's plane). Windows only for now. The result is nil.
---| "VOID_INSANITY"              # (unit, x, y): A commander looks at (x, y) through a Crystal Globe, scrying or another ritual. If the target is on the Void (plane 9) or has Void terrain, the commander's unit gains insanity unless it has voidsanity. The commander stays in place. Skip next for no insanity. The result is nil.
---| "WANDERER_PICK_TARGET"       # (commander, objective:kept): Runs at each player's turn for a wanderer with commanderAiTargetX below 0. objective is the number in wander, indwander, infwander, celwander or hadeswander (1 to 19 in the manual, 20 for random land). A second wander command can try if the first fails. Scripts read nil, but returning a number replaces the game's answer. Return nothing to keep it. On 1 the game writes commanderAiTargetX and commanderAiTargetY just after the wrap. On 0 it takes a random step one time in five, otherwise rests. -1 removes the commander and followers, -2 means no move. Set both coordinates before MOVE_WANDERING_MONSTERS' next to bypass this pick, or read them afterwards if still travelling.
---| "WANDERER_PICK_UP"           # (commander): Free units on a wanderer's square join it. Windows only for now. Result kept.
---| "SET_UNITS_TO_HOLD"                 # (player, x, y): Units on a square are told to hold. On Mac the result is nil. Result kept.
---| "LIBRARY_SCREEN"             # (unit), the commander's unit: The library screen opens. The result is nil.
---| "CHOP_BURN_SCREEN"           # (): The Chop & Burn window opens. The result is nil.
---| "SLAVE_HUNT_SCREEN"          # (): The Hunt for Slaves screen opens. The result is nil.
---| "UNIT_STATS_SCREEN"          # (unit): The unit stats screen opens. The result is nil.
---| "ITEM_INFO_SCREEN"           # (item): An item's info screen opens. Windows only for now. The result is nil.
---| "WEAPON_INFO_SCREEN"         # (weapon): A weapon's info window opens. Windows only for now. The result is nil.
---| "PLANE_INFO_SCREEN"          # (plane): A plane's info screen opens. A wrap accepts 0 to planeLastIndex including mod planes, while coe5.openPlaneInfo accepts only 0 to 10. The result is nil.
---| "BATTLE_INTRO_SCREEN"        # (attacker, defender, x, y): The Fight box before a shown battle (after deploy, before round -15; waits for a click). attacker and defender are player numbers (0 to 47, like battleAttacker and battleDefender), not units; x, y is the battle square. Changing arguments changes only the box display, not the battle. Skipping next starts the battle without the box. Windows only for now. The result is nil.
---| "COMMANDER_SET_DONE"         # (): The selected commander is marked done for this turn. Windows only for now. The result is nil.
---| "SELECT_NEXT_COMMANDER"      # (): The map selects the next commander. The result is nil.
---| "SELECT_PREV_COMMANDER"      # (): The map selects the previous commander. Windows only for now. The result is nil.
---| "RUN_HATREDS"                # (): The month's hatreds run: a unit with a hatred may kill a hated unit on the same team, as coe5.runHatreds does. The result is nil.
---| "SANDSTORM_CLOUD_UPDATE"     # (): Runs in half the months at random before MIST_SPREAD to update all clouds on the Sky plane (named for faster breakup over Elysium desert): clouds grow, turn Unstable or Dispersing, or vanish to open Sky, and half of Unstable and Dispersing Clouds drift one square carrying their units. Skipping next leaves clouds still. The result is nil.
---| "TAINTED_MAGIC_PASS"         # (unused:kept, unused:kept): The month's mark of tainted magic: on each void gateway square, at 50%, one living unit there that is not a Horror gets the Horror mark, or the strong mark at 10% when it has one. It runs at each month's end while magic is tainted. Its two arguments are fixed numbers the game doesn't read. Skip next for no marks that month. The result is nil.
---| "HERO_ARRIVAL"               # (player): Runs at every player's turn start (rolls nothing before turn 2) to roll whether a class hero, unexpected hero or old weapon master arrives, whether or not one comes; only the player is passed. The result is nil.
---| "CLEAN_SQUARE"               # (x, y): The game tidies a square's ownership: it frees the square when its owner can no longer own it, works out the square's army owner again from the units there, and clears holdit on them. It runs for every square at each month's end, and when a ritual promotes a unit on a square. The result is nil.
---| "ADJUST_FOR_SNOW"            # (x, y, width:kept, height:kept): Updates squareGround (never squareTerrain) over the width by height box from top-left (x, y) (1, 1 for one square): runs monthly after TEMPERATURE_CHANGE, at new game start, after terrain or temperature changes, and in the map editor. Switches ground and rivers between snow or frozen and warm ground at temperature 0. The result is nil.
---| "START_TUNE"                 # (tune:kept, force): Starts music (main menu, game start, human turns after 15 minutes, Game Over, LAN client). `tune` is 0 to sampleHighest: 125 to 150 class tunes, 155 to 168 general tunes (161 main menu), or mod music samples (sampleismusic, sampleisloopmusic). `force` 0 or less keeps the current tune if it already matches; above 0 restarts it. Skip next to keep current music, or skip and call coe5.startTune to play another. The result is nil.
---| "SQUARE_SET_OWNER"           # (x, y, player): A square's owner is written, and nothing else: no income, sight, event or message follows. player is the new owner, -1 for none. It runs inside a conquest (CONQUER_SQUARE, the whole taking of a square), when a square's terrain changes in play, and on a LAN client for an ally's move; other places write the owner without it. Windows only for now. The result is nil.
---| "TEAMLESS_OWN_TEAM"          # (): Runs on a LAN host when starting from setup, and on Mac for every new world (Windows single player does this without the site): assigns each slot with playerTeam below 0 to team 100 + slot so unteamed players aren't accidental allies. Skipping next leaves them unteamed. The result is nil.
---| "ADD_BENEFIT"                # (unit): A unit gains benefits: a hit by a weapon with a benefit, and its turn upkeep. When they raise its maximum Hit Points, its Hit Points rise by the same. A script doesn't get the benefit bits. Skip next for no benefit. Windows only for now. The result is nil.
---| "GEN_APPLY_SOCIETY_SETTINGS"            # (society:kept): The society's world constants are set. Windows only for now. The result is nil.
---| "MOVE_STEP_AFTER"            # (): After an army's step onto a square on the map. On a contested square it is the overrun check or an ambush, else the army loses its action points there. On a square the army now holds it is the conquest check, the spy hunt (SPY_CAUGHT) and new sight. It runs after every step of a human's and an AI's move. A script gets no arguments. Skip next and all of that is skipped. The result is nil.
---| "NUMBER_BOX"                 # (title, prompt): Opens the game's number entry box (North/South part, LAN port, map editor, coe5.numberBox). title and prompt may be changed (avoid % in prompt). Result: number typed (letters read 0), -1 Cancel, -2 Ok with nothing typed. Skipping next hides the box and gives the game 0. Result kept.
---| "ENCHANTS_DESTROYED_AT"      # (player, x, y): Runs when a step leaves the player's army at (x, y) without an enemy army there, even if the square was empty. Against an enemy army it runs only when the player takes the square after the fight. Also runs when the network repeats the move. Ends other teams' enchantments. Effects marked to stay, such as guilds, survive. The result is nil.
---| "STORM_SPAWN"                # (x, y): A square may spawn Storm Elementals. Windows only for now. The result is nil.
---| "WILD_SPAWN"                 # (x, y): Runs each month on squares with at least one active enchantment, regardless of type or owner. If the square's owner has the Lord of the Wild enchantment (3) there, a 50% roll can spawn animals for that player on a random Forest, Ancient Forest or `wildspawn` square within 3 squares. Use SQUARE_SPAWNS_AND_GROVE_REVERSION to run on every square. Windows only for now. The result is nil.
---| "REVELS_SPAWN"               # (x, y): A square may spawn its revelers. Windows only for now. The result is nil.
---| "HORROR_LORD_PICK"           # (x, y): One of the seven Horror lords, chosen at random, is put on square (x, y) for the Horrors (player 26): a Haunted City's pool, a gold mine's attack and the Void's spawns among its callers. A wrap may pass another square, or skip next for no lord. Windows only for now. The result is nil.
---| "PLAYER_GOLD_INCOME"            # (player): the gold (resource 0) a player gets at its next turn start. Every call of the game's income function: the turn start's payment, the top bar, the AI's plans, the game's statistics, and playerIncome, which reads through a wrap. The result is the income before the AI difficulty's percent (aiLevelBonus), which the turn start then applies; a wrap's result is the income the game uses.
---| "PLAYER_IRON_INCOME"            # (player): the iron (1) a player gets at its next turn start. As PLAYER_GOLD_INCOME, for this resource.
---| "PLAYER_HERBS_INCOME"           # (player): the herbs (2) a player gets at its next turn start. As PLAYER_GOLD_INCOME, for this resource.
---| "PLAYER_FUNGUS_INCOME"          # (player): the fungus (3) a player gets at its next turn start. As PLAYER_GOLD_INCOME, for this resource.
---| "PLAYER_SACRIFICES_INCOME"      # (player): the sacrifices (4) a player gets at its next turn start. As PLAYER_GOLD_INCOME, for this resource.
---| "PLAYER_HANDS_INCOME"           # (player): the hands of glory (5) a player gets at its next turn start. As PLAYER_GOLD_INCOME, for this resource.
---| "PLAYER_WEED_INCOME"            # (player): the enchanted weed (6) a player gets at its next turn start. As PLAYER_GOLD_INCOME, for this resource.
---| "PLAYER_TRADE_INCOME"           # (player): the trade points (11) a player gets at its next turn start. As PLAYER_GOLD_INCOME, for this resource.
---| "PLAYER_RELICS_INCOME"          # (player): the relics (12) a player gets at its next turn start. As PLAYER_GOLD_INCOME, for this resource.
---| "PLAYER_LIFEFORCE_INCOME"       # (player, drain): the lifeforce (13) a player gets at its next turn start; with drain 1, as the turn start asks, the game also drains the squares. As PLAYER_GOLD_INCOME, for this resource.
---| "PLAYER_GEM_INCOME"             # (kind, player): the gems of one kind a player gets at its next turn start, `kind` 0 to 3 for resources 7 to 10. As PLAYER_GOLD_INCOME; a wrap's `kind` stays 0 to 3.
---| "TRADE_INCOME_APPLY"            # (player): the trade step of the player's turn start, after the incomes: its trade type (playerTradeType) buys a resource with gold or sells one for gold, with that turn start's trade points (playerAiTrade). A wrap that skips next trades nothing; playerResource changes the stocks. The result is nil.
---| "RITUAL_COST_PERCENT"           # (commander, ritual): the percent of its costs the ritual charges the commander, where ritual is the ritual's number: 100 is the costs as listed, 50 half, 0 free. The game works it out after its discounts and rises (rebatelvl, rebatefx25 and rebatefx50, rebateterr20 and rebateterr50, the caster's classcost, the terrain's ritrebate, the rise with each cast): 100 charges the costs as listed, 50 half, 200 double, 0 nothing. Every call of the game's cost percent: the ritual screen's costs, the cast check before a cast and the payment, the AI's casts among them. A wrap's result is the percent all three use; the Sacrifice Level of a varcost ritual multiplies after it. A result below 0 is refused (out_of_range) and the vanilla value kept, 0 when the wrap skipped next. The AI's planning weighs the costs as listed, as it does the game's discounts.

-- Reading a value's name. The first word says what the first argument is:
--   player...      a player: 0 to 31, 32 to 47 for a mod's factions, or a faction's name (the notes say "per slot")
--   unit...        a unit, 0 to unitLastIndex
--   commander...   a commander, 0 to commanderLastIndex; commanderUnit gives its unit
--   square...      a square: x, then y. x runs across the whole world, where the planes lie side by side
--                  (planeX is a plane's first x, squarePlane the plane a square is on)
--   monster..., item..., class..., terrain..., ritual...   one record of that table, 0 to its ...LastIndex
--   weapon...      a weapon
--   enchant...     an active ritual effect, 0 to enchantLastIndex
--   plane...       a plane, 0 to planeLastIndex
--   battle...      the battle being fought, or the last one
--   gen...         a world generation setting: ...Chance and ...Share are per thousand and ...Percent is per hundred
--                  unless a note says otherwise (writable: most take -32768 to 65535, genNorthPercent and genSouthPercent
--                  take 0 to 100, and genRealmWord is a string). Society presets overwrite all 17 before each
--                  try of a random world, so write in a GEN_RANDOM_MAP wrap before next (or its before observer) on every
--                  run (on Windows, GEN_APPLY_SOCIETY_SETTINGS after next also works). Map files never run GEN_RANDOM_MAP
--                  (they use society 2; write in GEN_DECORATE_SQUARE before next for random squares, or in
--                  NEW_WORLD_CREATING_WORLD for a generated Sky).
--   launch..., ...Default   what new-game screens open with (writable; persist until exit, ignored once a game runs).
--                  launchSociety and uniqueRandomDefault are read when PLAY_GAME_NEW_WORLD's next starts; launchMapWidth,
--                  launchMapHeight, startPositionsDefault and wilderDefault are read when MAP_SETTINGS_SCREEN opens. While
--                  Random Map Settings is open, write society directly; Ok overwrites mapWidth, mapHeight,
--                  startPositionsFlags and wilder, so writes to those four count only after MAP_SETTINGS_SCREEN's next.
--   ai..., route...   numbers the game's AI and pathfinder use. A route searches with sea and Sky allowed first; if a
--                  route exceeds routeMaxSeas or routeMaxSkies, it searches again with routeNoSea and routeNoSky set to 1.
--                  Use SQUARE_MOVE_COST (returning 99999) to reliably block squares from routes.
-- New-game setup order: PLAY_GAME_NEW_WORLD before next (launchSociety, uniqueRandomDefault) -> command-line options copied
-- (scoreGraphs, battleReports, society, commonCause, wilder) -> MAP_SETTINGS_SCREEN before next (launchMapWidth/Height,
-- startPositionsDefault, wilderDefault; Ok writes mapWidth/Height, startPositionsFlags, wilder) -> NEW_WORLD_INIT_PARTICIPANTS
-- -> Setup Participants -> NEW_WORLD_CREATING_WORLD (last place for playerController/Class/Team/Name, newWorldUniqueRandom,
-- mapWidth/Height) -> class rolls and names -> world tries (society presets write gen..., then GEN_RANDOM_MAP) -> starts and
-- population (wilder).
-- Plane rectangles (planeX, planeY, planeWidth, planeHeight; elysiumWidth/Height are plane 0's): writing changes only the
-- rectangle (counts at once, saved) and moves no squares, units or other planes. Squares outside every plane get
-- squarePlane -1; overlaps belong to the earlier plane. Refused if planeX + planeWidth > 1000 or planeY + planeHeight > 160.
-- Map file values (mapVersion, mapFilePlane, mapPlaneIndex, mapFileHasPlane): reset at each file read (including Aztlan
-- and Primal files); Lua sees them in LOAD_MAP_PLANE, LOAD_AZTLAN_PLANE, LOAD_PRIMAL_PLANE and GEN_DECORATE_SQUARE.
-- Across values and calls (coe5_calls.lua): cell is a position on the battlefield and square is one on the world map;
-- most testField... calls need an open test field (the terrain, scenery and environment lookups need none);
-- ...ModAffliction... is an affliction declared with newaffliction; calls starting with give, take, set, add, remove,
-- learn, run, reveal and the like change the game; ...ByName takes a name string and ...ById takes a number; ...Mask
-- is a group of bits. Every old name still works and is listed as archived at the end of coe5.lua and coe5_calls.lua.
-- A value takes an argument when its note starts with "per slot" or "index", and none otherwise.
-- A few take the player first: unitBattleStrength (player, unit), and squareSeen, squareCitadel, squareBattleStrength
-- and squareRememberedBattleStrength (player, x, y). unitVisibleTo takes (unit, player); its site UNIT_VISIBLE_TO
-- takes (player, unit, x, y).
-- ...LastIndex is the highest number in use, for a loop from 0. ...Flags is a word of bits, which its note lists.
-- monster, weapon, item, class, terrain and ritual, alone, read or write one field of a record by its .c5m word:
-- coe5.get("monster", monster, "hp").
-- A value the game works out (unitArmor, squareCitadel, playerAbility) is read-only, and its note names the site
-- to wrap to change what the game uses (UNIT_ARMOR).
-- Names that sit close:
--   mapWidth and mapHeight are the map's size as Random Map Settings made it, and once the world is built mapWidth is
--   the width of every plane, Elysium2 (plane 10) included. elysiumWidth and elysiumHeight are plane 0's size now.
--   mainMapWidth is the width of every plane before Elysium2.
--   unitStr is the Strength a unit's screen shows. unitBattleStrength is the battle strength the AI and battles
--   compare.

---The game values coe5.get and coe5.set reach.
---@alias coe5.Variable
---| "turn"                  # integer: 0 on the first turn, -1 during setup. Writable, -1 to 250.
---| "networkGame"           # boolean. Read-only.
---| "loadedGame"            # integer: 1 from a save load until the first human turn after the load ends (or the month turns), then cleared to 0. Writable (0 or 1): nonzero at game start skips PLAY_GAME_NEW_WORLD; nonzero during play skips the next human PLAYER_TURN_START and resets to 0. Loads nothing itself (use coe5.loadGame). Setting it nonzero logs lua_loaded_game_set.
---| "loadedMapName"         # string: the map file the game started on, empty for a random map. Read-only.
---| "society"               # integer: 0 Random, 1 Dark Ages, 2 Agricultural, 3 Empire, 4 Fallen Empire, 5 Monarchy, 6 Dawn of a New Empire, 7-11 sub-societies; nothing else (the game's society table). Changes the moment the player clicks it.
---| "genAncientRuinChance"  # integer: chance per mille for open Elysium land to become an Ancient Temple, Old Castle Ruin, Sphinx or Ziggurat (half for Deep Sea temples; also Sky ruins). Writable (see gen... above; runs after settlements and castles).
---| "genLibraryChance"      # integer: chance per mille per try (1 to 5 tries by area) to place a Magic Library on Elysium, and share of Sky ruins that are libraries. Writable (see gen... above).
---| "genBattlefieldChance"  # integer: chance per mille for Plain, Tundra, Savanna (Elysium) or Clouds (Sky) to become an Old Battlefield or graveyard. Writable (see gen... above).
---| "genTowerChance"        # integer: chance per mille for open Elysium land to become a Guard or Watch Tower, Desert a Desert Palace, or Sky a Cloud Tower. Writable (see gen... above).
---| "genVillageChance"      # integer: chance per mille for inland Elysium Plain, Tundra or Savanna to become a settlement (also coasts, jungles, deserts, and Sky settlements). Writable (see gen... above).
---| "genTownShare"          # integer: share per mille of Elysium inland settlements trying to become a Town or City (also coast Ports, Desert Trading Posts, and Sky Cloud Cities). Writable (see gen... above).
---| "commonCause"           # integer: the Advanced Options checkbox. Changes the moment the player clicks it. Read during play and saved, so a change in a game counts. 0 off, 1 on: with it a player only loses when no one on its team has a citadel or a commander.
---| "scoreGraphs"           # integer: 0 off, 1 on (nonzero counts as on), saved with the game. Writable: takes effect at once in play (F5, top bar, F2). For a new game write in MAP_SETTINGS_SCREEN before or after next (earlier writes are overwritten from the command line).
---| "battleReports"         # integer: 0 off, 1 on (nonzero hides battles and sends monthly replay reports; always on in network games), saved. Writable: takes effect from the next battle, and delays game end with gameWinner. For a new game write in MAP_SETTINGS_SCREEN before or after next.
---| "mapWidth"              # integer: width of all planes side by side (written at Random Map Settings Ok; a map file's mapsize overwrites it). Writable, 20 to 999 for a new world: write after MAP_SETTINGS_SCREEN's next, up to NEW_WORLD_CREATING_WORLD (before the screen, use launchMapWidth). In play a write moves no squares and only changes loop bounds.
---| "mapHeight"             # integer: map height shared by all planes. Writable, 20 to 159 for a new world, with mapWidth's timing. In play a write moves no squares.
---| "startPositionsFlags"            # integer: bitmask (saved): 1 nostartcitadels, 2 nocitynames, 4 Blood Sun active, 8 Clustered, 16 West / East (neither 8 nor 16 is Random). Test bits with &, not ==. Writable: write after MAP_SETTINGS_SCREEN's next through GEN_RANDOM_MAP, changing only bits 8 and 16 so other flags stay intact.
---| "wilder"                # integer: 1 off, 2 on (multiplies independent unit numbers, roughly doubling them; 0 only before the first game and shrinks independents). Writable, 0 to 2 (use 1 for off): for a new game write after MAP_SETTINGS_SCREEN's next through GEN_RANDOM_MAP; in play affects later spawns and is saved.
---| "mainMapWidth"          # integer: width of all planes before Elysium2 (plane 10), equal to mapWidth without Elysium2. Writable, 0 to 1000, but reset on plane add, world generation and load; in play moves no squares and only changes loop bounds and where Elysium2 starts.
---| "northPart"             # integer: Random Map Settings' snowy north percent (-1 is default 25; not saved or reset between games). Writable, -1 to 100: society presets copy it into genNorthPercent before each try, so write before a try (after MAP_SETTINGS_SCREEN's next or in NEW_WORLD_CREATING_WORLD); inside GEN_RANDOM_MAP write genNorthPercent instead. Keep northPart + southPart at 100 or less.
---| "southPart"             # integer: Random Map Settings' arid south percent (-1 is default 35; not saved or reset). Writable, -1 to 100, with northPart's timing (copied into genSouthPercent before each try).
---| "playerController"        # per slot, integer: 0 human, 1 AI, 2 independent (24 to 30), -1 no player, -2 open network seat, -3 human just eliminated (one last turn), -4 eliminated, 4 map-file sleeper AI, 5 remote human. Test below 0 for out of the game (not == coe5.controller.removed). Writable: in setup after NEW_WORLD_INIT_PARTICIPANTS through NEW_WORLD_CREATING_WORLD; in play switches control from that slot's next turn without creating or deleting units.
---| "playerClass"             # per slot, integer: class newclass number (1 Baron, 2 Necromancer, ...; below 1 is Random until rolled; max 249). Writable: in setup write after NEW_WORLD_INIT_PARTICIPANTS through NEW_WORLD_CREATING_WORLD (rolls happen right after; writing 0 later leaves class 0). In play changes recruiting, income and class rules without changing existing units or citadels.
---| "playerAiLevel"                # per slot, integer: AI difficulty, 2 (Jester) by default. Read at each turn start and saved, so a change in a game counts. At most 10: the game stops on a level outside 1 to 10 at an AI's turn.
---| "playerTeam"              # per slot, integer: allies share a positive number. In setup -1 is no team and 1 to 12 are teams; once built, unteamed slots hold 100 + slot (slot 5 is 105). Writable: in setup through NEW_WORLD_CREATING_WORLD; in play takes effect at once (write 100 + slot for no team) and is saved.
---| "playerName"              # per slot, string, up to 31 characters (avoid commas). Writable: writing by the end of NEW_WORLD_CREATING_WORLD skips the human name box and AI auto-naming (names are filled inside PLAY_GAME_NEW_WORLD's next right after NEW_WORLD_CREATING_WORLD). In play renames at once and is saved.
---| "playerColorRed"          # per slot, number 0 to 1: the red of the player's colour, the square on Setup Participants. Takes what the game stores: a finite number from -8421505 to 8421504 (playercolor's whole numbers over 255); NaN or an infinity is refused (reason=not_finite). Writable and saved. PLAY_GAME_NEW_WORLD's next resets each slot to its palette colour. From NEW_WORLD_INIT_PARTICIPANTS on, writes show immediately. A player's choice or random colours can replace them. LAN clients get the host's colours on joining. Later writes affect only that machine.
---| "playerColorGreen"        # per slot, number 0 to 1: the colour's green. Writable and saved. PLAY_GAME_NEW_WORLD's next resets each slot to its palette colour. From NEW_WORLD_INIT_PARTICIPANTS on, writes show immediately. A player's choice or random colours can replace them. LAN clients get the host's colours on joining. Later writes affect only that machine.
---| "playerColorBlue"         # per slot, number 0 to 1: the colour's blue. Writable and saved. PLAY_GAME_NEW_WORLD's next resets each slot to its palette colour. From NEW_WORLD_INIT_PARTICIPANTS on, writes show immediately. A player's choice or random colours can replace them. LAN clients get the host's colours on joining. Later writes affect only that machine.
---| "playerResource"          # per slot and resource, integer: how much of resource 0-13 (resourceName's order, 0 Gold) the player has. coe5.get("playerResource", slot, resource), coe5.set("playerResource", slot, resource, value).
---| "playerAiIncome"          # index: a player 0-31 (not mod factions 32-47), then resource 0-13, integer: playerIncome as the game pays an AI of the player's AI level, for a human too: a human a script plays as an AI (coe5.runAiTurn) gets a human's 100% meanwhile, and this reads what its AI would get. 0 for a slot that is neither a human nor an AI. Read-only; a wrap of PLAYER_GOLD_INCOME or another income site changes what the game pays, and this reads through them. For an AI player it equals playerIncome. For a human it is what the game would pay that player as an AI of its playerAiLevel level.
---| "playerAiTrade"           # index: a player 0-31 (not mod factions 32-47), then resource 0-13, integer: how much of the resource the trade step of the player's next turn start adds, or takes when negative. Only Gold, the traded resource and Trade (11) ever change, so for an AI player the gold after its next turn start is gold now + playerAiIncome(player, 0) + playerAiTrade(player, 0) (a human is paid playerIncome instead). The step is as the game runs it after paying the incomes (playerAiIncome): the player's trade type (playerTradeType) buys a resource with gold or sells one for gold, with that turn start's trade points. Negative for what it pays (the gold of a buy, the resource of a sell, the trade points), positive for what it gets. Read with the stocks of now plus those incomes; the step's random draw can give one unit more or less, and the more likely is taken; type 23's gem is that draw's, so no gem is listed. 0 with no trade type. The trade points are that turn start's trade income alone: a Trade stock left over is overwritten, not added. The game fights a player's battles after its turn, waiting for the last teammate in a row when the next player is on the same team, so a read in an AI_TURN `after` observer comes before them. Read-only; a wrap of TRADE_INCOME_APPLY changes the step (Windows and Mac), and the income sites change the trade points.
---| "playerIncome"            # index: a player 0-31 (not mod factions 32-47), then resource 0-13, integer: what the player gets of the resource at its next turn start, as the game works it out then: each special resource (all but Gold, Iron and Trade) only while the player has a commander who gathers it, then an AI's difficulty percent (a human's is 100; an AI's 100 plus its level's bonus, a quarter of a positive bonus more for the special resources, and that quarter less for Gold, Iron and Trade while the AI has any special income). Trade is the trade points. 0 for a slot that is neither a human nor an AI. Read-only; a wrap of PLAYER_GOLD_INCOME or another income site changes what the game pays, and this reads through them.
---| "playerTradeType"         # per slot, integer 0-24: what trade points do at next turn start: 0 none; odd buys with gold, even sells for gold (1-2 iron, 3-4 sacrifices, 5-6 hands, 7-8 herbs, 9-10 fungus, 11-12 weed, 13-14 Ruby, 15-16 Sapphire, 17-18 Diamond, 19-20 Emerald, 21-22 relics); 23 random gem bought; 24 gems sold in order. Writable, 0 to 24 (for an AI player, write in PLAYER_TURN_END or later so its AI move doesn't overwrite it).
---| "playerTradeMode"         # per slot, integer: how much the player's trade step trades at its next turn start: 1 normal, any value above 1 doubled. The game's AI writes it with playerTradeType at the end of its move, 2 when it picks a buy with gold above 500; a human's trade screen writes both too. playerTradeType is what the trade points turn into, and this is how much. Writable.
---| "newWorldUniqueRandom"  # integer: 0 off, 1 on (nonzero means Random slots roll distinct classes; starts from uniqueRandomDefault). Readable and writable in NEW_WORLD_*, PARTICIPANTS_* (except PARTICIPANTS_DIFFICULTY_WAIT), and MAP_SETTINGS_SCREEN wraps (nil elsewhere); writable as late as NEW_WORLD_CREATING_WORLD.
---| "launchMapWidth"               # integer: command-line --mapw (below 1 if unset; see launch... above). Writable, keep 20 to 999 (set both width and height; with launchSociety >= 0, skips Random Map Settings altogether). Never reset automatically; set back to 0 to restore normal sizing.
---| "launchMapHeight"               # integer: command-line --maph (below 1 if unset; see launch... above). Writable, keep 20 to 159; as launchMapWidth.
---| "launchSociety"            # integer: command-line --society (0 Random to 11; below 0 if unset; see launch... above). Writable before PLAY_GAME_NEW_WORLD's next (copied into society at start; inside MAP_SETTINGS_SCREEN write society instead). With a launch map size >= 1 and this >= 0, skips Random Map Settings.
---| "launchAllowSubSociety"            # boolean: the --subsoc setting. True lists sub-societies in Random Map Settings and keeps Random to main societies. False hides sub-societies but lets Random pick one. Writable before MAP_SETTINGS_SCREEN's next for both the list and the roll on Ok. Stays set until the game closes.
---| "startPositionsDefault"          # integer: Random Map Settings' default start positions: 0 Random, 1 Clustered, 2 West / East (see launch... above). Writable, 0 to 2, before MAP_SETTINGS_SCREEN's next; after the screen closes write startPositionsFlags (bits 8 and 16).
---| "wilderDefault"         # boolean: whether Random Map Settings opens with Wilder ticked (see launch... above). Writable, true or false only (numbers are refused), before MAP_SETTINGS_SCREEN's next; afterwards write wilder (1 off, 2 on).
---| "setupNetwork"          # boolean: true while a network game is set up. Read-only.
---| "aiLevelName"           # index 0-10, string: the AI difficulty names that playerAiLevel indexes. Writable, cut to 99 bytes: the name the game shows from then on, until the game closes. On Mac the list that opens from a player's AI level keeps the game's names.
---| "screenW"               # integer: the game's UI width. Writable; the game works it out again each frame.
---| "screenH"               # integer: the game's UI height. UI y counts up from the bottom. Writable; the game works it out again each frame.
---| "hoveredId"             # integer: the id of the line under the pointer, as the file browser reads it right after its wait. A row id past the browser's last listed file doesn't reach its Delete (see FILE_BROWSER_WAIT). An id is the number a screen gives each line it draws, the number its _WAIT site returns on a click. The game works it out again when the pointer moves, so a write holds until then.
---| "bannerFade"            # number: the mod banner column's opacity, 0 to 1. The game lowers it every frame and draws the banners only while it is above 0.
---| "activePlayer"          # integer: slot currently acting (0 to 31, independents included); -1 at the main menu, 999 during setup, 32 during the month's update (check 0 to 31 before using as a slot). Writable (-1 to 31, up to 47 with mod factions), and it is the turn loop's counter: leaving another slot written makes the next turn continue from that slot + 1. Write it only while it reads 0 to 31 (999 is refused, and 32 is refused without mod factions), and restore the old value before returning.
---| "season"                # integer: 0 Summer, 1 Autumn, 2 Winter, 3 Spring. Writable, 0 to 3.
---| "seasonName"            # index 0-3, string: the game's name for a season ("Winter"). Writable, as aiLevelName.
---| "date"                  # string: the date as the map shows it, "Mid Summer of year 0". Writable, up to 99 characters. The game builds it again each time it shows the date.
---| "elysiumWidth"          # integer: plane 0's width (planeWidth 0; see plane rectangle above). Writable, 0 to 1000 - planeX(0); moves no squares, units or other planes, and leaves mapWidth and mainMapWidth unchanged.
---| "elysiumHeight"         # integer: plane 0's height (planeHeight 0; see plane rectangle above). Writable, 0 to 160 - planeY(0); as elysiumWidth.
---| "uniqueRandomDefault"   # boolean: whether Setup Participants' "unique random players" box starts ticked (see launch... above). Writable, true or false only, before PLAY_GAME_NEW_WORLD's next (copied into newWorldUniqueRandom there; later write newWorldUniqueRandom).
---| "playerFixedClass"         # per slot, integer: class locked by a loaded map's #fixedplayer line, or -1 for no lock (0 locks to Random). Writable in MAP_SETTINGS_SCREEN after next or in NEW_WORLD_INIT_PARTICIPANTS (copied into playerClass right after); unread in play.
---| "playerFixedController"    # per slot, integer: map file's fixedplayer controller (coe5.controller). With -1 the game skips all four locks for this slot. Writable. To set the starting controller, write after MAP_SETTINGS_SCREEN's next through the end of NEW_WORLD_INIT_PARTICIPANTS (absent on a LAN host). The game then copies controller, class, AI level and team once. On Setup Participants a later write only changes which buttons work. 1 keeps an AI from becoming human.
---| "playerFixedAiLevel"            # per slot, integer: AI difficulty locked by the map, -1 for no lock. Writable, -32768 to 10. A copied value of 0 or below other than -1 stops the game on that AI's turn. Write after MAP_SETTINGS_SCREEN's next through NEW_WORLD_INIT_PARTICIPANTS with playerFixedController set. On Setup Participants a positive value only locks the button.
---| "playerFixedTeam"          # per slot, integer: map's team lock, 1 to 12 for a team, 0 for no allies, -1 for no lock. Writable. To set the starting team, write after MAP_SETTINGS_SCREEN's next through NEW_WORLD_INIT_PARTICIPANTS. Copied once to playerTeam only if playerFixedController isn't -1. On Setup Participants a positive value only locks the button.
---| "eventVar"              # index 0-9999, integer: the .c5m event variables that setvar and +varequal use.
---| "modLastIndex"          # integer: the last index in the game's mod list. Read-only.
---| "modName"               # index 0 to modLastIndex, string: the mod's .c5m name. Read-only.
---| "modFolder"             # index 0 to modLastIndex, string: full path to the mod's folder on disk (with no trailing separator; Workshop path for subscribed mods; slashes may vary on Windows). Read-only (no sandbox file calls take a disk path).
---| "modEnabled"            # index 0 to modLastIndex, integer: nonzero when enabled on the Mods screen. Read-only.
---| "monsterName"           # index 0 to monsterLastIndex, string (empty for an unused index). Writable, any mod's or the game's, cut to 47 bytes: coe5.findMonster and the game's lookups by name then find it by the new name, as after the .c5m word name.
---| "monsterMod"            # index 0 to monsterLastIndex, string: the name of the mod whose newmonster made the monster, nil for vanilla; a later mod's selectmonster doesn't change it. Read-only.
---| "monsterLastIndex"      # integer. Read-only.
---| "monsterSprite"         # index 0 to monsterLastIndex, integer: sprite number for this monster (standing at n, attack at n + 1; 0 to 4018 vanilla, 4020+ handed out to mods at each launch, so look up a mod's sprite via coe5.get("monsterSprite", coe5.findMonster("Name")) rather than hardcoding). Writable, 0 to 32699 (must have both images); takes effect at once and is saved. Used by coe5.ui.nameBox and drawMonsterSprite.
---| "itemName"              # index 0 to itemLastIndex, string. Writable, cut to 47 bytes.
---| "itemLastIndex"         # integer. Read-only.
---| "className"             # index 0 to classLastIndex, string; 0 is "no class". Writable, cut to 63 bytes.
---| "classLeaderMonsterName"           # index 0 to classLastIndex, string: setmaincom, the monster to use for the class leader when placing a player. Writable, cut to 47 bytes. Changes the class picture and naming too. Leaves the starting army alone. A missing monster stops setup if anyone plays that class. For Warlock and Kobold King the home's gems still choose the monster, so only the picture and naming change.
---| "classLastIndex"        # integer. Read-only.
---| "terrainName"           # index 0 to terrainLastIndex, string. Writable, cut to 47 bytes.
---| "fortPartWord"          # index 0 to 31, a fort part bit, string: the terrain word that sets it ("irongate" for 11, the bit of 2048), from the game's terrain reader; nil for a bit none sets. Read-only.
---| "monster"               # index: a monster 0-6999 (mods up to 6998), then a word of a .c5m monster block, the parser's spelling: a field (hp, str, armor, mor, rank, mr) is an integer, a flag or move word (undead, flying, wateronly) a boolean, an ability word ("aihold", "mastery") its value, 0 for none. An unknown word is an error. coe5.set writes any mod's monster or the game's: a field within its width, a flag word true or false, an ability word as its .c5m line sets it (refused, reason=no_room, when the list is full); an offset ability (lookslike, growoffs, spawnoffs, landshape, watershape, the plane shape words) only to an offset that lands on a monster in the table, landshape and watershape within -100 to 100, else reason=out_of_range; so mastery, up to the last monster, and above 0 firstshape, split and shrinkhp (the next monster) not on the last monster, secondshape and growhp (the one before) not on the first.
---| "weapon"                # index: a weapon (weaponDmgType's), then a word of a .c5m weapon block: a field (dmg, dmgtype, aoe, range, init, trgrank, nextdmg, nextalwayswep, look, sound, flymode, flylook, flysound, sndvol, reloadsnd) an integer, a special word (drain, sweep, ...) a boolean. nextalwayswep holds the chained weapon as the game keeps it: the weapon's number for nextwep, its negative for nextalwayswep, -1 for none. coe5.set writes any mod's weapon or the game's, as a monster's; nextalwayswep within the weapons, look up to 299 or a mod's look, aoe -1000 (1000 strikes) and up; flymode and flylook only as a pair the flight can draw (flymode 1 a fly sprite with an image, such as 0-35; flymode 2 and up a flylook up to 299; a mod's look with any of them), a write of either that breaks the pair refused, reason=bad_flylook. look and flylook also take a visual effect's name, a mod's (newvfx) or the game's (coe5.vfxName), refused unknown_vfx when neither has it.
---| "item"                  # index: an item 0-999, then a word of a .c5m magic item block: a field (type, rarity, itemwep) an integer, a flag or move word a boolean, an ability word (armor, protection, hp, and the monster ability words) its value. coe5.set writes it as a monster's; type 0-8, itemwep -1 to the last weapon, an offset ability (lookslike, growoffs, spawnoffs, a plane shape word) at most the last monster's number up or down, landshape and watershape within -100 to 100, or the value it holds (out_of_range). Keep it inside the table for every monster that may wear the item.
---| "class"                 # index: a class 0-249, then a word of a .c5m class block: hometerr an integer, an ability word (startplane, aiclass, stdtroops, goldbonus, likesnorth, ...) its value, 0 for none. coe5.set writes it as a monster's; hometerr -1500 to 1999.
---| "terrain"               # index: a terrain 0-999, then a word of a .c5m terrain block: a field (gold, iron, trade, herbs, fungus, weed, sacr, dead, hands, pop, lifeforce, gems, apcost, batmap) an integer, a flag or fort word (citadel, cave, walls, irongate) a boolean, ritrebate, bonusrelics, destroyto, mistrare their values. coe5.set writes it as a monster's; visible is the game's word that takes invisible off, so visible true is invisible false, and either is refused, reason=bad_sprite, for a terrain with no image (a mod's terrain with no spr).
---| "ritual"                # index: a ritual (as ritualName), then a word of a .c5m ritual block: level and terr integers, a flag word (free, nostart, rarestart, ...) a boolean, an effect word ("maxcast", "nomonreq") its value, 0 for none. coe5.set writes it as a monster's; terr up to 1999; an effect word sets the ritual's first effect of it, else adds one.
---| "terrainLastIndex"      # integer. Read-only.
---| "terrainIncome"         # index: a terrain (as terrainName), then a resource 0-13, integer: the terrain's income of the resource per month, as its .c5m gives it (gold, iron, trade, herbs, fungus, weed, sacr, hands), before seasons, class bonuses and enchantments; nil for Gems (7-10, a square's squareGems), Relics and Lifeforce, which no terrain field gives. Writable, for a resource with a field (any other is refused, reason=no_field).
---| "ritualName"            # index 0 to ritualLastIndex, string. Writable, cut to 47 bytes.
---| "ritualLastIndex"       # integer. Read-only.
---| "resourceName"          # index 0-13, string: Gold, Iron, ... Lifeforce. Writable, as aiLevelName.
---| "incomeName"            # index 0-18, string: the game's income names, "Gold Income" ... "Lifeforce Income", then the cost types past 13: "Humanoid Corpses", "Gem Income", "Expendable Units Income", "Corpses", "Goblin Income". Writable, as aiLevelName.
---| "classRecruitName"      # index: a class (0 to classLastIndex), then an offer 0-159, string: the monster name of the class's recruitment offer (addunitrec, addmercrec, addcomrec); nil at and past the list's end. Writable, cut to 47 bytes; a write at the list's end adds an offer.
---| "classRecruitUnitCount"     # index: a class, then an offer 0-159, integer: units per offer, -1 for a commander (addcomrec); nil at and past the list's end. Writable.
---| "classStartArmy"        # index: a class, then a line 0-15, string: a start army line, "6 Spearman" (addstartunits) or "High Lord" for a commander (addstartcom); nil at and past the last line. Writable, cut to 63 bytes; a write at the list's end adds a line.
---| "classStandardTroops"   # index: a class, boolean: the class has stdtroops, so it also recruits Spearman, Swordsman, Archer, Crossbowman, Heavy Infantry, and Catapult. The game holds those six names in its code, not in a table, so a script lists them itself. Writable.
---| "classAbility"          # index: a class, then an ability id (coe5.classAbility), integer: the class's value of it, through the game's lookup (the first match), 0 when the class has none. The game's random class roll reads aiClass, randomSkip, aiLevelMin, and aiLevelMax. Writable: the class's value, added when it has none (refused, reason=no_room, when its 16 are taken).
---| "messageBoxText"        # string: the game's message box's text, as it shows it. Nil outside a wrap of MESSAGE_BOX_WAIT. Writable in that wrap, cut to 10000 bytes. Windows only for now.
---| "mapPointerX"          # integer: the map square under the pointer in this map frame, -1 when none (it is a square of the world, planes side by side). Nil outside a wrap of MAP_SCREEN_WAIT; read it after next. Writable, -1 to 999, in that wrap.
---| "mapPointerY"           # integer: that square's y, -1 when none. Nil outside a wrap of MAP_SCREEN_WAIT. Writable, -1 to 159, in that wrap.
---| "uiPointerX"            # number: the pointer's x in UI units, from the left, the space coe5.ui.drawText and drawRect take (the UI is 914 wide at 1152x756 and wider in a wider window: coe5.mapView's screenW). Updated each frame of any screen. Writable, 0 to screenW; the game sets it again each frame.
---| "uiPointerY"            # number: the pointer's y in UI units, up from the bottom, as uiPointerX. With mouseButtons in a MAP_SCREEN_WAIT wrap, after next, a script takes a click on what it drew: test the pointer against its text's rectangle, set mouseButtons to 0 while the button is down, and return 0 for next's id (a click over the game's buttons gives their id). Writable, 0 to screenH; the game sets it again each frame.
---| "uiWheel"               # integer: mouse wheel running count in a preview world (nil outside one): scrolling up raises it, down lowers it (at most 5 per event). Writable: writing n adds n steps for the next frame (positive up), rather than setting the count.
---| "mouseButtons"          # integer: this frame's mouse buttons, 1 left, 2 right, 4 middle, added; the first frame of a press, then each frame it is held. In a wrap of MAP_SCREEN_WAIT, after next, set it to 0 to keep the map from acting on the click (a left click moves the selected commander), and keep setting it to 0 while the button stays down. 0 to 7.
---| "keyHeld"               # index: a key, as coe5.key names it or a character's byte (1-399, no ctrl or alt), boolean: the key is held down now. The key itself, so a key rebindKey moved reads as the key the player presses. Every key reads false again when the game window gains or loses focus, as the game clears its key state then. Writable: true holds the key down and false lets go of it, for the game and for key actions, as a press does, until the key's next press or release on the keyboard or the next focus change.
---| "windowMode"            # integer: the window's mode now: 0 a window, 1 fullscreen, 2 a borderless fullscreen window. Writable; it records the window and doesn't change it.
---| "fullscreen"            # integer: the Preferences' Fullscreen, 0 a window, 1 fullscreen, 2 borderless; the game saves it and uses it at the next start (windowMode is the window now). Writable, 0 to 2.
---| "battleGrid"            # integer: the battle's grid, 1 shown, as its Hide/show grid (key g) sets it. Writable, 0 or 1.
---| "frameMs"               # integer: the milliseconds the last frame took, what the map's sway and zoom glide advance by. Writable; the game sets it every frame.
---| "frameCount"            # integer: the frames the game's screens have drawn since it started. Writable.
---| "mapEditorOpen"         # boolean: the map editor is open. Writable; it doesn't open or close the editor.
---| "squareSeen"            # index: a slot, then x 0-999, then y 0-159, integer: 0 unseen, 1 darkened (terrain remembered, army hidden), 2 in view, 3 scried. Clicks work above 1. Writable. At the player's turn start the game takes the team's highest value, lowers 2 and 3 to 1, then restores current sight. A written 0 or 1 can rise again as soon as the team sees the square.
---| "squareArmySize"            # index: x 0-999, then y 0-159, integer: headcount of living non-terrain units on the square (commanders and all players count 1 each, regardless of size or strength; 0 none, -1 contested by players at war). Writable, though it changes no units and is overwritten at the next army recount.
---| "squareArmyOwner"       # index: x 0-999, then y 0-159, integer: the player whose army stands on the square (the one with the most units), -1 for none or a square outside the world. Writable, -1 to the last player slot (31, or 47 with a mod's factions); the game counts it again at the square's next change.
---| "squareOwner"           # index: x 0-999, then y 0-159, integer: the player who owns the square, -1 for none. Writable, -1 to 31, or 47 once a mod adds factions. coe5.setSquareOwner writes it as the game's conquest does.
---| "squareTerrain"         # index: x 0-999, then y 0-159, integer: the square's terrain type (terrainName takes it). Writable only while the world is built (see squareName): 0 to the last terrain, through the game's terrain change, which also sets the square's gems, its owner's bookkeeping and its ground (set squareGround after it).
---| "squarePortal"          # index: x 0-999, then y 0-159, integer: the square's portal number, 0 for none. Above 0 it is an entrance, and coe5.portalExits lists where it leads; below 0 only an exit. Squares with the same number (either sign) link, on any plane, as a map file's portal x y n makes them. Writable only while the world is built (see squareName): -32768 to 32767.
---| "squareGround"          # index: x 0-999, then y 0-159, integer: the square's ground, what a map file's groundrow writes; the game sets it from the terrain and the plane. Writable only while the world is built (see squareName): 0 to 28. The ground is the texture the map draws under the terrain: 0 grass, 1 shade land, 2 jungle, 3 savanna, 4 sand, 5 swamp, 6 coast, 7 waste, 8 ash, 9 ash waste, 10 snow, 11 water, 12 deep water, 13 river, 14 frozen, 15 cave, 16 moist cave, 17 lava, 18 stone, 19 thunder, 20 and 21 cloud, 22 flames, 23 void, 24 black sea, 25 sky, 26 ford, 27 nothing, 28 field. Each month the game turns grass, savanna and swamp into snow on a cold square and back on a warm one.
---| "squareTemperature"     # index: x 0-999, then y 0-159, integer: the square's temperature, what a map file's temprow writes; below 1 is cold (snow ground and the game's cold rules), above 49 hot; at 25 or less, the game's temperature step and a plane's map file also give the square the cold flag, which draws conifers in its forest. Writable only while the world is built (see squareName): -32768 to 32767.
---| "squareName"            # index: x 0-999, then y 0-159, string: the square's name, what a map file's squarename writes, up to 31 characters (a longer one is cut, as squarename cuts it). Only squareName, squareTerrain, squarePortal, squareGround and squareTemperature require world generation for writes. Write them inside a wrap of PLAY_GAME_NEW_WORLD (the whole world), or a plane's generator (only that plane's squares). Elsewhere coe5.set is refused (not_world_building, or outside_plane for a square outside the area being built), as is a value the game never stores there (out_of_range).
---| "squarePlane"           # index: x 0-999, then y 0-159, integer: the plane the square lies on (0 to planeLastIndex, including mod planes from 11), -1 for none, as the game finds it. Read-only.
---| "commanderLastIndex"    # integer: the last commander record in use or once used; a loop runs 0 to it. Writable, -1 to 9989.
---| "selectedCommander"     # integer: the commander selected on the map, whose orders the commander panel shows; -1 for none. Writable, -1 to 9989.
---| "commanderUnit"         # index 0-9989, integer: the commander's unit (unitOwner, unitHp, unitMonster take it), below 0 for an empty record. Writable, -1 to 98999.
---| "commanderRitual"       # index: a commander 0-9989, then 0-95, integer: a ritual the commander knows (ritualName, ritualSummons take it); nil at and past the first slot below 1, the list's end. Writable, 0 to the last ritual slot. Writing the list's first free place adds a ritual and ends the list after it.
---| "commanderCostOnHand" # index: a commander 0-9989, then a cost type 0-18 (as ritualCostType), integer: what the owner of the commander's unit has of it where the unit stands, as the game counts it when a ritual is cast: 0-13 the stock, 14 humanoid corpses on the square, 15 gems, 16 the player's expendable units there, 17 all corpses there, 18 the player's goblins there; a cost is paid when this is at least its amount. Nil for a commander with no unit or a unit no player owns. Read-only; wrap RESOURCE_AVAILABLE to change what the game's screens show (a ritual's cost check stays vanilla).
---| "commanderAiTargetX"    # index 0-9989, integer: x of the square an AI commander's move heads for, coe5.aiMove.noSquare for none. Writable, -1 to 999. To redirect a moving commander, write both coordinates in AI_GATHER_TROOPS or AI_MOVE_BATTLE_STRENGTH and set commanderAiMoveKind to coe5.aiMove.target or coe5.aiMove.explore. Both sites require a target the commander hasn't reached. For an idle commander return score, x, y from a planning site such as AI_RALLY. The next planning pass clears .target. For a wanderer write both before MOVE_WANDERING_MONSTERS' next to bypass WANDERER_PICK_TARGET.
---| "commanderAiTargetY"    # index 0-9989, integer: y of the square an AI commander's move heads for. Writable, -1 to 159. To redirect a moving commander, write both coordinates in AI_GATHER_TROOPS or AI_MOVE_BATTLE_STRENGTH and set commanderAiMoveKind to coe5.aiMove.target or coe5.aiMove.explore. Both sites require a target the commander hasn't reached. For an idle commander return score, x, y from a planning site such as AI_RALLY. The next planning pass clears .target. For a wanderer write both before MOVE_WANDERING_MONSTERS' next to bypass WANDERER_PICK_TARGET.
---| "commanderAiMoveKind"   # index 0-9989, integer: coe5.aiMove.none stops movement. Both .target and .explore follow commanderAiTargetX and commanderAiTargetY until arrival, no route or no action points. Writable. Read before each step. AI_GATHER_TROOPS and AI_MOVE_BATTLE_STRENGTH run only for a commander still heading to a target. To start an idle commander return score, x, y during planning (AI_RALLY through AI_FAR_EXPLORE). Planning clears .target. If no earlier plan takes over, AI_EXPLORE scores an unseen, reachable .explore target at 40 minus route cost. A score above 20 (cost below 20) keeps it immediately. Otherwise a nearby unseen square can beat it with a score up to 44.
---| "commanderAiMoves"      # index 0-9989, integer: the moves an AI commander made this turn; its move loop stops at 4 and clears them for the next turn. Writable.
---| "commanderAiFromX"      # index 0-9989, integer: x of the square an AI commander stood on before its last step. Writable. The AI sets it before each step. Only the save reads it, so writing it doesn't change movement.
---| "commanderAiFromY"      # index 0-9989, integer: that square's y. Writable. The AI sets it before each step. Only the save reads it, so writing it doesn't change movement.
---| "commanderAiLastTargetX" # index 0-9989, integer: x of the target an AI commander's move loop ended on this turn. Writable. A record only: nothing in the game's AI reads it, and the next move loop overwrites it. commanderAiTargetX is the target the AI's moves head for.
---| "commanderAiLastTargetY" # index 0-9989, integer: that target's y. Writable. A record only, as commanderAiLastTargetX.
---| "commanderRitualPlan"   # index 0-9989, integer: the ritual an AI commander plans to cast (ritualName takes it), as the game's AI keeps it from turn to turn until it casts or scraps it; 0 for none, -1 a spawnbooster (a commander the AI keeps on its square to raise a spawn, which never moves). coe5.aiScrapRitualPlan drops a plan. Writable, -32768 to the last ritual slot.
---| "commanderDone"         # index 0-9989, boolean: true once the player gave the commander the map's "Commander is done for this turn" (Space; the game also marks the other commanders of its group), which the map's next-commander key then skips and End Turn's "commanders have AP left" warning leaves out; no action points spent. The game clears it at its player's next turn start, for a new commander, and on load (saves don't hold it). Writable.
---| "playerLeader"            # per slot, integer: the player's leader, a commander (commanderUnit takes it), -1 once the leader is dead. Writable, -1 to 9989.
---| "unitLastIndex"         # integer: the last unit record; a loop runs 0 to it. Writable, -1 to 98999.
---| "unitOwner"             # index 0-98999, integer: the unit's player (slot). Writable, -1 to 31, or 47 once a mod adds factions. As with changeowner, a commander goes with its unit, but followers keep their owners. Links between players last until the next follower check or coe5.releaseInvalidFollowers(commander). playerLeader, square ownership and sight stay unchanged. squareArmyOwner and squareArmySize update at the next change on the square. Enemies fight at the next DO_ALL_FIGHTS.
---| "unitHp"                # index 0-98999, integer: the unit's hit points; 0 or below is a dead unit or an empty record. Writable. A write runs no death handling; coe5.killUnit does.
---| "unitMonster"           # index 0-98999, integer: the unit's monster (monsterName takes it), below 0 for an empty record. Writable, -1 to the last monster slot; refused when a temporary ability of the unit would then point past it (unitAbility). Keeps current Hit Points, spells, items, afflictions, temporary abilities, experience and the commander's rituals. Items that no longer fit stay until the next item check. Use coe5.promoteUnit for full Hit Points, start spells and removal of items that don't fit.
---| "unitCommander"         # index 0-98999, integer: the commander the unit follows (commanderUnit takes it), -1 for none: a commander's unit too, unless it follows another. commanderBattleStrength adds the commander's unit and every unit following it. The AI's troop pick-up and its pick-up of lone commanders set it. Writable, -1 to 9989.
---| "unitStationary"        # index 0-98999, boolean: true when the unit never moves on the world map ("Cannot move on world map", the monster word stationary or an item's or ability's), as the game's AI checks it before it plans a commander's move; false for an empty record. Read-only; wrap UNIT_MOVE_FLAGS to change what the game uses.
---| "ritualSummons"         # index 0 to ritualLastIndex, boolean: the ritual has the summoning effect: it makes one of its ritualString results, at random. Writable: true adds the summoning effect, false takes it out.
---| "ritualString"          # index: a ritual, then 0-57, string: one addstring line (nil at first empty line). Summoning syntax: "Name", "3*Name", "1d6*Name", "c*Name" (commander), joined by " & "; "(N)" prefix restricts to terrain or negative group N. Special prefixes: "(-)Name", "(+)Name", "(&)Name" (monster checks), "|Item" (ritequipall), "(!)Name" (transform units on square). Writable, cut to 255 bytes (unchecked; verify names with coe5.findMonster), counts from next cast.
---| "ritualSchool"          # index 0 to ritualLastIndex, integer: the ritual's school (ritpow). Writable. The number is 500 plus the school's number in the manual's Ritual Schools table: necro, 1 there, is 501.
---| "ritualLevel"           # index 0 to ritualLastIndex, integer: its level, the ritual screen's "Level" group. Writable.
---| "ritualCostType"        # index: a ritual, then 0-3, integer: cost type (0 to 13 resources as resourceName, 14 humanoid corpses, 15 any gems, 16 expendable units, 17 all corpses, 18 goblins; nil past last). Writable up to 50, though 19 to 50 have no meaning and are never charged. Set ritualCost with it.
---| "ritualCost"            # index: a ritual, then 0-3, integer: that cost's base amount, before the caster's discounts (RITUAL_SCREEN_ROW's costs are the charged ones); nil where ritualCostType is. Writable.
---| "ritualTerrain"         # index 0 to ritualLastIndex, integer: terrain required at the caster's square: 0 to 1999 a terrain (matched by name), -1 none, -2 to -120 standard terrain groups (listed in Game words and numbers; e.g. -93 ports), -1000 to -1499 mod groups, -1987654321 and below a ritual with orterr or andterr lines, which coe5.terrainMatch takes (other negative numbers match nothing). Writable, -1500 to 1999, which replaces those lines too; counts from next check and is saved.
---| "ritualEffect"          # index: a ritual, then 0-19, integer: an effect id (effectName gives its mod command); nil at and past the first id below 1, the list's end. Writable, up to 1501; a write at the list's end adds an effect.
---| "ritualEffectValue"     # index: a ritual, then 0-19, integer: that effect's value; nil where ritualEffect is. Writable.
---| "ritualFlags"           # index 0 to ritualLastIndex, integer: the ritual's 64 flag bits. Writable. Game words and numbers lists the bits; coe5.get("ritual", ritual, "nostart") reads one by its word.
---| "ritualTerrainName"     # index 0 to ritualLastIndex, string: the game's name for ritualTerrain, a group's included ("forest or jungle"). Read-only: write the code, ritualTerrain.
---| "ritualTerrainAt"       # index: a ritual, then x 0-999, then y 0-159, boolean: the square counts for the ritual's terrain, as the ritual screen checks it (true when it needs none); nil for a terrain code the game can't check. Read-only: wrap RITUAL_LOCATION_CHECK to change whether the ritual can be cast there.
---| "ritualEffectMet"       # index: a ritual, then an effect 0-19 (as ritualEffect), then a commander 0-9989, boolean: the effect's rule holds for the commander where it stands, as the game's checks decide it: nearby1req to nearby99req and nonearby1req to nonearby99req (the terrain within 1, 3, 5, 7 squares or on the plane, or none there); the unit rules minmonreq, monworldreq, monplayerreq, nomonreq, fewmonreq, nomonhomereq, nomonworldreq, nomonplayerreq, nomonelysiumreq, nomonmasteryreq (the ritual's "(&)", "(-)", "(+)", "(|)" strings, counted in order); promotion (an owned unit here, the caster too, named by the first line of one of the ritual's string pairs; a lone "(-)" line is skipped); levelreq, resrestrict, resreq, benrestrict, fxreq, nofxherereq, enchherereq, fortreq, nofortreq, hasportalreq, noportalreq, noplanereq, seasonreq, eventvarreq, noeventvarreq, homereq, homecitreq. An effect repeated after the first of its word is true (the game reads only the first). Nil for any other effect, or a commander with no unit, no owner, or (for the terrain rules) no square on the map. Read-only: wrap RITUAL_CAN_CAST or RITUAL_LOCATION_CHECK to change the check's answer.
---| "ritualEffectTerrainName" # index: a ritual, then an effect 0-19, string: the game's name for a nearby or nonearby effect's terrain, a group's included ("forest or jungle"); nil for any other effect. Read-only.
---| "effectName"            # index 0-1501, string: the mod command of a ritual effect id (ritualEffect), "maxcast" for 1057; nil for an id no mod command sets. Read-only.
---| "playerRitualCasts"       # per slot, then a ritual, integer: how many times that player has cast the ritual (what maxcast counts). Writable, 0 to 32000.
---| "ritualCasterMaxCast"      # index 0 to ritualLastIndex, integer: the ritual's castermaxcast, how many times each commander can cast it; 0 for no limit. Writable, 0-32000.
---| "unitRitualCasts"       # index: a unit, then a ritual, integer: how many times the commander whose unit it is has cast the ritual (what castermaxcast counts; only rituals with a castermaxcast are counted). Writable, 0 to 32000; 0 clears it.
---| "unitX"                 # index 0-98999, integer: the unit's square's x (ritualTerrainAt takes it). Writable, -1 to 999. A write moves no army record; coe5.teleportCommander and coe5.teleportUnit move a unit whole.
---| "unitY"                 # index 0-98999, integer: the unit's square's y. Writable, -1 to 159. See unitX for moving a unit whole.
---| "unitBattleX"           # index 0-98999, integer: the battle cell of the unit's bottom-left corner (its token's lowest x and y), on an open test field or from BATTLE_ROUND at battleRound -15 until the fight ends. In both battles and replays, setup including BATTLE_START_EFFECTS is too early. Off the field reads nil and writes fail (not_on_field). Writable, 0 to the field's width less 1: moves the unit's token there as the game's fight does, pushing aside any units under it (16 at most).
---| "unitBattleY"           # index 0-98999, integer: y of the unit's battle cell. Writable, 0 to 19, pushing up to 16 units aside as for unitBattleX. Available on an open test field or from BATTLE_ROUND at battleRound -15 to the end of the fight, including replays. Otherwise nil and writes fail (not_on_field).
---| "unitApLeft"            # index 0-98999, integer: the unit's action points left this turn, as the game reckons them (3, 4 for fast, 2 for slow, less those used; 0 for an empty record). The ritual screen casts while it is above 0. Writable: sets the points used so this many are left (unitApUsed).
---| "unitApUsed"            # index 0-98999, integer: the unit's action points used this turn, the number unitApLeft subtracts; moving and the game's other actions add to it. Set it to 0 to give the unit every action point back.
---| "unitAbility"           # index: a unit, then an ability 0-1501 or its mod command ("aihold"; an unknown mod command is an error), integer: the unit's total of that ability, its monster's, items', and temporary ones, as the game adds them. A ritual's ritualSchool is the ability that gives the caster's mastery level in its school. Writable for a living unit: coe5.set("unitAbility", unit, "mr", 12) stores a temporary value of the ability on the unit (one of its 4, unitTempAbilityId) so that this total reads 12, and takes the unit's temporary value off when its total is 12 already. Refused when the unit's monster or an item gives more (below_own; so is any value below 0 for an ability the unit has none of: the game counts a temporary value only when it is the larger) or its 4 temporary places hold other abilities (no_room), or (out_of_range) for an ability that points at another monster (lookslike, growoffs, spawnoffs, firstshape, secondshape, split, landshape, watershape, a plane shape word) when it lands outside the monster table, counted from the unit's monster now. The value stays when the unit changes monster and is followed again from there. Where the game adds an ability up instead of taking the largest, it adds the stored value to the monster's and the items'. Once any script is loaded, a temporary affres that brings the monster's to 100 or more also stops Cursed and Blind, as the monster's affres 100 does; an item's affres does not, as in the game.
---| "tooltipLineHeight"     # number: the hover box's line height in UI units (14). The box's bottom sits at 16 less 2 a line, so a text past about 8 lines starts below the screen. Writable.
---| "planeName"             # index 0-18, string: a plane of this world ("Elysium"), by the number a ritual's planereq names (squarePlane gives it); mods' planes from 11 (coe5.addPlane); nil past planeLastIndex. Writable, up to 31 characters.
---| "planeX"                  # index 0-18, integer: plane's leftmost world x (see plane rectangle above; nil past planeLastIndex). Writable, 0 to 1000 - planeWidth; moves only the rectangle, no squares or units.
---| "planeY"                  # index 0-18, integer: plane's top world y (0 for vanilla planes; see plane rectangle above; nil past planeLastIndex). Writable, 0 to 160 - planeHeight; moves only the rectangle.
---| "planeWidth"              # index 0-18, integer: plane's width in squares (see plane rectangle above; nil past planeLastIndex). Writable, 0 to 1000 - planeX; moves only the rectangle.
---| "planeHeight"             # index 0-18, integer: plane's height in squares (see plane rectangle above; nil past planeLastIndex). Writable, 0 to 160 - planeY; moves only the rectangle.
---| "planeFlags"              # index 0-18, integer: only bit 0 (value 1) is used: plane revealed for Reveal Map at Game Over (set by the monthly check; Elysium always counts; nil past planeLastIndex). Writable (saved): 1 opens it on the Game Over map, 0 hides it until the next monthly check; affects nothing during play.
---| "infernoActive"           # boolean: the Inferno's wanderers on its plane may move; they wait while it is false. Writable.
---| "celestialActive"         # boolean: the Celestial Plane's wanderers on its plane may move; they wait while it is false. Writable.
---| "primalPortalsOpen"       # boolean: a portal to the Primal Plane stands open, so its gods may move. Writable.
---| "infernoCenterX"          # integer: x of the Inferno's centre. Writable after CREATE_INFERNO_PLANE's next to place the Citadel of Abaddon at these coordinates, even on another plane. Off the map leaves it out. A write during play moves nothing.
---| "infernoCenterY"          # integer: y of the Inferno's centre. Writable after CREATE_INFERNO_PLANE's next to place the Citadel of Abaddon at these coordinates, even on another plane. Off the map leaves it out. A write during play moves nothing.
---| "mapFilePlane"            # integer: number from the last plane line read in the map file (0 to 9; 0 before any plane line; see Map file values above). Differs from mapPlaneIndex when LOAD_MAP_PLANE reads one plane from a multi-plane file (mapFilePlane ends at the file's last plane line, mapPlaneIndex is the loaded plane). Writable, 0 to 9.
---| "battleUnderground"       # boolean: the battle is on Agartha or the Inferno, where some spells are refused. Writable. Set by BATTLE_BUILD_FIELD: until it has run, the last battle's.
---| "battleSpoilsGold"        # integer: the gold the battle's dead have dropped so far, by their goldcarrier. Writable. Set by BATTLE_BUILD_FIELD: until it has run, the last battle's.
---| "battleSpoilsIron"        # integer: the iron the battle's dead have dropped so far, by their ironcarrier. Writable. Set by BATTLE_BUILD_FIELD: until it has run, the last battle's.
---| "genNorthPercent"          # integer: the north part world generation goes by: northPart, or 25 for the default. Writable, 0 to 100. The society presets write it at each try at a random world, so a write counts in a GEN_RANDOM_MAP wrap.
---| "genSouthPercent"          # integer: the south part world generation goes by: southPart, or 35 for the default. Writable, 0 to 100. The society presets write it at each try at a random world, so a write counts in a GEN_RANDOM_MAP wrap.
---| "genRuinTempleShare"      # integer: share per mille of non-hot Elysium genAncientRuinChance hits that become an Ancient Temple (rest Old Castle Ruin). Writable (see gen... above).
---| "genDeadForestChance"     # integer: chance per mille for each Forest square to become a Dead Forest. Writable (see gen... above).
---| "genAncientForestRate"    # integer: places (rate x width x height + 7500) / 15000 + 1 Ancient Forests (rate 0 still places 1). Writable (see gen... above).
---| "genSwampChance"          # integer: chance per Forest square out of 1250 (out of 750 on cold squares, where 60% are Iron Bogs) to start a 1 to 3 square swamp. Writable (see gen... above).
---| "genOldBattlefieldShare"     # integer: share per mille of Elysium genBattlefieldChance hits that become an Old Battlefield (rest Gallows or graveyards; Sky doesn't use it). Writable (see gen... above).
---| "genCastleChance"         # integer: chance per mille for open Elysium land (that didn't become a tower) to become a Castle. Writable (see gen... above).
---| "genFordPercent"           # integer: percent of Elysium river crossings that are Fords (rest Bridges or Tower Bridges). Writable (see gen... above; also counts in GEN_RIVER_CROSSINGS before next).
---| "genSkyFeatureChance"     # integer: chance per mille per try (up to 4 each by area) to place Rainbows and Beanstalks on Elysium's land (the ways up to the Sky). Writable (see gen... above).
---| "genRareChance"           # integer: chance per mille per try to place rare sites, Coral Towers, Maelstroms and (at twice this) Strange Portals on Elysium. Writable (see gen... above).
---| "genMineChance"           # integer: chance per mille for Mountains squares (on Elysium and Celestial) to become a mine. Writable (see gen... above).
---| "droughtMonths"           # integer: the months of drought left on Elysium, 0 for none. Writable.
---| "eventState"              # integer: where the mod pass stands in an event: 1 inside a playerevent, 2 inside a squareevent, -2 after endevent, -1 after a failed line, 0 outside any. Writable. A script inside an event stops the rest of it by writing -1: below 1, every later line of the event returns at once.
---| "eventFile"               # string: file of the event currently running ("" outside events). Writable, up to 2499 characters: changes only the filename printed in mod error messages, runs no file, and is cleared when events finish.
---| "startingSoleHumanPlayer"               # integer: the game's one human slot, -1 for a game set up with none or several. Writable, -1 to 31, or 47 once a mod adds factions. Set near the end of PLAY_GAME_NEW_WORLD's next, overwriting earlier writes. Later writes are saved. Shown battles use this player's map view. Below 0, human turns open with the hotseat hand-off and the Fight box waits with no player's view.
---| "routeMaxSkies"           # integer: longest unbroken run of Sky or Dispersing Clouds a route allows before retrying with sea and Sky refused (0 no limit; ignored by flying or floating armies; see route... above). The AI and wanderers reset it to 3 (or 2) before each commander and 0 after, so write in AI_MOVE_BATTLE_STRENGTH (or COMMANDER_BATTLE_STRENGTH) each run.
---| "routeLength"              # integer: how many squares the game's last route filled, at most 256. Writable, 0 to 256.
---| "battleSpeedSetting"      # integer: the Preferences' battle speed. Writable. 3 Normal, 4 Fast, 5 Faster; a lower number is slower and a higher one faster than Preferences offers.
---| "routeX"                   # index 0-255, integer: the x of a square of the game's last route, from the far end back; routeLength says how many hold one. Writable, 0 to 999.
---| "routeY"                   # index 0-255, integer: its y. Writable, 0 to 159.
---| "commanderRepeatPercent"  # index 0-9989, integer: the power percent a commander's repeat ritual is paid and cast at. Writable. It is the Sacrifice Level the ritual screen's slider set when the player ticked Repeat ritual: 100 is a normal cast, and 0 means no repeat.
---| "gameWinner"              # integer: winning player slot, -1 while none (writable, -1 to 31, or up to 47 once an enabled mod adds factions). REMOVE_DEAD_PLAYERS overwrites it on every check (after moves, battles, month's update, conquests), so write a winner (or -1 to block a win) after REMOVE_DEAD_PLAYERS's next on every run; ends the game at turn end (or next month start with battleReports on).
---| "evilTimesMonths"         # integer: months of Evil Times left (world event bringing bandits, brigand lairs, pirate havens and double Hands of Glory income; 0 for none, saved). Writable: above 0 starts or extends it silently (end message still shows); 0 ends it silently.
---| "tithePool"               # integer: the gold in the Tithe of El's pool. Writable. It is counted in gold and paid out once a year.
---| "nextSpawnBonus"              # integer: percentage points for the next spawn, then cleared to 0 (100 doubles it with Wilder off). Writable before next in MOVE_INFERNO_PLAYER, MOVE_HADES_PLAYER or ELEMENTAL_ANOMALY_SPAWN for the first group. Any earlier spawn can take it, even a guild's in PLAYER_TURN_START. Most monthly sites overwrite it immediately before spawning. Use a unit with sitepopboost for those.
---| "rulershipPlayer"           # integer: scratch slot set to the owner of a unit found by whichever unit-count check ran last (-1 if none); used only by end-of-game text for Inferno, Hades or Horror contests (not who is winning; use gameWinner). Writable, though overwritten constantly.
---| "messageLastIndex"        # integer: the last message in the game's list, -1 when empty. Writable, -1 to 999. The list holds the messages each player reads on the Messages screen, 1000 at most.
---| "autosaveOn"              # integer: nonzero while autosave is on. Writable.
---| "endTurnWarning"          # integer: Preferences' End turn warning checkbox: 0 off, 1 on (nonzero asks when commanders have action points left). Writable: counts from the next End Turn and saves to player preferences, so restore it after temporary changes.
---| "nextCommanderMode"       # integer: the Preferences' Next Commander Selection. Writable. 0 Manual, 1 Select first commander automatically, 2 Always select next commander when out of AP.
---| "graphicsDetail"          # integer: Preferences' Graphics Quality (9 Low a quarter of decorations, 10 Medium half, 11 High half of groups of 16+, 12 Highest all, 13 Ultra all). Writable (9 to 13): counts from the next frame and saves to player preferences.
---| "selectedCommanderGroup"  # integer: selected commander's order group, -1 for no selection, -2 for Sentry. Each new commander draws a number from 0 to 999999. Commanders selected together share one. Writable. Save a number while its group is selected and write it back for the next move, arrow key, Enter Gateway or Fly order. An unknown number moves nobody. The panel stays unchanged and the next selection replaces the number.
---| "routeMaxEnemyBattleStrengthIndependent"         # integer: battle strength limit when the army blocking the way belongs to an independent faction or the square is unowned. Every route sets all three limits. This one is the moving army's battle strength * 100 / aiAttackOddsIndependent minus aiAttackMargin. Writable in COMMANDER_MOVE_FLAGS at route start or SQUARE_MOVE_COST for later squares. The destination is already checked. To raise its limit, return more from AI_MOVE_BATTLE_STRENGTH or lower aiAttackOddsIndependent.
---| "routeMaxEnemyBattleStrengthAi"            # integer: battle strength limit when an AI player owns the army blocking the way. Every route sets all three limits. This one is the moving army's battle strength * 100 / aiAttackOddsAi minus aiAttackMargin. Writable in COMMANDER_MOVE_FLAGS at route start or SQUARE_MOVE_COST for later squares. The destination is already checked. To raise its limit, return more from AI_MOVE_BATTLE_STRENGTH or lower aiAttackOddsAi.
---| "routeMaxEnemyBattleStrengthHuman"         # integer: battle strength limit when a human player owns the army blocking the way. Every route sets all three limits. This one is the moving army's battle strength * 100 / aiAttackOddsHuman minus aiAttackMargin. Writable in COMMANDER_MOVE_FLAGS at route start or SQUARE_MOVE_COST for later squares. The destination is already checked. To raise its limit, return more from AI_MOVE_BATTLE_STRENGTH or lower aiAttackOddsHuman.
---| "routeExemptX"            # integer: x of one square exempt from a route's enemy-strength limit (with routeExemptY; -1 for none; terrain rules still apply). MOVE_ORDER_ROUTE and wanderers set and reset both; the AI never touches them, so write both in AI_MOVE_BATTLE_STRENGTH and reset to -1 afterwards.
---| "routeExemptY"            # integer: y of routeExemptX; write and reset both together.
---| "routeMaxSeas"            # integer: longest unbroken run of sea squares a route allows before retrying with sea and Sky refused (0 no limit; ignored by swimming or floating armies; see route... above). Reset per AI commander and wanderer just like routeMaxSkies.
---| "routeNoSea"               # integer: 1 during a route's second search after breaking routeMaxSeas or routeMaxSkies (with routeNoSky), 0 otherwise. Each route resets it at start, so writes outside a route do nothing; return 99999 from SQUARE_MOVE_COST to block sea instead.
---| "routeNoSky"               # integer: 1 during a route's second search with routeNoSea, 0 otherwise. Reset at each route start; return 99999 from SQUARE_MOVE_COST to block Sky instead.
---| "stepTargetX"             # integer: x of the next square for an army's single step (read in GROUP_MOVE or before MOVE_STEP_AFTER's next; keeps the last step's value otherwise). Writable, though it never redirects movement: changing it before MOVE_STEP_AFTER on a contested square only changes whether the step counts as an ambush versus a seen overrun.
---| "stepTargetY"             # integer: y of stepTargetX; same timing and effect.
---| "aiFreeTroopsCount"         # integer: free troops on the square the AI is gathering from, set when gathering starts and lowered as it takes units. In an AI_GATHER_TROOPS wrap, read it after next for how many were left (unless the gather ended early because the commander couldn't lead or move, leaving the old number); before next it still holds another square's count. Writable.
---| "battleDelay"             # integer: microseconds per shown battle step (smaller is faster: 1,000,000 is 1 step/s; default speed 3 is 400,000; 0 or 1 is fastest; display only). Reset from Preferences before each shown battle, so write in BATTLE_RESOLVE before next or in BATTLE_ROUND.
---| "battleStopRequested"              # integer: write 1 during battle rounds (BATTLE_ROUND, BATTLE_WAIT, or sites inside a round) to stop the fight at the next check, undecided (no strength resolution, experience, or UNIT_CLEAR_COMBAT_EFFECTS); cleared at BATTLE_BUILD_FIELD and fight end. Safe only in replays (battleReplay) and test fields: in a real battle both armies stay on the square, so DO_ALL_FIGHTS immediately restarts the fight from round -15 and crashes with "never ending fights" after 100 repeats. To end a real battle, eliminate one side (coe5.killUnit). Writable.
---| "battleSkipSiege"         # integer: set inside BATTLE_BUILD_FIELD (0 normal, 1 internal fight or backdrop) before siege walls are built in that same call, so writing it can't prevent siege walls. Writing 1 after BATTLE_BUILD_FIELD's next only stops attacker assassinweapon shots and wall effects.
---| "mapVersion"              # integer: map file format version from its version line (5 in the current editor, 0 if absent; not the CoE5 build number; see Map file values above). Affects only groundrow renumbering for version 4 and below while reading a file; writes outside a read do nothing.
---| "mapPlaneIndex"           # integer: plane table index being filled from a map file (-1 until its mapsize line; see Map file values above). Unlike mapFilePlane, this is the plane actually loaded by LOAD_MAP_PLANE. Writable during a read until the next mapsize; writes outside a read do nothing.
---| "sampleHighest"           # integer: highest sound number coe5.playSample accepts (raised as mods' sample lines load; -1 at reset). Writable, -1 to 248: loads no sound (lowering mutes sounds above it, raising opens empty numbers).
---| "recruitLocationLastIndex"     # integer: last index (count minus 1, -1 if empty, max 255) of the Recruit screen's citadel list (recruitLocationX/Y from 0 to this; rebuilt when Recruit opens, not the last visited place). Writable while Recruit is open.
---| "genRealmWord"            # string: "Kingdom" or "Empire" set by society presets before GEN_RANDOM_MAP (writable, up to 47 characters, sticks from GEN_RANDOM_MAP's next on and is saved, though nothing in the game is known to display or test it).
---| "battleAttackerRankCount" # index 0-2, integer: attacker's mobile units in the back rank (-1) at index 0, back and middle (0) at 1, all ranks at 2. Windows only for now. Writable in BATTLE_ROUND, recounted before the next round. Set index 2 to 0 to advance middle units, both 1 and 2 to 0 for back units too. Units with ranged attacks of range 4 or more stay back. Index 0 doesn't affect movement.
---| "battleDefenderRankCount" # index 0-2, integer: defender's mobile units in the back rank (-1) at index 0, back and middle (0) at 1, all ranks at 2. Windows only for now. Writable in BATTLE_ROUND, recounted before the next round. Set index 2 to 0 to advance middle units, both 1 and 2 to 0 for back units too. Units with ranged attacks of range 4 or more stay back. Index 0 doesn't affect movement.
---| "battleSummons"           # index a monster 0-6999, integer: units of this monster summoned by weapons in this battle across all sides (excludes rituals and coe5.battleSummon; reset to 0 in BATTLE_BUILD_FIELD). Each strike checks the count before adding all its summons, so it can pass maxsum (default 25). At or above the limit a strike's summons have a 50% chance to fail and set -1, blocking further weapon summons of that monster this battle. Writable after BATTLE_BUILD_FIELD's next (-1 blocks, 0 resets).
---| "autoNameLastIndex"            # index a name list 0-61, integer: last valid index in that name list (lists 0 to 61 are listed in Game words and numbers; -1 empty, gives "???"). Unfilled until the game's first name draw since launch, so call coe5.autoName(0) first before writing; lower restricts draws, never write above the list's real end. Not saved.
---| "mapFileHasPlane"         # index a plane 0-10, integer: boolean flag (1 if the map file has a plane line for that number, 0 if not; not a count; 10 is never set). Checked when creating planes 1 to 8: a write of 0 in NEW_WORLD_CREATING_WORLD is overwritten for any file with a plane 0 line because the game rereads the file right after; write 0 after LOAD_MAP_PLANE's next, or in or after a lower plane's build site (CREATE_CELESTIAL_PLANE, CREATE_SKY_PLANE, ...) for planes above it. Don't write 1 for a plane the file lacks.
---| "aiLevelBonus"            # index an AI level 0-10, integer: the percent that AI level adds to its income. Writable.
---| "recruitLocationX"        # index 0-255, integer: the x of a Recruit screen location. Writable, 0 to 999.
---| "recruitLocationY"        # index 0-255, integer: its y. Writable, 0 to 159.
---| "unitHomeX"               # index a unit, integer: the x of the unit's home square, as homereq compares it. Writable.
---| "unitHomeY"               # index a unit, integer: its y. Writable.
---| "itemSlotType"            # index an item, integer: the kind of equipment position the item fits. Writable, 0-8. The value an item's type word sets: 0 none, 1 weapon, 2 missile weapon, 3 helmet, 4 body armor, 5 gauntlets, 6 boots, 7 misc item, 8 a bad item type.
---| "planeLastIndex"        # integer: the world's last plane, as the game counts them, 10 without a mod's plane and up to 18 with them; planeName runs 0 to it. Writable, -1 to the plane table's last record (10, or 18 with mods' planes).
---| "planeTint"             # index 0-18, four numbers red, green, blue, strength, each 0 to 1: the colour the map lays over the screen while the plane is in view, as the plane's record holds it (red at 0.15 on Elysium and the Sky while a Blood Sun is up); strength 0 while none is laid; nil past planeLastIndex. Writable: coe5.set("planeTint", plane, red, green, blue, strength), as coe5.setPlaneTint.
---| "ticksMs"               # integer: the game's millisecond clock. Only the difference between two reads means anything, and it can jump back when it wraps. Read-only.
---| "traceLevel"            # integer: the game's debug trace level, 0 in a player's game (each -d on the command line adds 1). At 1 the game writes its trace (log.txt in the game folder on Windows, standard output on Mac), at 2 and 3 more of it; above 0 the game also shows a few debug details (a unit of no one named with its number). coe5.keepTraceLines picks the lines. 0 to 3.
---| "bugChecksOff"          # boolean: true skips the game's bug checks, as its --nochecks switch does. At trace level 2 and 3 the game runs them at many places a turn (each over every unit), and they also fix some of what they find.
---| "commanderName"         # index 0-9989, string: the commander's name ("Agrippa"); the trace names it "<name> the <monster>". Writable.
---| "commanderBattleStrength" # index 0-9989, integer: the battle strength of the commander's army as the game counts it for the AI's moves (the battleStrength its AI sites get): the commander's unit and every unit following it. Nil for a commander with no living unit. Read-only; wrap UNIT_BATTLE_STRENGTH or COMMANDER_BATTLE_STRENGTH to change what the game uses.
---| "commanderGarrisonLeft" # index 0-9989, integer: the battle strength that stays on the commander's square when the commander leaves as the AI moves it: its army, the free troops the AI's gather adds to it there, less the units the gather leaves behind, by the game's rule, measured as squareBattleStrength measures the owner's units (the fort and ranged raise worked out on the staying units). The gather's one random drop (a follower with unit flag 8 that is a tenth to a quarter of the army, 50%) counts as leaving. Nil for a commander with no living unit on a square. Read-only; wrap AI_GATHER_TROOPS to change what the gather takes and leaves.
---| "playerHomeX"             # per slot, integer: the player's home citadel's x, -1 for none. Writable, -1 to 999.
---| "playerHomeY"             # per slot, integer: the player's home citadel's y. Writable, -1 to 159.
---| "squareGems"            # index: x 0-999, then y 0-159, then gem type 0-3 (0 Ruby, 1 Sapphire, 2 Diamond, 3 Emerald; resources 7 to 10), integer: monthly gem income (0 to 255). Writable: counts from next income and in gem terrain groups (-81 to -84), saved.
---| "squareCorpses"         # index: x 0-999, then y 0-159, then a corpse kind 0-7 (coe5.corpseKind), integer: the square's corpses of that kind, what Raise Dead, Raise Animals, reanimate, the ritual corpse costs and the corpse event triggers use. Set 0 to 32767.
---| "squareBattleStrength"  # index: a slot (or -1 for every player), then x 0-999, then y 0-159, integer: the battle strength of the units on the square of that player and its teammates, now, as the game measures it for AI conquest, routes and strength memory: each living unit's battle strength as that player sees it (armor and items for that player's units only, bare monsters for allies and others), multiplied by (100 + 60 x fort level) / 100 when over a tenth of the units are ranged. Sees through fog. Battles, wanderers and independents use coe5.squareSideBattleStrength instead (which counts every unit's armor and items, adds forts differently, and cuts every army to 40%, 60% or 80% by its melee-to-ranged ratio). Read-only; wrap UNIT_BATTLE_STRENGTH or SQUARE_BATTLE_STRENGTH to change what the game uses.
---| "squareArmyStationary"  # index: x 0-999, then y 0-159, boolean: true when the game never moves the army on the square on the world map: every living unit there is stationary ("Cannot move on world map"), as the independents' moves check it. Also true for a square with no living unit. Sees through fog. Read-only; coe5.wrap("MOVE_INDEPENDENT_OR_STUPID_ARMY") without next holds an army.
---| "squareArmyHolds"       # index: x 0-999, then y 0-159, boolean: true when the independents' moves hold the army on the square, by the game's two hold tests before its stationary one: the square's hold flag (the event command holdit 1, a gold mine's attackers) or the hold flag on its top unit, the unit the move finds for the army's owner. An empty square still reads true when its hold flag is set; false only when neither flag is set. Sees through fog. Writable: true sets the square's hold flag (coe5.setUnitsToHold sets the flag on each unit instead), false clears both hold flags.
---| "squareCitadel"         # index: a slot (or -1 for any class), then x 0-999, then y 0-159, boolean: true when the square is a citadel for that player, as the game counts a player's citadels and its AI's conquest scores them: the terrain's citadel flag, or a citadel only the player's class has (its forest, wooden or mine citadels, a class's citadel terrain or enchantment there). Whoever owns it. Sees through fog. Read-only; wrap SQUARE_CITADEL to change what the game counts.
---| "squareRememberedBattleStrength" # index: a slot, then x 0-999, then y 0-159, integer: the battle strength that player's AI remembers on the square, what the game's conquest and threat checks read: every unit's battle strength there (as squareBattleStrength with -1) when the player's AI turn last saw it, or, once forgotten (5% a turn on a square out of view), the battle strength there now, which the read doesn't store; 0 off the world. Writable, -1 up; the AI's next look at the square replaces it.
---| "unitBattleStrength"    # index: a slot (or -1 for no player), then a unit 0-98999, integer: the unit's battle strength as that player counts it, the per-unit battle strength squareBattleStrength and commanderBattleStrength add up: the player's unit with its armor, items and afflictions (pass unitOwner for the battle strength its owner sees), any other unit, allies' too, as the bare monster it shows, without armor or items. 0 for a unit that isn't alive. Not its Strength stat, which is unitStr. Read-only; wrap UNIT_BATTLE_STRENGTH to change what the game uses.
---| "unitArmor"             # index 0-98999, integer: the unit's armor as its unit screen shows it: its monster's or items' armor, protection, and the states that add to it. Nil for a unit that isn't alive. Read-only; coe5.wrap("UNIT_ARMOR") changes what the game uses.
---| "unitStr"               # index 0-98999, integer: the unit's Strength as its unit screen shows it: its monster's str with what its items, afflictions and benefits add, worked out at each read. Nil for a unit that isn't alive. Read-only; coe5.wrap("UNIT_STRENGTH_BONUS") changes what the game uses, and this read with it.
---| "unitVisibleTo"         # index: a unit 0-98999, then a slot, boolean: whether that player sees the unit, as the game decides what the map shows: its unit and any unit without stealth on any square (squareSeen tells the fog); a stealthy one only scried, or in view with a unit of that player next to it with spiritsight (acutesenses against plain stealth). False for a unit that isn't alive. Read-only; wrap UNIT_VISIBLE_TO to change what the game uses.
---| "monsterAttackType"     # index: a monster 0-6999, then a row 0-15, integer: the kind of the monster's attack in that row, by its mod command: 1 meleeweapon, 2 rangedweapon, 3 spellweapon, 4 meleeweaponbonus, 5 rangedweaponbonus, 6 spellweaponbonus, 7 rangedweapon25, 8 meleeweaponspec, 10 prebatweapon, 11 rangedweapon50, 12 assassinweapon, 13 siegeweapon, 14 spellweapon50, 15 spellweaponsingle, 17 meleeweapon50s, 18 rangedweapon50s, 19 spellweapon50s, 21 rangedweapon50x; nil at and past the list's end (the first row whose type is below 1 or weapon below 0, as the game ends it). Writable; a write at the list's end adds a row.
---| "monsterAttackWeaponOrPath"   # index: a monster, then a row 0-15, integer: the row's weapon (weaponDmgType takes it), or for a spell attack (types 3, 6, 14, 15, 19) its spell path; nil where monsterAttackType is. Writable, -1 to the last weapon.
---| "monsterAttackValue"    # index: a monster, then a row 0-15, integer: the row's number as the .c5m wrote it: the damage value, a special damage weapon's kind (a bitmask: 262144 Confusion, 4294967296 a Web's Stuck in Net), or a spell attack's level; nil where monsterAttackType is. Writable.
---| "weaponDmgType"         # index 0-6998, integer: the weapon's damage type (dmgtype): 1 slash, 2 blunt, 3 pierce, 4 fire, 5 cold, 6 shock, 7 magic, 8 fear, 9 poison, 10 acid, 11 phantasm, 12 special damage (its kind in the attack row's value), 13 special benefit, 14 charm, 15 polymorph, 16 sleep, 17 paralyze, 18 summon, 19 enslave, 20 swallow, 21 mirror image, 22 corrupt, 23 banish, 24 petrify, 25 animate, 26 heal. Writable.
---| "ceremonyName"          # index 0 to ceremonyLastIndex, string: the game's name for a Voice of El ceremony number, its label on the Ceremonies screen: "Convert Settlement", "Break Seal", "Bolster Devotion", "Start Crusade", "Call the Inquisition", "Ceremony of Mastery" (three numbers, one per rank it raises a priest to), "Increase Divine Favor"; nil for a number with none. Match ceremonies by it, never by their numbers. Read-only.
---| "ceremonyLastIndex"     # integer: the last ceremony number the game takes; ceremonyName runs 0 to it. Read-only.
---| "unitXp"                # index 0-98999, integer: the unit's experience (xp). Writable. coe5.addUnitXp gives experience as the game does.
---| "unitKills"             # index 0-98999, integer: the unit's kills. Writable.
---| "unitItem"              # index: a unit, then an equipment place 0-19: integer, the item there (itemName takes it), -1 for an empty place. 0-7 are the game's; 8-19 only for a monster whose itemslots lines give it more than 8. A place keeps its number when an earlier one is empty. Writable, -1 to the last item: an item goes in as the game gives one (the place's kind must fit it, and its equip effects run).
---| "unitKnownSpell"        # index: a unit, then 0-59: integer, a spell the unit knows. Nil at and past the first value below 0, the list's end. Writable, -1 to the last spell slot. Writing the list's first free place adds a spell and ends the list after it.
---| "unitMemorizedSpell"    # index: a unit, then 0-29: integer, a spell the unit memorized for battle. Nil at and past the list's end. Writable, -1 to the last spell slot. Writing the list's first free place adds a spell and ends the list after it.
---| "squareItem"            # index: x, y, then a place 0-5: integer, an item lying on the square (itemName takes it), -1 for an empty place. Writable, -1 to the item table's last number (999, or 1999 with the bigger table).
---| "commanderRepeatRitual" # index 0-9989, integer: the ritual the commander repeats each turn (ritualName takes it), -1 a slave hunt. Writable, -1 to the last ritual slot. 0 is no repeat. Each turn the game pays for the ritual and casts it at commanderRepeatPercent, and a cast that can't go ahead clears the repeat.
---| "playerBlessingRolls"         # per slot, integer: the random blessing effects the player has had (PLAYER_RANDOM_BLESSING: Bolster Devotion, gainbless, gaindarkbless, tattoos; the Celestial Plane's player starts at 7). Bolster Devotion's cost grows with it. Writable.
---| "playerDivineFavor"       # per slot, integer: the player's Divine Favor, 0 to 4. Writable. It is the Voice of El's level, which the Increase Divine Favor ceremony raises and which sets the chance of El's freespawn.
---| "sealsBroken"           # integer: the seven seals broken, 0 to 7, one count for every player. Writable.
---| "sealEventsDone"        # integer: the seals whose event has happened; the game catches up one seal a turn. Writable.
---| "starsReliability"      # integer: the stars' reading for summoning control, -2 to 2 (2: "The stars are perfect for reliable summonings."). Writable. One reading for every player, rolled again each time starsMonths runs out; it changes whether a summoning obeys.
---| "starsPower"            # integer: the stars' reading for summoning size, -2 to 2 (2: "Summonings would be very powerful now."). Writable. Rolled with starsReliability; it changes how many units a summoning brings.
---| "starsMonths"           # integer: the months the stars' readings still hold. Writable.
---| "starsFlags"            # integer: 1 when the stars can't be read, 2 the water star. Writable. A word of bits: 1 the stars can't be read now, 2 the water star, under which a summoning by the stars on water may bring a Kraken.
---| "apocalypseMonths"      # integer: 0 until the seventh seal's event, then the months of the apocalypse so far. Writable.
---| "magicTaintedMonths"    # integer: the months of tainted magic left ("Horrors are drawing closer to our world and magic has become tainted"), 0 for none; the game's AI casts no ritual meanwhile. Writable.
---| "mapZoom"               # number: the map view's UI units per square: 48 at the start, Page Up and Down glide it between 8 (12 outside the map editor) and 100. Writable, 8 to 100.
---| "mapCameraX"            # number: the world x, in squares, at the map view's centre column. Writable, 0 to 1000; coe5.centerMap moves the view whole.
---| "mapCameraY"            # number: the y, in squares; the square at the centre row is mapCameraY + 1. Writable, 0 to 160.
---| "mapViewPlane"          # integer: the plane in view. Writable, 0 to planeLastIndex including mod planes. coe5.viewPlane also changes the camera and zoom but accepts only planes 0 to 10. Use coe5.centerMap on a square there to centre the view on a mod plane.
---| "enchantLastIndex"      # integer: the last record of the active ritual effects in use, at most 999. Writable, -1 to 999.
---| "enchantType"           # index 0-999, integer: the effect's type, 0 for a free record. Writable. The number is the one a ritual's squareench gives, so its ritual names it: coe5.get("ritualName", coe5.get("enchantRitual", enchant)). The game makes 29 for an illusion, which shows the square as another terrain to other teams, and 31 to 51 for the guilds.
---| "enchantCaster"         # index 0-999, integer: the unit that cast the effect. Writable, -1 to 98999.
---| "enchantOwner"          # index 0-999, integer: the caster's player. Writable, -1 to 31, or 47 once a mod adds factions.
---| "enchantRitual"         # index 0-999, integer: the ritual that made the effect (ritualName takes it), 0 or below for none. Writable, up to the ritual table's last record (2999, or 10750 with the Ritual Expansion).
---| "enchantX"              # index 0-999, integer: the effect's square. Writable, up to 999.
---| "enchantY"              # index 0-999, integer: its y. Writable, up to 159.
---| "battleSeed"            # integer: battle random seed, rolled before BATTLE_BUILD_FIELD and read once as BATTLE_RESOLVE's next begins. Writable before BATTLE_RESOLVE's next (same seed and armies give the same fight; doesn't change battlefield look; with battleReports on or in LAN, stored replays keep the original seed).
---| "battleX"               # integer: x of the battle square. Read inside battle sites from BATTLE_BUILD_FIELD on, including replays. Other screens and rituals reuse it. When DO_ALL_FIGHTS ends, battleX resets to -1. Writable, -1 to 999. The fight looks up terrain, walls, corpses and units at (battleX, battleY). While these point elsewhere, round effects and auras skip every unit on the field and new units appear on the other square. Restore both coordinates before play resumes. The fight still ends on the original square.
---| "battleY"               # integer: y of the battle square. Read inside battle sites from BATTLE_BUILD_FIELD on, including replays. Other screens and rituals reuse it. When DO_ALL_FIGHTS ends, battleY keeps its last value. Writable, -1 to 159. The fight looks up terrain, walls, corpses and units at (battleX, battleY). While these point elsewhere, round effects and auras skip every unit on the field and new units appear on the other square. Restore both coordinates before play resumes. The fight still ends on the original square.
---| "battleAttacker"        # integer: attacking player's slot. Read inside battle sites from BATTLE_BUILD_FIELD on, including replays. The last value stays after DO_ALL_FIGHTS and screens and rituals reuse it. Writable, -1 to 31, or 47 with mod factions. Affects deployment, walls, traps, targets and battleWinner. The armies stay the same.
---| "battleDefender"        # integer: defending player's slot. Read inside battle sites from BATTLE_BUILD_FIELD on, including replays. The last value stays after DO_ALL_FIGHTS and screens and rituals reuse it. Writable, -1 to 31, or 47 with mod factions. Affects deployment, walls, traps, targets and battleWinner. The armies stay the same.
---| "battleWidth"           # integer: battlefield columns (set in BATTLE_BUILD_FIELD; sieges may widen it during deploy). Writable, 28 to 1536: write after BATTLE_BUILD_FIELD's next and before BATTLE_DEPLOY's so units deploy across the new width (added columns are bare ground; shrinking after deploy strands units).
---| "battleRound"           # integer: current battle round (-15 pre-battle and assassin weapons, -14 to -1 siege weapons, 0+ movement and attacks, 50 charge and gates open, past battleStarveRound starvation). Writable in BATTLE_ROUND before next (0 skips pre-battle; lost if written before BATTLE_RESOLVE's next).
---| "battleWinner"          # integer: -1 at the start of BATTLE_RESOLVE's next, then battleAttacker or battleDefender from the winning team after the last round. Writable, -1 to 31, or 47 with mod factions. Once set, a write in BATTLE_WALL_ENCHANTS or BATTLE_WALL_EFFECTS changes which team's regenerating units can heal at 0 Hit Points or below. BATTLE_AFTER_FIGHT_UPKEEP is too late. After BATTLE_RESOLVE's next it changes only who gets credit in elimination news (-1 for nobody, reset after each elimination). Writing battleWinner doesn't decide the fight. The survivors decide who holds the square.
---| "battleStarveRound"     # integer: the round past which every unit takes (round - it) damage each round. Writable. Set by BATTLE_BUILD_FIELD: until it has run, the last battle's.
---| "battleChargeRound"     # integer: the round from which ranks 0 and -1 stop holding. Writable. Set by BATTLE_BUILD_FIELD: until it has run, the last battle's.
---| "battleAmbush"          # boolean: that battle is an ambush. Writable. Set by BATTLE_BUILD_FIELD: until it has run, the last battle's.
---| "battleAtSea"           # boolean: that battle is at sea. Writable. Set by BATTLE_BUILD_FIELD: until it has run, the last battle's.
---| "battleSiege"           # boolean: that battle is a siege. Writable. Set by BATTLE_BUILD_FIELD: until it has run, the last battle's.
---| "battleReplay"          # boolean: a battle replay is refighting a battle (its rounds and damage reach BATTLE_ROUND and DAMAGE_UNIT). Writable.
---| "eventPlayer"           # integer: the player of the event being run. Writable, up to the last player slot (31, or 47 with a mod's factions).
---| "eventTargetX"          # integer: that event's target square, -1 for none. Writable, up to 999. A playerevent starts on the player's home citadel, a squareevent on each marked square in turn, and randloc and setloc move it. eventSquareX is the square a squareevent's trigger is being tested on.
---| "eventTargetY"          # integer: its y. Writable, up to 159. As eventTargetX.
---| "eventSquareX"          # integer: the square an event's trigger is being checked on. Writable, up to 999. A squareevent tests each trigger on each marked square in turn, and this is the square under test. eventTargetX is where the event's actions act.
---| "eventSquareY"          # integer: its y. Writable, up to 159. As eventSquareX.
---| "unitLastSpawned"       # integer: the last unit a populate or a commander spawn made. Writable, -1 to 98999. Read it right after coe5.newUnits to find the last unit made; coe5.spawnUnit and coe5.spawnCommander return theirs. The next populate overwrites it.
---| "commanderLastSpawned"  # integer: the last commander a populate or a commander spawn made. Writable, -1 to 9989. The next populate of a commander overwrites it; its unit is in unitLastSpawned.
---| "unitTempAbilityId"     # index: a unit, then 0-3: integer, a temporary ability's id (effectName and unitAbility take it): 0 at the list's end, -1 for a free place. Writable, -1 to 1501; an ability that points at another monster only as unitAbility takes it, with the value the place holds: write the value before the id.
---| "unitTempAbilityValue"  # index: a unit, then 0-3: integer, that temporary ability's value. Writable, within unitAbility's limits.
---| "playerBlessingListId"        # per slot, then 0-23: integer, a blessing the player has. Nil at and past the first id 0, the list's end. Writable, 0 to 1501, but no ability coe5.addPlayerBlessing refuses. coe5.addPlayerBlessing adds one the game's way.
---| "playerBlessingListValue"     # per slot, then 0-23: integer, that blessing's value. Nil at and past the list's end. Writable.
---| "playerAiMostCitadels"        # per slot, integer: the most citadels the player's AI has counted at the start of its moves, 0 for a player no AI has moved; the game's AI plays desperate above 2 with under 2 now. Writable.
---| "playerCitadels"          # index 0-31, integer: the citadels the player holds now, as the AI's turn counts them for its desperate play and its conquest. Read-only; coe5.wrap("AI_COUNT_CITADELS") changes what the AI counts.
---| "aiMoveDelay"           # integer: the Preferences' Delay for AI moves, in milliseconds; 0 shows no AI move. Writable, 0 to 10000.
---| "aiGathersHands"        # integer: what the moving AI player gathers of hands, as its commanders' routine sets it before they move and its conquest step scores squares by it; the last AI's until the next AI moves. Writable. 1 when the AI player moving now gathers Hands of Glory, else 0; its conquest then weighs a square's hands. The game's AI sets it before its commanders move and it holds that AI's value until the next AI moves, so a write counts in a wrap of that AI's moves.
---| "aiGathersHerbs"        # integer: as aiGathersHands, for herbs. Writable. 1 or 0, as aiGathersHands.
---| "aiFungusWeight"       # integer: as aiGathersHands, for fungus, with the player's fungus ability added. Writable. A weight, not a flag: 100 when the AI player gathers fungus and 0 when it doesn't, plus its fungus ability in both cases (aiGathersHands beside it is 1 or 0).
---| "aiGathersSacrifices"   # integer: as aiGathersHands, for sacrifices. Writable. 1 or 0, as aiGathersHands.
---| "aiGathersWeed"         # integer: as aiGathersHands, for weed. Writable. 1 or 0, as aiGathersHands.
---| "aiGathersGems"         # integer: as aiGathersHands, for gems. Writable. 1 or 0, as aiGathersHands.
---| "aiGathersLifeforce"    # integer: as aiGathersHands, for lifeforce. Writable. 1 or 0, as aiGathersHands.
---| "aiWeighsIron"          # boolean: the AI's conquest weighs iron, set once any AI player's iron ability passed 40 and never cleared. Writable.
---| "aiSaveResource"        # index: a cost type 0-18 (ritualCostType's), integer: nonzero when a failed ritual payment flagged it, so the AI's plan choice spares it; its commanders' routine clears them each turn. Writable.
---| "playerAbility"           # index: a slot 0-31, then an ability 0-1501 or its mod command: integer, the player's value of it as the game reckons it: its class's value, then the best among its living units. Read-only; wrap PLAYER_ABILITY to change what the game uses.
---| "playerAbilitySum"        # index: as playerAbility: integer, the class's value, then the sum over its living units. Read-only; wrap PLAYER_ABILITY to change what the game uses.
---| "unitStateFlags"        # index 0-98999, integer: the unit's state bits with its items' (afflictions, insane 2^13, Fatigued 2^37). Nil for a unit that isn't alive. Test vanilla afflictions here, e.g. Blind is bit 26: coe5.get("unitStateFlags", unit) & (1 << 26) ~= 0; coe5.hasModAffliction checks only mod-declared afflictions. Read-only; wrap UNIT_STATE_FLAGS to change what the game uses. Game words and numbers lists every bit. coe5.giveAffliction and coe5.cureAffliction change the unit's bits, by the game's affliction names or by bits.
---| "unitReturns"           # index 0-98999, boolean: the unit comes back from death (immortal, reforming), as the game decides it. Nil for an empty record. Read-only; coe5.wrap("UNIT_RETURNS") changes what the game uses.
---| "ceremonyCost"          # index 0 to ceremonyLastIndex, integer: a ceremony's cost as the game worked it out for the commander of the running CEREMONY_COSTS wrap (see there for the ceremonies the game multiplies it for), after that wrap's next (before it, the last costs the game worked out); nil outside the wrap, and for a number with no cost. Writable in it, 0 to 100000: the screen shows, the ceremony charges, and the AI weighs the new one (lua_refused reason=no_cost for a number with none, out_of_range past the bounds).
---| "weaponAoe"             # index 0-6998, integer: the weapon's area (aoe): 0 a single target, n a burst of n, -n n strikes, 1000s beams and cones. Writable, -1000 and up.
---| "weaponName"            # index 0-6998, string: weapon name ("" for empty; vanilla below 1200, mods from 1200 up; weaponDmgType, weaponAoe and "weapon" use the same 0-6998 range). Writable, cut to 63 bytes; counts at once and is saved.
---| "unitMoveFlags"         # index 0-98999, integer: the unit's move flags, the game's sum of its monster's move words and its items' (boots of flying): flying 1, immobile 4, slow 8, fast 16, swamp 32, water 64 (swims or sails), float 128, mountain 256, noland 512, passwall 2^32, stationary 2^35 (also for a unit the game holds in place), teleport 2^39, shipmove 2^40, tunnel 2^42, and the terrain words (forest1 2^23, snow 2^37 and the rest). Test a bit with &: coe5.get("unitMoveFlags", unit) & 1 ~= 0 flies. It shows another player's unit with its items, which the game's AI never weighs: for what the AI may know, read monsterTraitFlags or monsterMoveFlags of its unitMonster. Nil for an empty record. Read-only; wrap UNIT_MOVE_FLAGS to change what the game uses.
---| "unitTraitFlags"             # index 0-98999, integer: 64-bit trait mask (monster's plus items' and active effects'; test bit n with flags & (1 << n) ~= 0; every bit 0 to 62 is listed in Game words and numbers). Nil for an empty record. Read-only; wrap UNIT_TRAIT_FLAGS and return flags | (1 << n) or flags & ~(1 << n).
---| "monsterTraitFlags"          # index 0-6999, integer: monster's 64-bit trait mask (same bits as unitTraitFlags, listed in Game words and numbers, without items). Writable (saved, counts at once for every unit of the monster): combine with existing flags (flags | (1 << n) or flags & ~(1 << n)) so other traits aren't wiped, or use coe5.set("monster", monster, "undead", true) for one word.
---| "monsterMoveFlags"      # index 0-6999, integer: the monster's move words, as unitMoveFlags' bits. Writable.
---| "monsterHp"             # index 0-6999, integer: the monster's hit points, a new unit's most before its items. Writable.
---| "monsterAbility"        # index: a monster 0-6999, then an ability 0-1501 or its mod command ("mastery"), integer: the monster's value of that ability as the game's lookup reads it (its first match), 0 for none; no items or temporary ones (unitAbility adds those for a living unit). Reads a monster no unit is yet: what a Ritual of Mastery makes (mastery 0x32b, an offset to the next form; montag 0x320), a school's level (ritualSchool's ability), libmastery 0x32d. Writable: the monster's value, added when it has none; for an offset ability, as for coe5.set("monster").
---| "commanderMoveFlags"    # index 0-9989, integer: the move flags of the commander's army as the AI's routes test them: its unit's move flags, widened (flying or float adds water 64), with each living unit following it (a bit stays only when every unit has it, noland and slow when any has). Either bit of 192 (water 64, float 128) lets the AI's conquest take a sea square; either bit of 129 (flying, float) lets an army into the Sky. Shows the army's items. Nil for a commander with no living unit. Read-only; wrap COMMANDER_MOVE_FLAGS to change what the game uses.
---| "commanderRitualSchool"       # index 0-9989, integer: the commander's ritual school, the first ritpow ability (501 up, as ritualSchool names a school) its unit has; 0 for none. The AI ranks casters by its level (commanderRitualLevel): the pick-up of lone commanders, a split's new leader. Nil for a commander with no living unit. Read-only. 0 for a commander with no school. A commander casts a ritual when this equals the ritual's ritualSchool and commanderRitualLevel is at least the ritual's level.
---| "commanderRitualLevel"  # index 0-9989, integer: the commander's level in that school (unitAbility of it), 0 for none; the AI's apprentice spam runs for level 1. Nil for a commander with no living unit. Read-only.
---| "commanderSpellLevel"   # index 0-9989, integer: the best level of the commander's spell attacks, with its magic and path boosts, any path, as the game's library and memorized spells reckon it; 0 for none. Shows the boosts of another player's items. Nil for a commander with no living unit. Read-only; wrap UNIT_PATH_LEVEL to change what the game uses.
---| "terrainFlags"          # index: a terrain (as terrainName), integer: its 64 flag bits, the ones the AI reads: 1 a citadel, 2 burnable (the AI won't step a burnforest army onto it), 4 water (sea), 2^17 frozen water that thaws (the AI won't step onto it from other terrain in Winter or Spring with seasonTurnsLeft 2 or less), 2^21, 2^23 and 2^26 weigh in conquest's score (2^23 with a mine citadel class), 2^34 and 2^35 a library of level 1 and 2. Writable; taking 2^12 (invisible) off a terrain with no image is refused, reason=bad_sprite. Game words and numbers lists each bit by its .c5m word.
---| "squareHasFort"         # index: x 0-999, then y 0-159, boolean: the square has a fort, as the game's AI buy asks it for an aihold monster. False off the world. Read-only; wrap SQUARE_FORT_PARTS to change it.
---| "squareWaterlike"       # index: x 0-999, then y 0-159, boolean: the square counts as water where world generation and battles ask: sea terrain and the crossings (bridges, ports, fords, the Ferry, Frozen Sea, Coral Towers and the like), not lakes or rivers. True off the map. Read-only; wrap SQUARE_WATERLIKE to change it.
---| "squareOpenLand"        # index: x 0-999, then y 0-159, boolean: the square is open land, as world generation picks squares for its sites: not waterlike, not sea or flooded, and its terrain has no nostart. False off the map. Read-only; wrap SQUARE_OPEN_LAND to change it.
---| "squareLibraryLevel"    # index: x 0-999, then y 0-159, integer: the square's library level as the AI's conquest scores it (100 a level): its terrain's library bits and the square owner's library enchantments there (unlike SQUARE_LIBRARY_LEVEL, which uses the asking player's). 0 off the world. Read-only; wrap SQUARE_LIBRARY_LEVEL to change it.
---| "seasonTurnsLeft"       # integer: the months left in this season, this one included (+seasonleft): 3 in its Early month, 2 in Mid, 1 in Late; in Summer, Autumn and Winter the weather may add one more month. Writable.
---| "aiAttackOddsIndependent"      # integer: the moving AI's attack divisor for an army of an independent or of no one (an unowned square too), which its turn sets before it recruits; 200 wants 2:1 odds: 200 (175 while its team is over 4 times its enemies' strength), 50 less when desperate (fewer than 2 citadels after more than 2), 25 less on its attack turns (10%). Its conquest attacks a square whose remembered strength is at most battleStrength * 100 / divisor - 15 (aiAttackMargin), and its routes won't end on a stronger army (AI_MOVE_BATTLE_STRENGTH). Writable, 1 or more.
---| "aiAttackOddsAi"         # integer: the same for an AI's army: 200, 125 while over 4 times, else 150 when 2 or more enemies and the team at most 2 times them. Writable, 1 or more.
---| "aiAttackOddsHuman"      # integer: the same for a human's army: 175, 125, or 150 as aiAttackOddsAi. Writable, 1 or more.
---| "aiAttackMargin"        # integer: 15, taken off after the division. The game's conquest and routes hold it in their code. Writable, 0 to 127: a write changes it there, for every AI player, until the game closes; refused on a game build CoE5SE doesn't know (game_code_differs, unknown_game_build).

-- ---- The coe5 table ---------------------------------------------------------------------------

---Every call, site and game value is reached through this table. Its calls are declared in coe5_calls.lua.
---@class coe5
coe5 = {}

-- ---- Game numbers ------------------------------------------------------------------------------
-- The game's numbers that a script passes to CoE5SE or gets back, by name. The values are the
-- game's, and the same as the C names in jazzy_api.h (given with each table).

---The game's main menu buttons, for coe5.addMainMenuButton's afterId (C: MAIN_MENU_*). The ids
---the table skips (5, 7, 8) have no button.
---@class coe5.mainMenu
coe5.mainMenu = {
  startNewGame = 1,
  loadGame = 2,
  preferences = 3,
  network = 4,
  credits = 6,
  quit = 9,
  mods = 10,
  readTip = 11,
}

---What a Game Menu line's onClick returns (C: GAME_MENU_*).
---@class coe5.gameMenu
coe5.gameMenu = {
  stay = 0,    -- the menu stays open
  close = 1,   -- the menu closes, as Ok does
  resign = 6,  -- the player resigns, with no question asked
  save = 7,         -- the save dialog; the menu stays open
  saveAndQuit = 2,  -- the save dialog, then the game exits
}

---Random Map Settings' start positions for allied players, for coe5.startPreviewWorld's startPositions (C: START_POSITIONS_*).
---@class coe5.startPositions
coe5.startPositions = {
  random = 0,
  clustered = 1,
  westEast = 2,
}

---Random Map Settings' five map sizes, for coe5.startPreviewWorld's mapSize (C: MAP_SIZE_*).
---@class coe5.mapSize
coe5.mapSize = {
  small = 0,
  medium = 1,
  large = 2,
  huge = 3,
  enormous = 4,
}

---Which section of the Game Menu a line goes in, addGameMenuLine's `section` (C: GAME_MENU_SECTION_*).
---A name instead makes a section for the mod.
---@class coe5.gameMenuSection
coe5.gameMenuSection = {
  saving = 0,    -- the end of Saving & Exiting (the default)
  settings = 1,  -- the end of Settings, after the game's lines
}

---The map editor's ids, as MAP_EDITOR_WAIT's next returns them (C: MAP_EDITOR_*).
---@class coe5.mapEditor
coe5.mapEditor = {
  hideToolbox = 2,  -- "Hide Toolbox" and Tab: the editor shows or hides its toolbox
}

---Map screen actions (C: MAP_ACTION_*).
---@class coe5.mapAction
coe5.mapAction = {
  specialPower = 5,  -- Use Special Power: a caster's ritual screen
  gameMenu = 6,      -- the Game Menu (F10)
  squareInfo = 96,   -- the square info window for the square under the pointer
  endTurn = 7,       -- End Turn (y): MAP_SCREEN_WAIT returning it ends the human turn
}

---The answers to the boxes that stop a turn, as their waits return them (C: BOX_*).
---@class coe5.box
coe5.box = {
  messagesOk = 1,     -- the Messages screen's Ok (MESSAGES_WAIT)
  warnOk = 1,         -- the warning box's Ok (WARN_WAIT): an elimination's box and the like
  firstButton = 11,   -- the message box's first button (MESSAGE_BOX_WAIT): the End Turn Warning's Yes
  secondButton = 12,  -- its second button
  cancel = 2,         -- its Cancel, or Esc
}

---Key values: the game's key codes, the same on Windows and Mac (C: KEY_*). A letter, digit, or
---punctuation key is its character's byte, string.byte("y"); these are the other keys. Add ctrl,
---alt, or ctrlShift (with a lowercase letter) for a combination: coe5.key.ctrl + string.byte("i")
---is ctrl+i. The map screen already binds F1 to F6 and F9 to F12; F7 and F8 are free.
---@class coe5.key
coe5.key = {
  none = 0,         -- no key
  backspace = 8,
  tab = 9,
  enter = 13,
  esc = 27,
  space = 32,
  delete = 127,
  f1 = 328,
  f2 = 329,
  f3 = 330,
  f4 = 331,
  f5 = 332,
  f6 = 333,
  f7 = 334,
  f8 = 335,
  f9 = 336,
  f10 = 337,
  f11 = 338,
  f12 = 339,
  pageDown = 340,
  pageUp = 341,
  endKey = 342,     -- End
  home = 343,
  up = 344,
  down = 345,
  left = 346,
  right = 347,
  ctrl = 100000,    -- added to a key: ctrl+key
  alt = 200000,     -- added to a key: alt+key
  ctrlShift = 300000,  -- added to a lowercase letter: ctrl+shift+letter
}

---coe5.netRole's answer (C: NET_ROLE_*).
---@class coe5.net
coe5.net = {
  single = 0,  -- single player and hotseat, and any menu before a game
  host = 1,    -- runs the game server: events, AI, battles, months
  client = 2,  -- connected to a game server: plays one player's turn
}

---coe5.sendMessage's player and result (C: MESSAGE_*).
---@class coe5.message
coe5.message = {
  everyHuman = -2,  -- every human player, as a .c5m event's `message -2`
  notAdded = -1,    -- the result when no message was added
}

---A player slot's controller, the playerController value (C: CONTROLLER_*).
---@class coe5.controller
coe5.controller = {
  open = -2,        -- an empty slot of a network game's setup, open for a player to take
  removed = -1,     -- an empty slot
  human = 0,
  ai = 1,
  independent = 2,  -- the independents, slots 24-30, once the world is built
}

---A class ability id, classAbility's second index (C: CLASS_ABILITY_ID_*). The game's random class
---roll reads the first four.
---@class coe5.classAbility
coe5.classAbility = {
  aiClass = 203,          -- aiclass: who may play the class (coe5.aiClassValue)
  randomSkip = 204,       -- a percent: the random roll skips the class that often
  aiLevelMin = 210,       -- an AI below this difficulty level never rolls the class; 0 no bound
  aiLevelMax = 211,       -- an AI above this difficulty level never rolls the class; 0 no bound
  standardTroops = 222,   -- stdtroops: 1 when the class also recruits the standard troops
}

---An aiclass value, what classAbility gives for coe5.classAbility.aiClass (C: AI_CLASS_*): who may play
---the class.
---@class coe5.aiClassValue
coe5.aiClassValue = {
  humanOnly = -1,   -- an AI's random roll never gets the class
  any = 0,
  aiOnly = 1,       -- only an AI's random roll gets it, and Choose Class doesn't list it
  neither = 2,      -- no player gets it, by roll or by Choose Class
}

---A corpse kind, squareCorpses' third index (C: CORPSE_KIND_*), in the game's order. The humanoid kinds
---(Raise Dead's) are small, human, giant, vanara and bandar; the animal kinds (Raise Animals') smallAnimal,
---largeAnimal and markata.
---@class coe5.corpseKind
coe5.corpseKind = {
  small = 0,        -- a humanoid with small (Goblins, Hoburgs, Bakemono)
  human = 1,        -- any other humanoid of battle size 1
  giant = 2,        -- a humanoid of battle size 2 or 3
  smallAnimal = 3,  -- an animal with under 20 hp
  largeAnimal = 4,  -- an animal with 20 hp or more
  markata = 5,      -- ape 1
  vanara = 6,       -- ape 2
  bandar = 7,       -- ape 3
}

---GAME_OVER_WAIT's mode (C: GAME_OVER_MODE_*).
---@class coe5.gameOverMode
coe5.gameOverMode = {
  plain = 4,  -- nothing drawn behind the screen: plain black
  fog = 9,    -- what the game passes: fog and falling particles
}

---A new game's setup: PLAY_GAME_NEW_WORLD's mode, and the setup screens' results and ids (C:
---NEW_WORLD_*, MAP_SCREEN_OK, MAP_SETTINGS_*, PARTICIPANTS_OK).
---@class coe5.newGame
coe5.newGame = {
  normal = 0,
  network = 1,
  skipParticipants = 2,  -- any mode but 0 and 1 skips Setup Participants
  mapScreenOk = 1,       -- what MAP_SETTINGS_SCREEN returns on Ok (0 is Cancel)
  mapSettingsOk = 9,     -- Random Map Settings' Ok, as MAP_SETTINGS_WAIT returns it
  mapSizeFirst = 100,    -- its first map size button (Small); size n is 100 + n, to 104
  societyFirst = 200,    -- its first society button (Random); society n is 200 + n
  participantsOk = 1,    -- Setup Participants' Ok
}

---The ritual screen: why a ritual can't be cast, and its rows' ids (C: RITUAL_REASON_*, RITUAL_ROW_*),
---for RITUAL_SCREEN_ROW, RITUAL_SCREEN_CAN_CAST, and RITUAL_SCREEN_LOCATION_CHECK.
---@class coe5.ritual
coe5.ritual = {
  reasonMirror = -2,    -- needs a mirror monster
  reasonMaxcast = -3,   -- cast as often as its maxcast allows
  reasonImmortal = -4,
  reasonMastery = -6,
  reasonPlane = -7,
  rowCastable = 1000,   -- a castable ritual's row id is its number + 1000
  rowGreyed = 12288,    -- a greyed-out one's is its number + 12288 (0x3000)
  rowMenu = 900,        -- a ritualmenu line's is 900 + its place among the screen's lines, from 0 (at most 32)
}

---The Voice of El's Ceremonies screen: its rows' ids (C: CEREMONY_ROW_*), for CEREMONY_SCREEN_ROW. A row's ceremony is its
---id less rowUsable or rowGreyed: the number CEREMONY_PERFORM gets, which ceremonyName names.
---@class coe5.ceremony
coe5.ceremony = {
  rowUsable = 10,       -- a ceremony the priest may perform: its row id is the ceremony + 10, the game's id
  rowGreyed = 12288,    -- a greyed-out one's is the ceremony + 12288 (0x3000), CoE5SE's
}

---A battle target check's answers (C: TARGET_USEFUL, TARGET_NOT_AFFECTED), for BATTLE_TARGET_CHECK.
---@class coe5.target
coe5.target = {
  useful = 1,         -- the target is worth the spell or mind weapon
  notAffected = -3,   -- the weapon wouldn't affect it: casters pass it over
}

---A banish hit's answers, for UNIT_BANISHABLE, and the ability whose total names a unit's plane for a banish
---(C: BANISH_NO_EFFECT, BANISH_AWAY, BANISH_DAMAGE, BANISH_PLANE_ABILITY).
---@class coe5.banish
coe5.banish = {
  noEffect = 0,       -- the hit does nothing
  banished = 1,       -- the unit leaves the field, and after the battle stands on another plane
  damage = 2,         -- the unit takes the hit's damage instead
  planeAbility = 94,  -- coe5.get("unitAbility", unit, coe5.banish.planeAbility): the plane its monster or items name, 0 for none
}

---How a unit heals between turns, for UNIT_HEAL_RATE (C: HEAL_RATE_NEVER, HEAL_RATE_USUAL, HEAL_RATE_FAST).
---@class coe5.healRate
coe5.healRate = {
  never = 0,          -- heals nothing, as Never Heals (noheal)
  usual = 1,          -- a tenth of its hit points, half with an army heal spell; nothing while diseased
  fast = 2,           -- half its hit points, as Fast Heal (fastheal); a quarter and 3 while diseased
}

---The game's file browser (Load Game's list) and the square info window (C: FILE_BROWSER_*,
---SQUARE_INFO_OK), for FILE_BROWSER_ROW_DATE, FILE_BROWSER_WAIT, and SQUARE_INFO_WAIT.
---@class coe5.screen
coe5.screen = {
  fileBrowserRowFirst = 10000,  -- row n's id is 10000 + n
  fileBrowserDelete = 7,        -- what the browser's Delete key returns
  squareInfoOk = 1,             -- the square info window's Ok
}

---An AI commander's move (C: AI_MOVE_*, AI_NO_SQUARE, AI_EXPLORE_BELOW, AI_FAR_EXPLORE_BELOW), for
---the AI sites (AI_RALLY, AI_FRIENDLY_MOVE, AI_CONQUER, AI_EXPLORE, AI_FAR_EXPLORE) and
---commanderAiMoveKind.
---@class coe5.aiMove
coe5.aiMove = {
  none = 0,              -- no move planned: the commander rests
  target = 1,            -- a square from the rally, friendly move, or conquest step
  explore = 2,           -- an exploration, which the game goes on with next turn while the square stays unseen
  noSquare = -1,         -- x and y of no square
  exploreBelow = 50,     -- AI_EXPLORE runs only while the best score so far is below this
  farExploreBelow = 10,  -- the game's far exploration runs only while the best score is below this
}

-- BEGIN key actions (generated from key_actions.h: change that list, not this block)
---The key actions (C: KEY_ACTION_* in key_actions.h): one for each key of each line of the game's
---Keyboard Shortcuts list, for coe5.rebindKey, coe5.addActionKey, and coe5.actionKey. The
---comment gives the screen, the game's key, and the line.
---@class coe5.keyAction
coe5.keyAction = {
  mapShortcutsList = 1,          -- Map, ?: List keyboard shortcuts
  mapRecruit = 2,                -- Map, r: Recruit
  mapEndTurn = 3,                -- Map, y: End turn
  mapMessages = 4,               -- Map, m: View messages
  mapNextCommander = 5,          -- Map, n: Next commander
  mapPreviousCommander = 6,      -- Map, j: Previous commander
  mapCommanderDone = 7,          -- Map, Space: Commander is done for this turn
  mapTransfer = 8,               -- Map, t: Transfer troops
  mapSpecialPower = 9,           -- Map, p: Use commander's special power
  mapUnitOverview = 10,          -- Map, F1: Unit overview
  mapPlayerOverview = 11,        -- Map, F2: Player overview
  mapClassDescription = 12,      -- Map, F3: Class description
  mapScoreGraphs = 13,           -- Map, F5: View score graphs
  mapActiveMods = 14,            -- Map, F6: View active mods
  mapGameMenu = 15,              -- Map, F10: Settings, save, quit (the Game Menu)
  mapSquareInfo = 16,            -- Map, i: Square terrain info
  mapCommanderStats = 17,        -- Map, v: View commander stats
  mapTrade = 18,                 -- Map, l: Trade administration
  mapSentry = 19,                -- Map, s: Sentry commander
  mapLocationPower = 20,         -- Map, o: Use location's special power
  mapBurnForestScreen = 21,      -- Map, b: Burn forest screen
  mapBurnForestNow = 22,         -- Map, B: Burn forest immediately
  mapHuntSlaves = 23,            -- Map, h: Hunt for slaves
  mapPlaneShift = 24,            -- Map, u: Plane shift
  mapContinue = 25,              -- Map, ,: Continue moving
  mapContinueAll = 26,           -- Map, .: Continue moving for all commanders
  mapSquareDetails = 27,         -- Map, ctrl+i: Detailed square info
  mapAstrology = 28,             -- Map, ctrl+a: Astrology reading
  mapRepeatOrders = 29,          -- Map, ctrl+r: Execute all repeat orders now
  mapScry = 30,                  -- Map, alt+s: Scry
  mapCenter = 31,                -- Map, Home: Center map on starting citadel
  mapHideIcons = 32,             -- Map, Tab: Hide map icons (hold)
  mapZoomIn = 33,                -- Map, PgUp: Zoom in
  mapZoomOut = 34,               -- Map, PgDn: Zoom out
  mapScrollUp = 35,              -- Map, Up: Scroll map up
  mapScrollDown = 36,            -- Map, Down: Scroll map down
  mapScrollLeft = 37,            -- Map, Left: Scroll map left
  mapScrollRight = 38,           -- Map, Right: Scroll map right
  mapMoveUpLeft = 39,            -- Map, q: Move commander up-left
  mapMoveUp = 40,                -- Map, w: Move commander up
  mapMoveUpRight = 41,           -- Map, e: Move commander up-right
  mapMoveLeft = 42,              -- Map, a: Move commander left
  mapMoveRight = 43,             -- Map, d: Move commander right
  mapMoveDownLeft = 44,          -- Map, z: Move commander down-left
  mapMoveDown = 45,              -- Map, x: Move commander down
  mapMoveDownRight = 46,         -- Map, c: Move commander down-right
  mapLookUpLeft = 47,            -- Map, Q: Info on the square up-left
  mapLookUp = 48,                -- Map, W: Info on the square up
  mapLookUpRight = 49,           -- Map, E: Info on the square up-right
  mapLookLeft = 50,              -- Map, A: Info on the square to the left
  mapLookRight = 51,             -- Map, D: Info on the square to the right
  mapLookDownLeft = 52,          -- Map, Z: Info on the square down-left
  mapLookDown = 53,              -- Map, X: Info on the square down
  mapLookDownRight = 54,         -- Map, C: Info on the square down-right
  mapLookHere = 55,              -- Map, S: Info on the commander's square
  armyShortcutsList = 56,        -- Transfer troops, ?: List keyboard shortcuts
  armySelectAll = 57,            -- Transfer troops, a: Select/deselect all units
  armySelectAfflicted = 58,      -- Transfer troops, b: Select units with battle afflictions
  armyDeselectSlowAp = 59,       -- Transfer troops, c: Deselect units with fewer AP left
  armySelectFast = 60,           -- Transfer troops, f: Select all fast units
  armySelectHorror = 61,         -- Transfer troops, h: Select horror marked units
  armyShowItems = 62,            -- Transfer troops, i: Highlight units with magic items
  armyDeselectLandlubbers = 63,  -- Transfer troops, l: Deselect all landlubbers
  armySelectType = 64,           -- Transfer troops, m: Select the type under the pointer
  armySelectSlow = 65,           -- Transfer troops, s: Select all slow units
  armySelectWounded = 66,        -- Transfer troops, w: Select all wounded units
  armySelectTen = 67,            -- Transfer troops, +: Select 10 of the type under the pointer
  armyDeselectTen = 68,          -- Transfer troops, -: Deselect 10 of the type under the pointer
  armyScrollUp = 69,             -- Transfer troops, Up: Scroll battlefield up
  armyScrollDown = 70,           -- Transfer troops, Down: Scroll battlefield down
  armyScrollLeft = 71,           -- Transfer troops, Left: Scroll battlefield left
  armyScrollRight = 72,          -- Transfer troops, Right: Scroll battlefield right
  armySelectMenu = 73,           -- Transfer troops, F2: Select units menu
  armyExit = 74,                 -- Transfer troops, Esc: Exit screen
  battleShortcutsList = 75,      -- Battle, ?: List keyboard shortcuts
  battleScrollLeft = 76,         -- Battle, Left: Scroll battlefield left
  battleScrollRight = 77,        -- Battle, Right: Scroll battlefield right
  battleMessagesUp = 78,         -- Battle, -: Scroll battle messages back
  battleMessagesDown = 79,       -- Battle, +: Scroll battle messages forward
  battleMessagesPageUp = 80,     -- Battle, PgUp: Scroll battle messages a page back
  battleMessagesPageDown = 81,   -- Battle, PgDn: Scroll battle messages a page forward
  battlePause = 82,              -- Battle, Space: Pause battle
  battleTerrainOnly = 83,        -- Battle, Tab: View terrain only (hold)
  battleSlowMotion = 84,         -- Battle, z: Slow motion
  battleNormalSpeed = 85,        -- Battle, n: Normal speed
  battleFastForward = 86,        -- Battle, f: Fast forward
  battleSpeedUp = 87,            -- Battle, s: Speed up one notch
  battleSkip = 88,               -- Battle, q: Skip entire battle
  battleLog = 89,                -- Battle, l: Hide/show battle log
  battleGrid = 90,               -- Battle, g: Hide/show grid
  battleTerrain = 91,            -- Battle, t: Hide/show terrain
  battleUnitList = 92,           -- Battle, F1: View unit list
  mapEditorShortcutsList = 93,   -- Map editor, ?: List keyboard shortcuts
  mapEditorMenu = 94,            -- Map editor, Tab: Hide/show menu
  mapEditorPencil1 = 95,         -- Map editor, 1: Pencil size 1
  mapEditorPencil2 = 96,         -- Map editor, 2: Pencil size 2
  mapEditorPencil3 = 97,         -- Map editor, 3: Pencil size 3
  mapEditorClearSquare = 98,     -- Map editor, c: Clear special attributes for square
  mapEditorNameSquare = 99,      -- Map editor, n: Name square
  mapEditorGateway = 100,        -- Map editor, g: Create gateway
  mapEditorOverlay = 101,        -- Map editor, o: Toggle overlay on/off
  mapEditorQuit = 102,           -- Map editor, q: Quit map editor
  mapEditorRandomWorld = 103,    -- Map editor, r: Recreate random world
  mapEditorTerrainList = 104,    -- Map editor, t: Select terrain from a list
  mapEditorUnflood = 105,        -- Map editor, u: Unflood all squares
  mapEditorFixedTemp = 106,      -- Map editor, E: Set fixed temp on entire map
  mapEditorRemoveFancy = 107,    -- Map editor, F: Remove all fancy terrains
  mapEditorLoadOverlay = 108,    -- Map editor, O: Load overlay image
  mapEditorFixTemps = 109,       -- Map editor, T: Fix temperatures
  mapEditorCircularTemp = 110,   -- Map editor, ctrl+u: Circular temperature on map
  mapEditorLoad = 111,           -- Map editor, ctrl+l: Load map
  mapEditorDrawTemp = 112,       -- Map editor, ctrl+e: Enter temperature to draw with
  mapEditorResize = 113,         -- Map editor, ctrl+r: Resize map (scale)
  mapEditorSave = 114,           -- Map editor, ctrl+s: Save map
  mapEditorRemoveCold = 115,     -- Map editor, ctrl+t: Remove all cold temperatures
  mapEditorReduceSquare = 116,   -- Map editor, alt+r: Reduce square
  mapEditorDestroySquare = 117,  -- Map editor, alt+d: Destroy square
  mapEditorMoveUp = 118,         -- Map editor, U: Move entire map up
  mapEditorMoveLeft = 119,       -- Map editor, H: Move entire map left
  mapEditorMoveDown = 120,       -- Map editor, J: Move entire map down
  mapEditorMoveRight = 121,      -- Map editor, K: Move entire map right
  mapEditorZoomIn = 122,         -- Map editor, PgUp: Zoom in
  mapEditorZoomOut = 123,        -- Map editor, PgDn: Zoom out
  mapEditorScrollUp = 124,       -- Map editor, Up: Scroll map up
  mapEditorScrollDown = 125,     -- Map editor, Down: Scroll map down
  mapEditorScrollLeft = 126,     -- Map editor, Left: Scroll map left
  mapEditorScrollRight = 127,    -- Map editor, Right: Scroll map right
  mapEditorPlaneAbove = 128,     -- Map editor, <: Plane above
  mapEditorPlaneBelow = 129,     -- Map editor, >: Plane below
  mapEditorRefresh = 130,        -- Map editor, F5: Refresh map
  battleEditorShortcutsList = 131, -- Battle map editor, ?: List keyboard shortcuts
  battleEditorGroundMode = 132,  -- Battle map editor, Tab: Switch to/from ground edit mode
  battleEditorCenterLine = 133,  -- Battle map editor, ctrl+w: Show center line
  battleEditorReplacer = 134,    -- Battle map editor, r: Replacer
  battleEditorDraw = 135,        -- Battle map editor, q: Draw normally
  battleEditorLoad = 136,        -- Battle map editor, ctrl+l: Load
  battleEditorSave = 137,        -- Battle map editor, ctrl+s: Save
  battleEditorMonster = 138,     -- Battle map editor, m: Select monster
  battleEditorClear = 139,       -- Battle map editor, C: Clear all
  battleEditorScrollUp = 140,    -- Battle map editor, u: Scroll terrain up
  battleEditorScrollLeft = 141,  -- Battle map editor, h: Scroll terrain left
  battleEditorScrollDown = 142,  -- Battle map editor, j: Scroll terrain down
  battleEditorScrollRight = 143, -- Battle map editor, k: Scroll terrain right
  battleEditorNoDeploy = 144,    -- Battle map editor, alt+b: No deploy mark
  battleEditorCatapult = 145,    -- Battle map editor, alt+c: Catapult mark
  battleEditorEffigy = 146,      -- Battle map editor, alt+e: Effigy mark
  battleEditorMage = 147,        -- Battle map editor, alt+m: Mage mark
  battleEditorMelee = 148,       -- Battle map editor, alt+s: Melee soldier mark
  battleEditorDemonHand = 149,   -- Battle map editor, alt+d: Demon hand mark
  battleEditorDemonHead = 150,   -- Battle map editor, alt+h: Demon head mark
  battleEditorFirewall = 151,    -- Battle map editor, alt+v: Firewall mark
  battleEditorNoTrees = 152,     -- Battle map editor, alt+t: No random trees/bushes here
  battleEditorClearNoTrees = 153, -- Battle map editor, alt+y: Clear no random trees/bushes mark
  recruitClearHere = 154,        -- Recruitment, c: Clear auto-recruitment at this location
  recruitClearAll = 155,         -- Recruitment, v: Clear auto-recruitment everywhere
  recruitLocation1 = 156,        -- Recruitment, 1: Recruitment location 1
  recruitLocation2 = 157,        -- Recruitment, 2: Recruitment location 2
  recruitLocation3 = 158,        -- Recruitment, 3: Recruitment location 3
  recruitLocation4 = 159,        -- Recruitment, 4: Recruitment location 4
  recruitLocation5 = 160,        -- Recruitment, 5: Recruitment location 5
  recruitLocation6 = 161,        -- Recruitment, 6: Recruitment location 6
  recruitLocation7 = 162,        -- Recruitment, 7: Recruitment location 7
  recruitLocation8 = 163,        -- Recruitment, 8: Recruitment location 8
  recruitLocation9 = 164,        -- Recruitment, 9: Recruitment location 9
  recruitPrevious = 165,         -- Recruitment, Left: Previous recruitment location
  recruitNext = 166,             -- Recruitment, Right: Next recruitment location
  recruitShortcutsList = 167,    -- Recruitment, ?: List keyboard shortcuts
  recruitExit = 168,             -- Recruitment, Esc: Exit recruitment
  recruitExitEnter = 169,        -- Recruitment, Enter: Exit recruitment, second key
  participantsAdd = 170,         -- Setup participants, n: Add new player
  participantsColors = 171,      -- Setup participants, r: Randomize player colors by team
  participantsAllHuman = 172,    -- Setup participants, H: Set all players to human controlled
  participantsAllAi = 173,       -- Setup participants, A: Set all players to AI controlled
  participantsAiUp = 174,        -- Setup participants, +: Increase all AI levels by 1
  participantsAiDown = 175,      -- Setup participants, -: Decrease all AI levels by 1
  participantsRemove = 176,      -- Setup participants, Backspace: Remove last player
  participantsOk = 177,          -- Setup participants, Enter: Ok
  participantsCancel = 178,      -- Setup participants, Esc: Cancel
  viewArmyShowItems = 179,       -- Army on the battlefield, i: Highlight units with magic items
  viewArmyShortcutsList = 180,   -- Army on the battlefield, ?: List keyboard shortcuts
  viewArmyScrollLeft = 181,      -- Army on the battlefield, Left: Scroll battlefield left
  viewArmyScrollRight = 182,     -- Army on the battlefield, Right: Scroll battlefield right
  viewArmyTerrainOnly = 183,     -- Army on the battlefield, Tab: View terrain only (hold)
  viewArmyExit = 184,            -- Army on the battlefield, Enter: Exit screen
  viewArmyExitEsc = 185,         -- Army on the battlefield, Esc: Exit screen, second key
  unitListCommanders = 186,      -- Battle unit list, c: Only show commanders
  unitListShowAll = 187,         -- Battle unit list, A: Show all (terrain units too)
  unitListShortcutsList = 188,   -- Battle unit list, ?: List keyboard shortcuts
  unitListExit = 189,            -- Battle unit list, Enter: Exit screen
  unitListExitEsc = 190,         -- Battle unit list, Esc: Exit screen, second key
  fileBrowserDelete = 191,       -- Load game, Delete: Delete save file under pointer
  fileBrowserDeleteCtrl = 192,   -- Load game, ctrl+d: Delete save file, second key
  fileBrowserSortTime = 193,     -- Load game, ctrl+t: Sort by time
  fileBrowserSortName = 194,     -- Load game, ctrl+n: Sort by name
  fileBrowserShortcutsList = 195, -- Load game, ?: List keyboard shortcuts
  fileBrowserCancel = 196,       -- Load game, Esc: Cancel
}
-- END key actions

-- ---- Archived site and value names (kept for older mods) ---------------------------------------
-- A renamed call, site or game value keeps its earlier name as an archived alias, so a released mod that uses it still
-- works. Each alias is the same function, site or value as its name now: the same arguments, the same answers, and the same
-- rules in a LAN game. A refused call is logged under its name now (lua_refused call=coe5.<name now>). New scripts use the
-- name now.

---Archived site names, kept for older mods. coe5.wrap and coe5.observe take each as its name now.
---@alias coe5.ArchivedSite
---| "UNIT_STRENGTH"          # now UNIT_BATTLE_STRENGTH
---| "SQUARE_STRENGTH"        # now SQUARE_BATTLE_STRENGTH
---| "COMMANDER_STRENGTH"     # now COMMANDER_BATTLE_STRENGTH
---| "KILL_UNIT_999"          # now KILL_UNIT
---| "DAMAGE_UNIT_PLAIN"      # now SUBTRACT_UNIT_HP
---| "BOLSTER_BLESSING"       # now PLAYER_RANDOM_BLESSING
---| "SPECIAL_SITE_POPULATE"  # now ELEMENTAL_ANOMALY_SPAWN
---| "KILL_TERRAIN_UNITS"     # now BATTLE_REMOVE_TERRAIN_UNITS
---| "KILL_SUNKEN_SHIPS"      # now BATTLE_REMOVE_SUNKEN_SHIPS
---| "CHANGE_LOYALTY"         # now UNITS_TURN_TO_HADES
---| "UNIT_DAMAGE_BONUS"           # now UNIT_STRENGTH_BONUS
---| "UNIT_FLAGS"                  # now UNIT_MOVE_FLAGS
---| "UNIT_RESISTANCES"            # now UNIT_TRAIT_FLAGS
---| "MONKEY_CLOAK"                # now MIRROR_CLOAKING
---| "APE_POSSESSION"              # now BHUTA_POSSESSION
---| "AI_MOVE_COMSTR"              # now AI_MOVE_BATTLE_STRENGTH
---| "DOATTACK"                    # now BATTLE_ATTACK
---| "ADDPLANE"                    # now PLACE_PLANE
---| "SQUARE_PANEL_WRAP"           # now SQUARE_PANEL_LINE_BREAK
---| "REMOVE_TEMP_MEN"             # now BATTLE_REMOVE_TEMP_UNITS
---| "USE_SPECIAL_SITE"            # now USE_SPECIAL_LOCATION
---| "PRIEST_FREESPAWN"            # now VOICE_OF_EL_FREE_UNITS
---| "ARMY_MOVE_FLAGS"             # now COMMANDER_MOVE_FLAGS
---| "WEAPON_INFO_WINDOW"          # now WEAPON_INFO_SCREEN
---| "MAPGEN_REMOVE_SMALL_ISLANDS" # now GEN_REMOVE_SMALL_ISLANDS
---| "MAPGEN_RIVER_CROSSINGS"      # now GEN_RIVER_CROSSINGS
---| "MAPGEN_ANCIENT_FOREST"       # now GEN_ANCIENT_FOREST
---| "MAPGEN_CLEAR_AREA"           # now GEN_CLEAR_AREA
---| "MAPGEN_ADJUST_TEMPERATURE"   # now GEN_ADJUST_TEMPERATURE
---| "ALTER_TERRAIN_RECT"          # now VOID_SPREAD
---| "RITUAL_ASK_HEMISPHERE"       # now RITUAL_ASK_DIRECTION
---| "FIGHT_THE_FIGHT"             # now BATTLE_RESOLVE
---| "ATTACK_INIT"                 # now BATTLE_ATTACK_INITIATIVE
---| "LIFEFORCE_DRAIN_UNIT"        # now BATTLE_DRAIN_UNIT_LIFEFORCE
---| "BATTLE_SETUP"                # now BATTLE_BUILD_FIELD
---| "BATTLE_SETUP_SIDE"           # now BATTLE_DEPLOY_SIDE
---| "BATTLE_SETUP_AMBUSH"         # now BATTLE_DEPLOY_AMBUSH_SIDE
---| "BATTLE_START_SETUP"          # now BATTLE_START_EFFECTS
---| "UNIT_CATCH_FIRE"             # now BATTLE_CELL_CATCH_FIRE
---| "UNIT_CRUSH"                  # now BATTLE_CRUSH
---| "CREATE_BOATS"                # now BATTLE_CREATE_BOATS
---| "ADVANCE_SHIPS"               # now BATTLE_ADVANCE_SHIPS
---| "GATHER_SHIPS"                # now BATTLE_SHIPS_CLOSE_FOR_BOARDING
---| "PAY_SPELL_LIFEFORCE"         # now BATTLE_PAY_SPELL_LIFEFORCE
---| "UNIT_LIST_WAIT"              # now BATTLE_UNIT_LIST_WAIT
---| "BATTLE_TARGET_SQUARE"        # now BATTLE_TARGET_CELL
---| "GET_START_RITUALS"           # now LEARN_START_RITUALS
---| "CHECK_FOLLOWER_LINKS"        # now RELEASE_INVALID_FOLLOWERS
---| "SET_HOLDIT"                  # now SET_UNITS_TO_HOLD
---| "LOCATION_SWAP"               # now SWAP_SQUARE_UNITS
---| "TURN_UNIT_UPKEEP"            # now PLAYER_TURN_UNIT_UPKEEP
---| "MONTH_SQUARE_RESET"          # now MONTH_CLEAR_SQUARE_RECRUITED_FLAGS
---| "ARMY_WAIT"                   # now TRANSFER_TROOPS_WAIT
---| "NEW_WORLD_MAP_SCREEN"        # now MAP_SETTINGS_SCREEN
---| "AI_SHIP_TAKE_BOAT"           # now AI_TAKE_SHIP
---| "CREATE_RANDOM_MAP"           # now GEN_RANDOM_MAP
---| "SOCIETY_PRESETS"             # now GEN_APPLY_SOCIETY_SETTINGS
---| "TEAM_START_LOCATIONS"        # now GEN_PICK_TEAM_STARTS
---| "TRIM_TEAM_LOCATIONS"         # now GEN_SPREAD_TEAM_STARTS
---| "SWAP_TEAM_LOCATIONS"         # now GEN_SWAP_TEAM_STARTS
---| "FIND_START_SQUARE"           # now GEN_PICK_WEST_EAST_START
---| "CREATE_CITADELS_STEP"        # now GEN_PICK_RANDOM_START
---| "CREATE_CITADEL"              # now GEN_PLACE_EXTRA_START_TERRAIN
---| "WORLD_PART_TERRAIN"          # now GEN_NORTH_SOUTH_TERRAIN
---| "MARK_RIVER"                  # now GEN_MARK_RIVER
---| "PUT_RARE_SQUARE"             # now GEN_RARE_SQUARE
---| "DECORATE_SQUARE"             # now GEN_DECORATE_SQUARE
---| "GROVE_REVERSION"             # now SQUARE_SPAWNS_AND_GROVE_REVERSION
---| "AI_PICK_UP_LONER"            # now AI_PICK_UP_LONE_COMMANDER
---| "UNIT_CLEAR_BENEFITS"         # now UNIT_CLEAR_COMBAT_EFFECTS
---| "AI_DANGEROUS_STEP"           # now AI_TERRAIN_HAZARD_STEP
---| "EVENT_VAR_CHANGED"           # now RITUAL_WRITE_EVENT_VAR
---| "FOUND_ITEM"                  # now GIVE_ITEM_TO_RANDOM_COMMANDER
---| "MOVE_PLAYER_STUPIDS"         # now MOVE_STUPID_UNITS
---| "BATTLE_SUMMON_STRING"        # now BATTLE_SUMMON_FROM_ITEM
---| "BERSERK_END"                 # now SET_UNIT_BERSERK
---| "CHECK_GAME_WON"              # now GAME_RESULT_NEWS_AFTER_ELIMINATION
---| "MOVE_INDEPENDENT_ARMY"       # now MOVE_INDEPENDENT_OR_STUPID_ARMY

---Archived game value names, kept for older mods. coe5.get and coe5.set take each as its name now.
---@alias coe5.ArchivedVariable
---| "commanderStrength"         # now commanderBattleStrength
---| "squareStrength"            # now squareBattleStrength
---| "squareRememberedStrength"  # now squareRememberedBattleStrength
---| "unitStrength"              # now unitBattleStrength
---| "enchantKind"               # now enchantType
---| "slotController"            # now playerController
---| "slotClass"                 # now playerClass
---| "slotAi"                    # now playerAiLevel
---| "slotTeam"                  # now playerTeam
---| "slotName"                  # now playerName
---| "slotColorRed"              # now playerColorRed
---| "slotColorGreen"            # now playerColorGreen
---| "slotColorBlue"             # now playerColorBlue
---| "slotResource"              # now playerResource
---| "slotAiIncome"              # now playerAiIncome
---| "slotAiTrade"               # now playerAiTrade
---| "slotIncome"                # now playerIncome
---| "slotTradeType"             # now playerTradeType
---| "slotTradeMode"             # now playerTradeMode
---| "slotLeader"                # now playerLeader
---| "slotRitualCasts"           # now playerRitualCasts
---| "slotHomeX"                 # now playerHomeX
---| "slotHomeY"                 # now playerHomeY
---| "slotBolsterDevotions"      # now playerBlessingRolls
---| "slotDivineFavor"           # now playerDivineFavor
---| "slotCitadels"              # now playerCitadels
---| "slotAbility"               # now playerAbility
---| "slotAbilitySum"            # now playerAbilitySum
---| "slotLockClass"             # now playerFixedClass
---| "slotLockController"        # now playerFixedController
---| "slotLockAi"                # now playerFixedAiLevel
---| "slotLockTeam"              # now playerFixedTeam
---| "slotMostCitadels"          # now playerAiMostCitadels
---| "slotBlessingId"            # now playerBlessingListId
---| "slotBlessingValue"         # now playerBlessingListValue
---| "commanderCostAvailable"    # now commanderCostOnHand
---| "unitFlags"                 # now unitTraitFlags
---| "monsterFlags"              # now monsterTraitFlags
---| "mapDepth"                  # now mainMapWidth
---| "worldW"                    # now elysiumWidth
---| "worldH"                    # now elysiumHeight
---| "mapW"                      # now mapWidth
---| "mapH"                      # now mapHeight
---| "cliMapW"                   # now launchMapWidth
---| "cliMapH"                   # now launchMapHeight
---| "cliSociety"                # now launchSociety
---| "subSociety"                # now launchAllowSubSociety
---| "aiAttackDivOther"          # now aiAttackOddsIndependent
---| "aiAttackDivAi"             # now aiAttackOddsAi
---| "aiAttackDivHuman"          # now aiAttackOddsHuman
---| "routeBoundOther"           # now routeMaxEnemyBattleStrengthIndependent
---| "routeBoundAi"              # now routeMaxEnemyBattleStrengthAi
---| "routeBoundHuman"           # now routeMaxEnemyBattleStrengthHuman
---| "rulershipSlot"             # now rulershipPlayer
---| "battleNotASiege"           # now battleSkipSiege
---| "spawnCarry"                # now nextSpawnBonus
---| "loneHuman"                 # now startingSoleHumanPlayer
---| "infernoCentreX"            # now infernoCenterX
---| "infernoCentreY"            # now infernoCenterY
---| "autoNameLast"              # now autoNameLastIndex
---| "recruitLocationLast"       # now recruitLocationLastIndex
---| "pathLength"                # now routeLength
---| "pathX"                     # now routeX
---| "pathY"                     # now routeY
---| "pathNoSea"                 # now routeNoSea
---| "pathNoSky"                 # now routeNoSky
---| "playerAi"                    # now playerAiLevel
---| "playerFixedAi"               # now playerFixedAiLevel
---| "freeTroopsCount"             # now aiFreeTroopsCount
---| "ritualRitpow"                # now ritualSchool
---| "commanderRitpow"             # now commanderRitualSchool
---| "worldNorthPart"              # now genNorthPercent
---| "worldSouthPart"              # now genSouthPercent
---| "genFordChance"               # now genFordPercent
---| "genBattlefieldShare"         # now genOldBattlefieldShare
---| "startDefault"                # now startPositionsDefault
---| "startFlags"                  # now startPositionsFlags
---| "squareArmy"                  # now squareArmySize
---| "battleOver"                  # now battleStopRequested
---| "aiGathersFungus"             # now aiFungusWeight
---| "monsterAttackWeapon"         # now monsterAttackWeaponOrPath
---| "classRecruitCount"           # now classRecruitUnitCount
---| "classLeader"                 # now classLeaderMonsterName

-- The archived calls are at the end of coe5_calls.lua.
