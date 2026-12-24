#pragma once

#define LUA_GAME_CALLS(X) \
 \
    X(fixPortals, MAC_COPY_CALL(RVA_FIX_PORTALS, fixPortalsCopy), "", 'i') \
    X(planeSameSpot, BOTH_BUILDS_CALL(RVA_PLANE_SAME_SPOT), "l&&", 'o') \
    X(planesAlike, MAC_COPY_CALL(RVA_PLANES_ALIKE, planesAlikeCopy), "ll", 'B') \
    X(planeAbilitySum, BOTH_BUILDS_CALL(RVA_PLANE_ABILITY_SUM), "La", 'i') \
    X(portalsLinkedTo, BOTH_BUILDS_CALL(RVA_PORTALS_LINKED_TO), "LE", 'i') \
    X(countPlayerPortals, BOTH_BUILDS_CALL(RVA_COUNT_PLAYER_PORTALS), "PEi", 'i') \
    X(countTerrainOnPlane, BOTH_BUILDS_CALL(RVA_COUNT_TERRAIN_ON_PLANE), PER_BUILD("-t-0L", "tL"), 'i') \
    X(planeOrderStep, MAC_COPY_CALL(RVA_PLANE_ORDER_STEP, planeOrderStepCopy), "li", 'i') \
    X(planeShiftUnit, MAC_COPY_CALL(RVA_PLANESHIFT_UNIT, planeShiftUnitCopy), "uli", 'v') \
    X(newPortalPair, BOTH_BUILDS_CALL(RVA_NEW_PORTAL_PAIR), "xyxyi", 'v') \
    X(revealPortalExits, HOOKED_CALL(RVA_REVEAL_PORTAL_EXITS, revealPortalExitsCall), "pi", 'i') \
    X(planeRiseToElysium, MAC_COPY_CALL(RVA_PLANE_SPAWN_CHANCE, planeRiseToElysiumCopy), "liin", 'v') \
    X(viewPlane, BOTH_BUILDS_CALL(RVA_VIEW_PLANE), "l", 'v') \
 \
    X(randomTeleport, BOTH_BUILDS_CALL(RVA_RANDOM_TELEPORT), "uqi", PER_BUILD('b', 'v')) \
    X(popHorrors, BOTH_BUILDS_CALL(RVA_POP_HORRORS), "i", 'v') \
    X(removeBadFollowers, MAC_COPY_CALL(RVA_REMOVE_BAD_FOLLOWERS, removeBadFollowersCopy), "", 'v') \
    X(unitPlane, MAC_COPY_CALL(RVA_UNIT_PLANE, unitPlaneCopy), "u", 'i') \
    X(unitFireResistance, HOOKED_CALL(RVA_UNIT_RESISTANCE_1D1280, unitFireResistanceThroughSite), "u", 'i') \
    X(unitColdResistance, BOTH_BUILDS_CALL(RVA_UNIT_COLD_RESISTANCE), "u", 'i') \
    X(unitShockResistance, BOTH_BUILDS_CALL(RVA_UNIT_SHOCK_RESISTANCE), "u", 'i') \
    X(unitPoisonResistance, BOTH_BUILDS_CALL(RVA_UNIT_POISON_RESISTANCE), "u", 'i') \
    X(unitAcidResistance, MAC_COPY_CALL(RVA_UNIT_ACID_RESISTANCE, unitAcidResistanceCopy), "u", 'i') \
    X(unitMorale, BOTH_COPY_CALL(RVA_UNIT_MORALE, unitMoraleThroughSite), "u", 'i') \
    X(unitBattleRank, HOOKED_CALL(RVA_UNIT_BATTLE_RANK, unitBattleRankThroughSite), "u", 'i') \
    X(unitBattleSlowness, MAC_COPY_CALL(RVA_UNIT_BATTLE_SLOWNESS, unitBattleSlownessCopy), "u", 'i') \
    X(unitBattleFast, MAC_COPY_CALL(RVA_UNIT_BATTLE_FAST, unitBattleFastCopy), "u", 'B') \
    X(unitIncapacitated, BOTH_COPY_CALL(RVA_UNIT_INCAPACITATED, unitIncapacitatedThroughSite), "u", 'B') \
    X(unitApPerTurn, BOTH_BUILDS_CALL(RVA_UNIT_SPEED_CLASS), "u", 'i') \
    X(unitFlightType, BOTH_BUILDS_CALL(RVA_UNIT_FLIGHT_KIND), "u", 'k') \
    X(unitHasWaterMove, BOTH_BUILDS_CALL(RVA_UNIT_HAS_WATER_MOVE), "u", 'B') \
    X(unitNoLand, MAC_COPY_CALL(RVA_UNIT_NOLAND, unitNoLandCopy), "u", 'B') \
    X(unitMindless, BOTH_BUILDS_CALL(RVA_UNIT_MINDLESS), "u", 'B') \
    X(unitRegenPercent, BOTH_BUILDS_CALL(RVA_UNIT_REGEN_PERCENT), "u", 'i') \
    X(unitBattleAfflictionCount, MAC_COPY_CALL(RVA_UNIT_AFFLICTION_COUNT, unitAfflictionCountCopy), "u", 'i') \
    X(unitHasSpellAttack, HOOKED_CALL(RVA_UNIT_HAS_SPELL_ATTACK, unitHasSpellAttackHook), "u", 'B') \
    X(unitIsUndead, MAC_COPY_CALL(RVA_UNIT_IS_UNDEAD, unitIsUndeadCopy), "u", 'B') \
    X(unitIsDemon, MAC_COPY_CALL(RVA_UNIT_IS_DEMON, unitIsDemonCopy), "u", 'B') \
    X(unitAbilitySum, MAC_COPY_CALL(RVA_UNIT_ABILITY_SUM, unitAbilitySumCopy), "uai", 'i') \
    X(monsterHasRanged, MAC_COPY_CALL(RVA_MONSTER_HAS_RANGED, monsterHasRangedCopy), "@m", 'B') \
    X(monsterNameType, BOTH_BUILDS_CALL(RVA_MONSTER_NAME_TYPE), "m", 'i') \
    X(commanderLedCount, BOTH_BUILDS_CALL(RVA_COMMANDER_LED_COUNT), "c", 'i') \
    X(commanderApLeft, BOTH_BUILDS_CALL(RVA_COMMANDER_AP_LEFT), "c", 'i') \
    X(commanderMayAct, BOTH_BUILDS_CALL(RVA_COMMANDER_MAY_ACT), "c", 'B') \
    X(armyMaxBurnForest, MAC_COPY_CALL(RVA_ARMY_BURN_VALUE, armyBurnValueCopy), "c", 'i') \
    X(armyAbilityTotal, BOTH_BUILDS_CALL(RVA_ARMY_ABILITY_TOTAL), "caii", 'i') \
    X(itemAbility, MAC_COPY_CALL(RVA_ITEM_ABILITY, itemAbilityCopy), "Ta", 'i') \
    X(itemAbilityNth, BOTH_BUILDS_CALL(RVA_ITEM_ABILITY_NTH), "Tai", 'i') \
    X(countCommanders, MAC_COPY_CALL(RVA_COUNT_FREE_COMMANDERS, countFreeCommandersCopy), "pi", 'i') \
    X(squareHasSeenUnit, MAC_COPY_CALL(RVA_SQUARE_HAS_SEEN_UNIT, squareHasSeenUnitCopy), "pxy", 'B') \
    X(squareSideBattleStrength, BOTH_BUILDS_CALL(RVA_SQUARE_SIDE_STRENGTH), "Pxyi", 'i') \
    X(squareMoveCost, BOTH_COPY_CALL(RVA_SQUARE_MOVE_COST, squareMoveCostThroughSite), "cxyi", 'i') \
    X(unitWeaponRange, BOTH_BUILDS_CALL(RVA_WEAPON_RANGE_FOR), "uiw", 'i') \
    X(unitLovesSquare, BOTH_BUILDS_CALL(RVA_INDEP_LOVED_TERRAIN), "uxy", 'B') \
    X(unitLikesSquare, BOTH_BUILDS_CALL(RVA_INDEP_LIKED_TERRAIN), "uxy", 'B') \
    X(unitHatesSquare, BOTH_BUILDS_CALL(RVA_INDEP_HATED_TERRAIN), "uxy", 'B') \
    X(wandererAt, BOTH_BUILDS_CALL(RVA_WANDERER_AT), "xy", 'B') \
    X(teleportUnit, MAC_COPY_CALL(RVA_TELEPORT_UNIT, teleportUnitCopy), "uxy", 'v') \
    X(addUnitXp, MAC_COPY_CALL(RVA_UNIT_ADD_XP, unitAddXpCopy), "ui", 'v') \
    X(takeItemById, RVA_UNIT_REMOVE_ITEM, "uT", 'i') \
    X(subtractUnitHp, MAC_COPY_CALL(RVA_DAMAGE_UNIT_PLAIN, subtractUnitHpCopy), "ui", 'v') \
    X(setUnitsToHold, MAC_COPY_CALL(RVA_SET_HOLDIT, squareHoldCopy), "pxy", 'i') \
    X(spendAllApAt, BOTH_BUILDS_CALL(RVA_SPEND_ALL_AP_AT), "Pxy", 'v') \
    X(commanderUseItems, HOOKED_CALL(RVA_COMMANDER_USE_ITEMS, commanderUseItemsCall), "c", 'i') \
    X(killUnit, BOTH_COPY_CALL(RVA_KILL_UNIT_999, killUnitCopy), "u", 'v') \
    X(giveItemByName, BOTH_BUILDS_CALL(RVA_GIVE_ITEM_BY_NAME), "us", 'v') \
    X(takeItemByName, BOTH_BUILDS_CALL(RVA_TAKE_ITEM_BY_NAME), "us", 'v') \
    X(giveRandomItem, BOTH_BUILDS_CALL(RVA_GIVE_RANDOM_ITEM), "uiii", 'v') \
 \
    X(moveEnchants, MAC_COPY_CALL(RVA_MOVE_ENCHANTS, moveEnchantsCopy), "xyxy", 'i') \
    X(swapSquareUnits, BOTH_BUILDS_CALL(RVA_LOCATION_SWAP), "xyxy", PER_BUILD('i', 'v')) \
    X(moveGems, MAC_COPY_CALL(RVA_MOVE_GEMS, moveGemsCopy), "xyxy", 'v') \
    X(ritualEffectFirst, MAC_COPY_CALL(RVA_RITUAL_FX_FIRST, ritualEffectFirstCopy), "ra", 'i') \
    X(ritualEffectOr, MAC_COPY_CALL(RVA_RITUAL_FX_FIRST_OR, ritualEffectOrCopy), "rai", 'i') \
    X(ritualPointless, BOTH_BUILDS_CALL(RVA_RITUAL_POINTLESS), "cr", 'B') \
    X(ritualHasValidSeenLocation, HOOKED_CALL(RVA_RITUAL_CASTABLE_ANYWHERE, ritualHasValidSeenLocationCall), "cr", 'B') \
    X(playerBlessingValue, MAC_COPY_CALL(RVA_PLAYER_BLESSING_VALUE, playerBlessingValueCopy), "pa", 'i') \
    X(magicPathWeight, MAC_COPY_CALL(RVA_PATH_STRENGTH_WEIGHT, spellPathWeightCopy), "i", 'i') \
    X(unitPathBonus, HOOKED_CALL(RVA_UNIT_PATH_BONUS, unitPathBonusThroughSite), "ui", 'i') \
    X(unitSpellWeaponLevel, BOTH_BUILDS_CALL(RVA_UNIT_SPELL_WEAPON_LEVEL), "ui", 'i') \
    X(memorizeAllowance, MAC_COPY_CALL(RVA_MEMORIZE_ALLOWANCE, memorizeAllowanceCopy), "ui", 'i') \
    X(findMemorizedSpell, BOTH_BUILDS_CALL(RVA_MEMORIZED_SLOT), "uS", 'i') \
    X(randomSpell, BOTH_BUILDS_CALL(RVA_RANDOM_SPELL), "iii", 'i') \
    X(randomSpellNotKnown, BOTH_BUILDS_CALL(RVA_RANDOM_SPELL_NOT_KNOWN), "uii", 'i') \
    X(countKnownSpells, BOTH_BUILDS_CALL(RVA_COUNT_KNOWN_SPELLS), "uii", 'i') \
    X(countMemorizedSpells, BOTH_BUILDS_CALL(RVA_COUNT_MEMORIZED_SPELLS), "ui", 'i') \
    X(countMemorizedSpellsByDmgType, MAC_COPY_CALL(RVA_COUNT_MEMORIZED_OF_TYPE, countMemorizedOfTypeCopy), "uii", 'i') \
    X(countSpells, MAC_COPY_CALL(RVA_COUNT_SPELLS, countSpellsCopy), "ii", 'i') \
    X(unitFirstMagicPath, BOTH_BUILDS_CALL(RVA_UNIT_FIRST_SPELL_PATH), "u", 'i') \
    X(randomMemorizedSpell, BOTH_BUILDS_CALL(RVA_RANDOM_MEMORIZED_SPELL), "ui", 'i') \
    X(itemCastableSpell, BOTH_BUILDS_CALL(RVA_ITEM_CASTABLE_SPELL), "u", 'i') \
    X(spellUseful, BOTH_BUILDS_CALL(RVA_SPELL_USEFUL), "~!uS-", 'b') \
    X(isSpellAttack, MAC_COPY_CALL(RVA_IS_SPELL_ATTACK, isSpellAttackCopy), "i", 'B') \
    X(findSpell, MAC_COPY_CALL(RVA_FIND_SPELL, findSpellCopy), "s", 'i') \
    X(findRitual, MAC_COPY_CALL(RVA_FIND_RITUAL, findRitualCopy), "si", 'i') \
    X(randomRitual, MAC_COPY_CALL(RVA_RANDOM_RITUAL, randomRitualCopy), "ii", 'i') \
    X(ritualMayLearn, BOTH_BUILDS_CALL(RVA_RITUAL_MAY_LEARN), "cr", 'B') \
    X(commanderKnowsRitual, MAC_COPY_CALL(RVA_COMMANDER_KNOWS_RITUAL, commanderKnowsRitualCopy), "cr", 'B') \
    X(memorizeSpell, BOTH_BUILDS_CALL(RVA_MEMORIZE_SPELL), "uS", 'i') \
    X(unmemorizeSpell, MAC_COPY_CALL(RVA_UNMEMORIZE_SPELL, unmemorizeSpellCopy), "uS", 'i') \
    X(chooseMemorized, BOTH_BUILDS_CALL(RVA_CHOOSE_MEMORIZED), "u", 'v') \
    X(repickMemorized, MAC_COPY_CALL(RVA_UNIT_REPICK_MEMORIZED, repickMemorizedCopy), "u", 'v') \
    X(learnRandomSpell, BOTH_BUILDS_CALL(RVA_LEARN_RANDOM_SPELL), "uii", 'i') \
    X(learnStartSpells, BOTH_BUILDS_CALL(RVA_LEARN_START_SPELLS), "u", 'v') \
    X(commanderLearnRitual, MAC_COPY_CALL(RVA_COMMANDER_LEARN_RITUAL, commanderLearnRitualCopy), "cr", 'i') \
    X(learnLevelRituals, BOTH_BUILDS_CALL(RVA_LEARN_LEVEL_RITUALS), "cii", 'v') \
    X(learnStartRituals, BOTH_BUILDS_CALL(RVA_GET_START_RITUALS), "c", PER_BUILD('i', 'v')) \
    X(removeEnchant, BOTH_BUILDS_CALL(RVA_REMOVE_ENCHANT), "iixy", 'i') \
    X(addPlayerBlessing, HOOKED_CALL(RVA_ADD_PLAYER_BLESSING, addScriptBlessing), "pAii", 'v') \
 \
    X(worldNews, BOTH_BUILDS_CALL(RVA_WORLD_NEWS), "D", 'v') \
    X(killSquare, BOTH_BUILDS_CALL(RVA_EVENT_KILL_SQUARE), "xy", 'v') \
    X(squareShownName, BOTH_BUILDS_CALL(RVA_SQUARE_SHOWN_NAME), "pxy", 'z') \
 \
    X(playerHasCommander, MAC_COPY_CALL(RVA_PLAYER_HAS_COMMANDER, playerHasCommanderCopy), "p", 'B') \
    X(playerHasCitadel, BOTH_BUILDS_CALL(RVA_PLAYER_HAS_CITADEL), "p", 'B') \
    X(playerClassAbility, MAC_COPY_CALL(RVA_PLAYER_CLASS_ABILITY, playerClassAbilityCopy), "pa", 'i') \
    X(canOwnSquare, BOTH_BUILDS_CALL(RVA_CAN_OWN_SQUARE), "Pxy", 'B') \
    X(startPositionsScore, BOTH_BUILDS_CALL(RVA_START_PLACEMENT_SCORE), "ixyO", 'i') \
    X(startLikesFilter, BOTH_BUILDS_CALL(RVA_START_LIKES_FILTER), "pxy", 'B') \
    X(playerIncomeBeforeAiBonus, BOTH_BUILDS_CALL(RVA_PLAYER_INCOME_BY_TYPE), "pi", 'i') \
    X(ironBonusPercent, MAC_COPY_CALL(RVA_IRON_BONUS_PERCENT, ironBonusPercentCopy), "p", 'i') \
    X(goldBonusPercent, MAC_COPY_CALL(RVA_GOLD_BONUS_PERCENT, goldBonusPercentCopy), "p", 'i') \
    X(squareTeamAbilitySum, BOTH_BUILDS_CALL(RVA_SQUARE_TEAM_ABILITY_SUM), "pxya", 'i') \
    X(squarePlayerMaxAbility, BOTH_BUILDS_CALL(RVA_SQUARE_UNITS_ABILITY), "Pxya0", 'i') \
    X(trollForestSpawn, MAC_COPY_CALL(RVA_TROLL_FOREST_SPAWN, trollForestSpawnCopy), "xy", 'v') \
    X(toggleAutoRecruit, MAC_COPY_CALL(RVA_TOGGLE_AUTO_RECRUIT, toggleAutoRecruitCopy), "pxym", 'i') \
    X(unitsTurnToHades, BOTH_BUILDS_CALL(RVA_CHANGE_LOYALTY), "xysi", 'i') \
    X(squareIncome, BOTH_BUILDS_CALL(RVA_SQUARE_INCOME), "pxyi", 'i') \
    X(squareGoldIncome, MAC_COPY_CALL(RVA_SQUARE_GOLD_INCOME, squareGoldIncomeCopy), "pxy", 'i') \
    X(squareLifeforce, MAC_COPY_CALL(RVA_SQUARE_LIFEFORCE_AT, squareLifeforceCopy), "xy", 'i') \
    X(tradeBonusPercent, MAC_COPY_CALL(RVA_TRADE_BONUS_PERCENT, tradeBonusPercentCopy), "p", 'i') \
    X(illusionTerrain, BOTH_BUILDS_CALL(RVA_ILLUSION_TERRAIN), "pxyO", 'i') \
    X(ruinSquare, HOOKED_CALL(RVA_RUIN_SQUARE, ruinSquareOnGround), "pxy", 'v') \
    X(digTunnelSquare, BOTH_BUILDS_CALL(RVA_DIG_TUNNEL_SQUARE), "pxy", PER_BUILD('i', 'v')) \
    X(alterTerrain, BOTH_BUILDS_CALL(RVA_ALTER_TERRAIN), "pxyiii", 'i') \
    X(destroyGateway, MAC_COPY_CALL(RVA_DESTROY_GATEWAY, destroyGatewayCopy), "pxyi", 'i') \
    X(conscription, MAC_COPY_CALL(RVA_CONSCRIPTION, conscriptionCopy), "p", 'v') \
    X(voiceOfElFreeUnits, MAC_COPY_CALL(RVA_PRIEST_FREESPAWN, priestFreespawnCopy), "p", 'v') \
    X(inquisitionSpawn, BOTH_BUILDS_CALL(RVA_INQUISITION_SPAWN), "p", 'v') \
    X(resetIncomeCaches, BOTH_BUILDS_CALL(RVA_RESET_INCOME_CACHES), "", 'v') \
 \
    X(squareIsSky, BOTH_BUILDS_CALL(RVA_SQUARE_IS_SKY), "xy", 'b') \
    X(squareCanBurn, MAC_COPY_CALL(RVA_TERRAIN_BURNABLE_AT, terrainBurnableAtCopy), "xy", 'b') \
    X(terrainRuinForm, BOTH_BUILDS_CALL(RVA_TERRAIN_RUIN_FORM), "t", 'i') \
    X(squareIsSouth, MAC_COPY_CALL(RVA_SQUARE_SOUTH, squareIsSouthCopy), "xy", 'b') \
    X(squareIsNorth, MAC_COPY_CALL(RVA_SQUARE_NORTH, squareIsNorthCopy), "xy", 'b') \
    X(countWaterNear, BOTH_BUILDS_CALL(RVA_COUNT_WATER_NEAR), "xy", 'i') \
    X(countLandNear, BOTH_BUILDS_CALL(RVA_COUNT_LAND_NEAR), "xy", 'i') \
    X(battleDefaultGround, BOTH_BUILDS_CALL(RVA_SQUARE_DEFAULT_GROUND), "xy", 'i') \
    X(squareIsCoast, BOTH_BUILDS_CALL(RVA_SQUARE_IS_COAST), "xy", 'b') \
    X(squareEffectiveTemperature, BOTH_BUILDS_CALL(RVA_SQUARE_EFFECTIVE_TEMP), "xy", 'i') \
    X(swapSquares, HOOKED_CALL(RVA_SWAP_SQUARES, swapSquaresWithGround), "xyxy", PER_BUILD('i', 'v')) \
    X(teleportSquareUnits, MAC_COPY_CALL(RVA_TELEPORT_SQUARE, teleportSquareCopy), "xyxy", 'v') \
 \
    X(unitMayBeOnLand, BOTH_BUILDS_CALL(RVA_UNIT_MAY_BE_ON_LAND), "u", 'b') \
    X(unitMr, HOOKED_CALL(RVA_UNIT_MR, unitMrThroughSite), "u", 'i') \
    X(unitIsHuge, BOTH_BUILDS_CALL(RVA_UNIT_IS_HUGE), "u", 'b') \
    X(unitLifeless, MAC_COPY_CALL(RVA_UNIT_LIFELESS, unitLifelessCopy), "u", 'b') \
    X(unitPrimable, BOTH_BUILDS_CALL(RVA_UNIT_PRIMABLE), "u", 'b') \
    X(removeUnitTempAbility, MAC_COPY_CALL(RVA_UNIT_REMOVE_TEMP_ABILITY, unitRemoveTempAbilityCopy), "ua", 'b') \
    X(releaseInvalidFollowers, BOTH_BUILDS_CALL(RVA_CHECK_FOLLOWER_LINKS), "c", 'v') \
    X(orderBurnForest, BOTH_BUILDS_CALL(RVA_ORDER_BURN_FOREST), PER_BUILD("0c", "c"), 'v') \
    X(orderChopForest, BOTH_BUILDS_CALL(RVA_ORDER_CHOP_FOREST), PER_BUILD("0c", "c"), 'v') \
    X(orderSlaveHunt, BOTH_BUILDS_CALL(RVA_ORDER_SLAVE_HUNT), "c", 'v') \
    X(orderEatVillage, BOTH_BUILDS_CALL(RVA_ORDER_EAT_VILLAGE), "c", 'v') \
    X(useSpecialLocation, BOTH_BUILDS_CALL(RVA_USE_SPECIAL_SITE), "xyc", 'v') \
 \
    X(aiThreatNear, BOTH_COPY_CALL(RVA_AI_THREAT_NEAR, aiThreatNearCopy), "pxyi", 'B') \
    X(aiCountAllyTargetsNear, MAC_COPY_CALL(RVA_AI_COUNT_ALLY_TARGETS_NEAR, aiCountAllyTargetsNearCopy), "pxyci", 'i') \
    X(aiUpdateBattleStrengthMemory, HOOKED_CALL(RVA_AI_UPDATE_STRENGTH_MEMORY, aiUpdateStrengthMemoryCall), "p", 'v') \
    X(aiMakeGuardsAt, BOTH_BUILDS_CALL(RVA_AI_MAKE_GUARDS_AT), "pxyi", 'v') \
    X(aiMakeDefenders, BOTH_COPY_CALL(RVA_AI_MAKE_DEFENDERS, aiMakeDefendersCopy), "p", 'v') \
    X(aiCountTroops, BOTH_BUILDS_CALL(RVA_AI_COUNT_TROOPS), "pxyOOO", 'w') \
    X(aiUnitStays, MAC_COPY_CALL(RVA_AI_UNIT_STAYS, aiUnitStaysCopy), "u", 'B') \
    X(aiNearestTerrain, BOTH_COPY_CALL(RVA_AI_NEAREST_TREQ, aiNearestTreqCopy), "qxyPOO", 'i') \
    X(bestCommanderForAbility, MAC_COPY_CALL(RVA_AI_RITUAL_MASTER, aiRitualMasterCopy), "pa", 'i') \
    X(aiCommanderShipCapacityLeft, BOTH_BUILDS_CALL(RVA_AI_COMMANDER_BOAT_PLACES), "c", 'i') \
    X(aiShipDropCrew, MAC_COPY_CALL(RVA_AI_SHIP_DROP_CREW, aiShipDropCrewCopy), "c", 'B') \
    X(aiTakeShip, MAC_COPY_CALL(RVA_AI_SHIP_TAKE_BOAT, aiShipTakeBoatCopy), "c", 'B') \
    X(aiShipTakeCrew, MAC_COPY_CALL(RVA_AI_SHIP_TAKE_CREW, aiShipTakeCrewCopy), "c", 'B') \
    X(aiArmyShipCapacity, MAC_COPY_CALL(RVA_AI_GROUP_BOAT_TOTAL, aiGroupBoatTotalCopy), "c", 'i') \
    X(aiPortShipTotals, MAC_COPY_CALL(RVA_AI_PORTS_BOAT_TOTALS, aiPortsBoatTotalsCopy), "pO", 'i') \
    X(aiShipsAt, MAC_COPY_CALL(RVA_AI_SHIPS_AT, aiShipsAtCopy), "pxy", 'i') \
    X(aiCountPlanners, MAC_COPY_CALL(RVA_AI_COUNT_PLANNERS, aiCountPlannersCopy), "pr", 'i') \
    X(aiPlanSquareBonus, MAC_COPY_CALL(RVA_AI_PLAN_SQUARE_BONUS, aiPlanSquareBonusCopy), "cxy", 'i') \
    X(aiRedistributeItems, MAC_COPY_CALL(RVA_AI_REDISTRIBUTE_ITEMS, aiRedistributeItemsCopy), "pxy", 'v') \
    X(aiShips, MAC_COPY_CALL(RVA_AI_SHIPS, aiShipsCopy), "c", 'i') \
    X(aiConquerStep, WINDOWS_ONLY_CALL(RVA_AI_CONQUER_STEP), "giOO", 'i') \
    X(aiExploreStep, WINDOWS_ONLY_CALL(RVA_AI_EXPLORE_STEP), "giOO", 'i') \
    X(aiFarExploreStep, BOTH_BUILDS_CALL(RVA_AI_FAR_EXPLORE_STEP), "giOO", 'i') \
    X(aiRallyStep, WINDOWS_ONLY_CALL(RVA_AI_RALLY_STEP), "giOO", 'i') \
    X(aiFriendlyMoveStep, WINDOWS_ONLY_CALL(RVA_AI_FRIENDLY_MOVE_STEP), "giOO", 'i') \
 \
    X(battleUnitAt, BOTH_BUILDS_CALL(RVA_BATTLE_UNIT_AT), "!XY", 'i') \
    X(battleFearAt, MAC_COPY_CALL(RVA_BATTLE_FEAR_AT, battleFearAtCopy), "!XYp", 'i') \
    X(battleLocalLeadership, MAC_COPY_CALL(RVA_BATTLE_LOCAL_LEADERSHIP, battleLocalLeadershipCopy), "!XYp", 'i') \
    X(battleCountRank, BOTH_BUILDS_CALL(RVA_BATTLE_COUNT_RANK), "!pii", 'i') \
    X(battleRemainingSide, MAC_COPY_CALL(RVA_BATTLE_WINNER, battleWinnerCopy), "!", 'i') \
    X(battleLineOfSight, RVA_BATTLE_LINE_OF_SIGHT, "!uu", 'b') \
    X(battleInRange, MAC_COPY_CALL(RVA_BATTLE_IN_RANGE, battleInRangeCopy), "!uuii", 'b') \
    X(battleEnemyAdjacent, RVA_UNIT_IN_CONTACT, "!u", 'B') \
    X(battleCanStand, BOTH_BUILDS_CALL(RVA_BATTLE_CAN_STAND), "!uXYi", 'b') \
    X(battleUnitDistanceSquared, RVA_BATTLE_UNIT_DISTANCE, "!uuO", 'i') \
    X(battleNearestEnemy, RVA_BATTLE_NEAREST_ENEMY, "!uO", 'i') \
    X(battleEnemyExtent, MAC_COPY_CALL(RVA_BATTLE_ENEMY_EXTENT, battleEnemyExtentCopy), "!pOO", 'w') \
    X(battleCellAbilitySum, BOTH_COPY_CALL(RVA_BATTLE_SQUARE_ABILITY, battleSquareAbilityOfUnit), "!ua", 'i') \
    X(battleWallCover, BOTH_BUILDS_CALL(RVA_BATTLE_WALL_COVER), "!ui", 'i') \
    X(battleAdvanceRank, BOTH_BUILDS_CALL(RVA_BATTLE_ADVANCE_RANK), "!u", 'i') \
 \
    X(findUnitAt, BOTH_BUILDS_CALL(RVA_FIND_UNIT_AT), "Pxys", 'i') \
    X(findItemHolderAt, BOTH_BUILDS_CALL(RVA_FIND_ITEM_HOLDER_AT), "Pxys", 'i') \
    X(randomSquareOfTerrain, BOTH_BUILDS_CALL(RVA_RANDOM_SQUARE_OF_TERRAIN), "LqOO", 'i') \
    X(groundFromNeighbors, BOTH_BUILDS_CALL(RVA_GROUND_FROM_NEIGHBOURS), "xy", 'i') \
 \
    X(unitRandomAffliction, BOTH_BUILDS_CALL(RVA_UNIT_RANDOM_AFFLICTION), "u", 'v') \
    X(revealTerrainOnPlane, MAC_COPY_CALL(RVA_REVEAL_TERRAIN_ON_PLANE, revealTerrainOnPlaneCopy), "pLq", 'i') \
    X(nearTerrainSquare, BOTH_BUILDS_CALL(RVA_NEAR_TERRAIN_SQUARE), PER_BUILD("LqxyOO", "lqxyOO"), 'i') \
 \
    X(putRareSquare, MAC_COPY_CALL(RVA_PUT_RARE_SQUARE, putRareSquareCopy), "xy", 'v') \
    X(runSquareSpawnsAndGroveReversion, MAC_COPY_CALL(RVA_GROVE_REVERSION, groveReversionCopy), "xy", 'v') \
    X(revealDisc, BOTH_BUILDS_CALL(RVA_REVEAL_DISC), "pxyfii", 'v') \
    X(setSeenDisc, BOTH_BUILDS_CALL(RVA_SET_SEEN_DISC), "Pxyfi", 'v') \
 \
    X(playSample, BOTH_BUILDS_CALL(RVA_PLAY_SAMPLE), "ii", 'v') \
    X(autoName, BOTH_BUILDS_CALL(RVA_AUTO_NAME), "NZ", 'z') \
    X(confirm, BOTH_BUILDS_CALL(RVA_CONFIRM), PER_BUILD("%D", "%.D"), 'b') \
 \
    X(squareBordersWater, MAC_COPY_CALL(RVA_MAPGEN_SIDE_WATER, squareSideWaterCopy), "xy", 'b') \
    X(squareIsWet, MAC_COPY_CALL(RVA_GEN_SQUARE_IS_WET, squareIsWetCopy), "xy", 'b') \
    X(wetNeighbors, BOTH_BUILDS_CALL(RVA_GEN_WET_NEIGHBOURS), "xy", 'i') \
    X(nearestTerrainDistance, BOTH_BUILDS_CALL(RVA_MAPGEN_NEAREST_TERRAIN), "xyiiii", 'i') \
    X(countTerrainCode, MAC_COPY_CALL(RVA_MAPGEN_COUNT_TERRAIN, countTerrainCodeCopy), "lq", 'i') \
 \
    X(openIncomeDetail, WINDOWS_ONLY_CALL(RVA_INCOME_DETAIL_SCREEN), "~pR", 'v') \
    X(openPlaneInfo, BOTH_BUILDS_CALL(RVA_PLANE_INFO_SCREEN), "~l", 'v') \
    X(openSquareInfo, BOTH_BUILDS_CALL(RVA_SQUARE_INFO), "~hxyi", 'v') \
    X(openCeremonies, MAC_ROUTE_CALL(RVA_CEREMONY_SCREEN, macCeremonyScreen), "~c", 'v') \
    X(openRitualScreen, BOTH_BUILDS_CALL(RVA_RITUAL_SCREEN), "~c", 'v') \
    X(openLibrary, BOTH_BUILDS_CALL(RVA_LIBRARY_SCREEN), "~u", 'v') \
    X(openChopBurn, BOTH_BUILDS_CALL(RVA_CHOP_BURN_SCREEN), PER_BUILD("~", "~^"), 'v') \
    X(openSlaveHunt, BOTH_BUILDS_CALL(RVA_SLAVE_HUNT_SCREEN), PER_BUILD("~", "~^"), 'v') \
    X(openArmyMenu, BOTH_BUILDS_CALL(RVA_ARMY_COMMANDS_MENU), "~c", 'v') \
    X(openWeaponInfo, WINDOWS_ONLY_CALL(RVA_WEAPON_INFO_WINDOW), "~w0", 'v') \
    X(openItemInfo, MAC_ROUTE_CALL(RVA_ITEM_INFO_SCREEN, macItemInfoScreen), "~T", 'v') \
    X(battleStructurePicker, WINDOWS_ONLY_CALL(RVA_MONSTER_PICKER), "~iia", 'i') \
    X(classPicker, BOTH_BUILDS_CALL(RVA_CLASS_PICKER), "@~", 'i') \
    X(countCommandersWithAp, BOTH_BUILDS_CALL(RVA_COUNT_COMMANDERS_WITH_AP), "p", 'i') \
    X(markSelectedCommanderDone, MAC_COPY_CALL(RVA_COMMANDER_SET_DONE, selectedCommanderDoneCopy), "", 'v') \
    X(selectNextCommander, BOTH_BUILDS_CALL(RVA_SELECT_NEXT_COMMANDER), "", 'v') \
    X(selectPrevCommander, WINDOWS_ONLY_CALL(RVA_SELECT_PREV_COMMANDER), "", 'v') \
 \
    X(countUnitsAt, BOTH_BUILDS_CALL(RVA_COUNT_UNITS_AT), "Pxys", 'i') \
    X(countUnits, BOTH_BUILDS_CALL(RVA_COUNT_UNITS), "PLs", 'i') \
    X(nearestUnitAbilityIs, BOTH_COPY_CALL(RVA_NEAREST_UNIT_ABILITY_IS, nearestUnitAbilityIsCopy), "Lxyaii", 'i') \
    X(squareHasTeamArmy, MAC_COPY_CALL(RVA_ARMY_AT_FOR_PLAYER, armyAtForPlayerCopy), "Pxy", 'b') \
    X(commanderFullName, MAC_COPY_CALL(RVA_COMMANDER_THE_NAME, commanderTheName), "c", 'z') \
    X(playerRitualFlags, MAC_COPY_CALL(RVA_PLAYER_RITUAL_FLAGS, playerRitualFlagsCopy), "p", 'i') \
    X(countPlayersWithController, MAC_COPY_CALL(RVA_COUNT_SLOTS_WITH_CONTROLLER, countSlotsWithControllerCopy), "i", 'i') \
    X(findClass, BOTH_BUILDS_CALL(RVA_FIND_CLASS), "s", 'i') \
    X(weaponExtra, MAC_COPY_CALL(RVA_WEAPON_EXTRA, weaponExtraCopy), "wi", 'i') \
    X(afflictionImmune, BOTH_BUILDS_CALL(RVA_AFFLICTION_IMMUNE), "uU", 'b') \
    X(soullessForm, BOTH_BUILDS_CALL(RVA_SOULLESS_FORM), "u", 'i') \
 \
    X(addBenefit, MAC_COPY_CALL(RVA_ADD_BENEFIT, addBenefitCopy), "uU", 'v') \
    X(heroArrival, BOTH_COPY_CALL(RVA_HERO_ARRIVAL, classHeroArrival), "H", 'v') \
    X(cleanSquare, BOTH_BUILDS_CALL(RVA_CLEAN_SQUARE), "xyi", 'v') \
    X(initSquareGems, BOTH_BUILDS_CALL(RVA_INIT_SQUARE_GEMS), "xy", 'v') \
    X(initSquareCorpses, BOTH_BUILDS_CALL(RVA_INIT_SQUARE_CORPSES), "xy", 'v') \
    X(runHatreds, MAC_COPY_CALL(RVA_RUN_HATREDS, runHatredsCopy), "", 'v') \
    X(sandstormCloudUpdate, WINDOWS_ONLY_CALL(RVA_SANDSTORM_CLOUD_UPDATE), "", 'v') \
    X(startTune, BOTH_BUILDS_CALL(RVA_START_TUNE), "ii", 'v') \
    X(numberBox, BOTH_BUILDS_CALL(RVA_NUMBER_BOX), PER_BUILD("D%D", "D%.D"), 'i') \
 \
    X(battleObjectAt, BOTH_BUILDS_CALL(RVA_BATTLE_UNIT_AT_2), "!XY0", 'i') \
    X(battlePathfind, BOTH_BUILDS_CALL(RVA_BATTLE_PATHFIND), "!uXYOO", 'i') \
    X(battleFindStepToEnemy, MAC_COPY_CALL(RVA_BATTLE_KILLER_MOVE, battleKillerMoveCopy), "!uOO", 'i') \
 \
    X(planeIsReachable, MAC_COPY_CALL(RVA_PLANE_IS_REACHABLE, planeIsReachableCopy), "lxy", 'B') \
    X(destroyEnchantsAt, BOTH_BUILDS_CALL(RVA_ENCHANTS_DESTROYED_AT), "pxy", 'v') \
    X(stormSpawn, MAC_COPY_CALL(RVA_STORM_SPAWN, stormSpawnCopy), "xy", 'v') \
    X(wildSpawn, MAC_COPY_CALL(RVA_WILD_SPAWN, wildSpawnCopy), "xy", 'v') \
    X(revelsSpawn, MAC_COPY_CALL(RVA_REVELS_SPAWN, revelsSpawnCopy), "xy", 'v') \
    X(forestShepherdSpawn, MAC_COPY_CALL(RVA_FOREST_SHEPHERD_SPAWN, forestShepherdSpawnCopy), "xy", 'v') \
 \
    X(setSquareOwner, MAC_COPY_CALL(RVA_SQUARE_SET_OWNER, setSquareOwnerCopy), "xyp", 'v') \
    X(findAfflictedUnitAt, BOTH_BUILDS_CALL(RVA_FIND_AFFLICTED_UNIT_AT), "PxyiUU", 'i') \
    X(classAbilityNth, BOTH_BUILDS_CALL(RVA_CLASS_ABILITY_NTH), "Cai", 'i') \
    X(countSideUnits, MAC_COPY_CALL(RVA_COUNT_SIDE_UNITS, countSideUnitsCopy), "pxy", 'i') \
    X(soleHumanPlayer, BOTH_BUILDS_CALL(RVA_BEFORE_GAME_START), "", 'i') \

