#pragma once
#include <vector>
#include <array>
#include <cstdint>
#include <chrono>
#include <algorithm>
#include <cmath>
#include <cstring>
#include "Memory.h"
#include "Math.h"
#include "Offsets.h"
#include "Settings.h"

inline uintptr_t ResolveEntityHandle(Memory &mem, uintptr_t list, uint32_t handle)
{
    if (!list || !handle || handle == 0xFFFFFFFFu)
        return 0;
    uintptr_t entry{};
    if (!mem.TryRead(list + 8 * ((handle & 0x7FFFu) >> 9) + 16, entry) || !entry)
        return 0;
    uintptr_t entity{};
    mem.TryRead(entry + 112 * (handle & 0x1FFu), entity);
    return entity;
}

struct Entity
{
    uintptr_t controller{}, pawn{}, boneArrayAddr{};
    int health{}, previousHealth{}, team{}, armor{};
    float displayedHealth{};
    bool healthInitialized{}, bonesValid{};
    unsigned long long boneMs{};
    Vector3 headPos{};
    unsigned long long headMs{};
    bool headValid{};
    Vector3 position{}, boneOrigin{}, velocity{};
    std::array<Vector3, 74> bones{};
    std::array<char, 32> name{};
    uint16_t weaponId{};

    void Update(Memory &mem, uintptr_t entityList, bool readBones, bool readWeapon = true, bool headOnly = false)
    {
        if (!pawn)
            return;
        // 1 leitura cobre health(0x34C) + lifeState(0x354) + team(0x3E7)
        std::uint8_t blob[0xC0]{};
        if (mem.TryReadRaw(pawn + 0x340, blob, sizeof(blob)))
        {
            int newHealth{};
            std::memcpy(&newHealth, blob + (0x34C - 0x340), 4);
            previousHealth = health;
            health = std::clamp(newHealth, 0, 100);
            if (!healthInitialized)
            {
                displayedHealth = static_cast<float>(health);
                healthInitialized = true;
            }
            else if (displayedHealth > health)
                displayedHealth += (static_cast<float>(health) - displayedHealth) * 0.12f;
            else
                displayedHealth = static_cast<float>(health);
            team = static_cast<int>(blob[0x3E7 - 0x340]);
        }
        Vector3 newPosition{};
        if (mem.TryRead(pawn + m_vOldOrigin, newPosition) && std::isfinite(newPosition.x) && std::isfinite(newPosition.y) && std::isfinite(newPosition.z))
            position = newPosition;

        Vector3 newVelocity{};
        if (mem.TryRead(pawn + m_vecAbsVelocity, newVelocity) &&
            std::isfinite(newVelocity.x) && std::isfinite(newVelocity.y) && std::isfinite(newVelocity.z))
            velocity = newVelocity;

        int newArmor{};
        if (Settings::Visuals::armor && mem.TryRead(pawn + m_ArmorValue, newArmor))
            armor = std::clamp(newArmor, 0, 100);

        if (controller && !name[0])
        {
            std::array<char, 32> temp{};
            if (mem.TryReadRaw(controller + m_iszPlayerName, temp.data(), temp.size() - 1))
            {
                temp.back() = 0;
                for (char &ch : temp)
                {
                    if (!ch)
                        break;
                    unsigned char c = static_cast<unsigned char>(ch);
                    if (c < 32 || c > 126)
                        ch = '?';
                }
                name = temp;
            }
        }

        weaponId = 0;
        if (readWeapon)
        {
            uintptr_t services{};
            if (entityList && mem.TryRead(pawn + m_pWeaponServices, services) && services)
            {
                uint32_t activeHandle{};
                if (mem.TryRead(services + m_hActiveWeapon, activeHandle))
                {
                    uintptr_t weapon = ResolveEntityHandle(mem, entityList, activeHandle);
                    if (weapon)
                        mem.TryRead(weapon + m_AttributeManager + m_Item + m_iItemDefinitionIndex, weaponId);
                }
            }
        }

        if (readBones)
        {
            bool boneOk = false;
            uintptr_t sceneNode{}, boneArray{};
            if (mem.TryRead(pawn + m_pGameSceneNode, sceneNode) && sceneNode && mem.TryRead(sceneNode + m_boneArray, boneArray) && boneArray)
            {
                // cabeça sempre lida direto: a mira não depende de o blob de 74
                // ossos passar. Se o blob falha, a mira continua na cabeça.
                Vector3 head{};
                if (mem.TryRead(boneArray + 6 * 32, head) &&
                    std::isfinite(head.x) && std::isfinite(head.y) && std::isfinite(head.z) &&
                    (head.x != 0 || head.y != 0 || head.z != 0))
                {
                    headPos = head;
                    headMs = GetTickCount64();
                    headValid = true;
                    boneArrayAddr = boneArray;
                }

                if (headOnly)
                {
                    if (headValid)
                    {
                        bones[6] = headPos;
                        boneOrigin = position;
                        boneOk = true;
                    }
                }
                else
                {
                struct BoneRaw
                {
                    float x, y, z;
                    std::uint8_t pad[20];
                };
                std::array<BoneRaw, 74> raw{};
                if (mem.TryReadRaw(boneArray, raw.data(), sizeof(raw)))
                {
                    bool good = true;
                    std::array<Vector3, 74> candidate{};
                    for (std::size_t i = 0; i < raw.size(); ++i)
                    {
                        if (!std::isfinite(raw[i].x) || !std::isfinite(raw[i].y) || !std::isfinite(raw[i].z))
                        {
                            good = false;
                            break;
                        }
                        candidate[i] = {raw[i].x, raw[i].y, raw[i].z};
                    }
                    if (good)
                    {
                        bones = candidate;
                        boneOrigin = position;
                        boneArrayAddr = boneArray;
                        boneOk = true;
                    }
                }
                } // else (full bones)
            }
            // leitura falhou: não deixa osso velho pendurado com origem nova.
            // Aguenta 60ms de falha pra não piscar a silhueta a cada tick perdido.
            if (!boneOk)
            {
                if (boneMs == 0 || GetTickCount64() - boneMs > 60)
                {
                    bonesValid = false;
                    if (!headValid || GetTickCount64() - headMs > 60)
                        boneArrayAddr = 0;
                }
            }
            else
            {
                bonesValid = true;
                boneMs = GetTickCount64();
            }
        }
        else
            bonesValid = false;
    }
};

class EntityList
{
private:
    std::vector<Entity> entities;
    std::chrono::steady_clock::time_point lastCache{};
    uintptr_t localPawn{}, listBase{};
    int localTeam{}, localSlot{};
    const std::chrono::milliseconds cacheInterval{500};

public:
    void Cache(Memory &mem)
    {
        auto now = std::chrono::steady_clock::now();
        if (lastCache.time_since_epoch().count() && now - lastCache < cacheInterval)
            return;
        lastCache = now;

        uintptr_t list{};
        if (!mem.TryRead(mem.client + dwEntityList, list) || !list)
            return;
        listBase = list;
        mem.TryRead(mem.client + dwLocalPlayerPawn, localPawn);
        uint8_t teamByte{};
        if (localPawn && mem.TryRead(localPawn + m_iTeamNum, teamByte))
            localTeam = static_cast<int>(teamByte);
        else
            localTeam = 0;

        std::vector<Entity> fresh;
        fresh.reserve(64);
        for (int i = 1; i <= 64; ++i)
        {
            uintptr_t entry{};
            if (!mem.TryRead(list + 8 * ((i & 0x7FFF) >> 9) + 16, entry) || !entry)
                continue;
            uintptr_t controller{};
            if (!mem.TryRead(entry + 112 * (i & 0x1FF), controller) || !controller)
                continue;
            uint32_t handle{};
            if (!mem.TryRead(controller + m_hPlayerPawn, handle))
                continue;
            uintptr_t pawn = ResolveEntityHandle(mem, list, handle);
            if (!pawn)
                continue;
            if (pawn == localPawn)
            {
                localSlot = i; // meu indice (bit do spotted = slot-1)
                continue;
            }

            Entity e{};
            e.controller = controller;
            e.pawn = pawn;
            uint8_t entityTeam{};
            if (mem.TryRead(pawn + m_iTeamNum, entityTeam))
                e.team = static_cast<int>(entityTeam);
            auto old = std::find_if(entities.begin(), entities.end(), [pawn](const Entity &x)
                                    { return x.pawn == pawn; });
            if (old != entities.end())
            {
                e = *old;
                e.controller = controller;
                e.pawn = pawn;
                e.team = entityTeam ? static_cast<int>(entityTeam) : old->team;
            }
            fresh.push_back(e);
        }
        entities.swap(fresh);
    }

    int LocalTeam() const { return localTeam; }
    int LocalSlot() const { return localSlot; }
    uintptr_t LocalPawn() const { return localPawn; }
    uintptr_t ListBase() const { return listBase; }
    std::vector<Entity> &Get() { return entities; }
    const std::vector<Entity> &Get() const { return entities; }
};
