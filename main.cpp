#include <algorithm>
#include <cstdint>
#include <mod/amlmod.h>
#include <mod/logger.h>
#include <mod/config.h>
#include <aml-psdk/game_sa/Events.h>
#include <aml-psdk/game_sa/entity/PlayerPed.h>
#include <aml-psdk/game_sa/other/Wanted.h>
#include <aml-psdk/game_sa/base/Timer.h>

NEEDGAME(com.rockstargames.gtasa)
MYMODCFGNAME(net.owendisifredicia.healthregen, Health Regen, 1.1, Owen, HealthRegen)

namespace {
struct RegenSettings {
    bool enabled = true;
    float healthPerSecond = 2.0f;
    uint32_t damageDelayMs = 7000;
    bool whileFighting = false;
    uint32_t combatCooldownMs = 4000;
    uint32_t maxFrameDeltaMs = 1000;
    bool inVehicle = true;
    bool whileWanted = true;
    float maxHealth = 0.0f;
    bool allowOverheal = false;
} g_settings;

uint32_t g_lastFrameTime = 0;
uint32_t g_lastCombatTime = 0;
bool g_hasCombatActivity = false;

uint32_t GameTime() { return CTimer::GetTimeMS(); }

void LoadSettings() {
    cfg->Init();
    g_settings.enabled = cfg->GetBool("Enabled", true, "General");
    g_settings.healthPerSecond = cfg->GetFloat("RegenPerSecond", 2.0f, "Regeneration");
    g_settings.damageDelayMs = static_cast<uint32_t>(std::max(0, cfg->GetInt("RegenDelayMs", 7000, "Regeneration")));
    g_settings.whileFighting = cfg->GetBool("RegenWhileFighting", false, "Conditions");
    g_settings.combatCooldownMs = static_cast<uint32_t>(std::max(0, cfg->GetInt("CombatCooldownMs", 4000, "Conditions")));
    g_settings.maxFrameDeltaMs = static_cast<uint32_t>(std::max(0, std::min(cfg->GetInt("MaxFrameDeltaMs", 1000, "Performance"), 10000)));
    g_settings.inVehicle = cfg->GetBool("RegenWhileInVehicle", true, "Conditions");
    g_settings.whileWanted = cfg->GetBool("RegenWhileWanted", true, "Conditions");
    g_settings.maxHealth = cfg->GetFloat("MaxHealth", 0.0f, "Health");
    g_settings.allowOverheal = cfg->GetBool("AllowOverheal", false, "Health");

    g_settings.healthPerSecond = std::max(0.0f, std::min(g_settings.healthPerSecond, 1000.0f));
    g_settings.maxHealth = std::max(0.0f, std::min(g_settings.maxHealth, 10000.0f));
    cfg->Save();
    logger->Info("Config loaded: enabled=%d rate=%.2f delay=%u combat=%d/%u vehicle=%d wanted=%d maxHP=%.1f overheal=%d",
        g_settings.enabled, g_settings.healthPerSecond, g_settings.damageDelayMs,
        g_settings.whileFighting, g_settings.combatCooldownMs, g_settings.inVehicle,
        g_settings.whileWanted, g_settings.maxHealth, g_settings.allowOverheal);
}

void MarkPlayerCombat(CEntity* owner) {
    CPlayerPed* player = FindPlayerPed(-1);
    if (player && owner == static_cast<CEntity*>(player)) {
        g_lastCombatTime = GameTime();
        g_hasCombatActivity = true;
    }
}

void ProcessHealthRegen() {
    const uint32_t now = GameTime();
    uint32_t elapsedMs = now - g_lastFrameTime;
    g_lastFrameTime = now;
    // Prevent a long frame stall from granting a large one-frame HP burst.
    if (g_settings.maxFrameDeltaMs > 0 && elapsedMs > g_settings.maxFrameDeltaMs)
        elapsedMs = g_settings.maxFrameDeltaMs;
    if (!g_settings.enabled || elapsedMs == 0) return;

    CPlayerPed* player = FindPlayerPed(-1);
    if (!player || !player->IsAlive()) return;
    if (!g_settings.inVehicle && player->m_pVehicle) return;

    if (!g_settings.whileWanted) {
        CWanted* wanted = FindPlayerWanted(-1);
        if (wanted && wanted->GetWantedLevel() != WANTED_CLEAN) return;
    }

    if (g_settings.damageDelayMs > 0 &&
        (now - player->m_nLastDamagedTime) < g_settings.damageDelayMs) return;

    if (!g_settings.whileFighting && g_hasCombatActivity &&
        (now - g_lastCombatTime) < g_settings.combatCooldownMs) return;

    const float nativeMax = player->GetMaxHealth();
    const float targetMax = (g_settings.maxHealth > 0.0f)
        ? (g_settings.allowOverheal ? g_settings.maxHealth : std::min(nativeMax, g_settings.maxHealth))
        : nativeMax;
    const float currentHealth = player->GetHealth();
    if (targetMax <= 0.0f || currentHealth >= targetMax || g_settings.healthPerSecond <= 0.0f) return;

    const float amount = g_settings.healthPerSecond * (static_cast<float>(elapsedMs) / 1000.0f);
    player->SetHealth(std::min(targetMax, currentHealth + amount));
}
}

ON_MOD_LOAD() {
    logger->SetTag("Health Regen");
    LoadSettings();

    const uint32_t now = GameTime();
    g_lastFrameTime = now;
    g_lastCombatTime = now;
    g_hasCombatActivity = false;

    Events::weaponFireEvent += [](CWeapon*, CEntity* owner, CVector*, CVector*, CEntity*, CVector*, CVector*) {
        MarkPlayerCombat(owner);
    };
    Events::pedDamageResponseEvent += [](CPedDamageResponseCalculator*, CPed* ped, CPedDamageResponse&, bool) {
        CPlayerPed* player = FindPlayerPed(-1);
        if (player && ped == static_cast<CPed*>(player)) {
            g_lastCombatTime = GameTime();
            g_hasCombatActivity = true;
        }
    };
    Events::userPauseEvent += []() { g_lastFrameTime = GameTime(); };
    Events::userResumeEvent += []() { g_lastFrameTime = GameTime(); };
    Events::gameProcessEvent += []() { ProcessHealthRegen(); };
    logger->Info("Health Regen loaded.");
}
