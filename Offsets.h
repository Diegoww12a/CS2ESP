#pragma once
#include <cstddef>

// client.dll globals - cs2-dumper 2026-11-24 17:33:37 UTC
constexpr std::ptrdiff_t dwCSGOInput = 0x2574560;
constexpr std::ptrdiff_t dwEntityList = 0x27145B0;
constexpr std::ptrdiff_t dwGameEntitySystem = 0x27145B0;
constexpr std::ptrdiff_t dwGameEntitySystem_highestEntityIndex = 0x2120;
constexpr std::ptrdiff_t dwGameRules = 0x255E3F8;
constexpr std::ptrdiff_t dwGlobalVars = 0x222AAD0;
constexpr std::ptrdiff_t dwGlowManager = 0x255B110;
constexpr std::ptrdiff_t dwLocalPlayerController = 0x2536300;
constexpr std::ptrdiff_t dwLocalPlayerPawn = 0x255EAB8;
constexpr std::ptrdiff_t dwPlantedC4 = 0x24C4F68;
constexpr std::ptrdiff_t dwPrediction = 0x255E9C0;
constexpr std::ptrdiff_t dwSensitivity = 0x255BBC8;
constexpr std::ptrdiff_t dwSensitivity_sensitivity = 0x58;
constexpr std::ptrdiff_t dwViewAngles = 0x2574BE8;
constexpr std::ptrdiff_t dwViewMatrix = 0x25643D0;
constexpr std::ptrdiff_t dwViewRender = 0x2564D98;
constexpr std::ptrdiff_t dwWeaponC4 = 0x24C2C00;

// Schema member offsets (client.dll) from the same dump.
// Classe de origem anotada em cada campo.
constexpr std::ptrdiff_t m_iHealth = 0x34C;          // C_BaseEntity
constexpr std::ptrdiff_t m_vOldOrigin = 0x14A4;      // C_BasePlayerPawn
constexpr std::ptrdiff_t m_hPlayerPawn = 0x92C;      // CCSPlayerController
constexpr std::ptrdiff_t m_iTeamNum = 0x3E7;         // C_BaseEntity
constexpr std::ptrdiff_t m_vecAbsVelocity = 0x3F8;   // C_BaseEntity
constexpr std::ptrdiff_t m_iszPlayerName = 0x6FC;    // CBasePlayerController
constexpr std::ptrdiff_t m_ArmorValue = 0x1F00;      // C_CSPlayerPawn
constexpr std::ptrdiff_t m_pWeaponServices = 0x12F0; // C_BasePlayerPawn
constexpr std::ptrdiff_t m_hActiveWeapon = 0x60;     // CPlayer_WeaponServices
constexpr std::ptrdiff_t m_pGameSceneNode = 0x330;   // C_BaseEntity
constexpr std::ptrdiff_t m_boneArray = 0x1C0;        // CSkeletonInstance::m_modelState (0x140) + 0x80
constexpr std::ptrdiff_t m_AttributeManager = 0x1290; // C_EconEntity
constexpr std::ptrdiff_t m_Item = 0x50;              // C_AttributeContainer
constexpr std::ptrdiff_t m_iItemDefinitionIndex = 0x1BA; // C_EconItemView

// === ADICIONADOS PARA AIMBOT (WinHacker) ===
// Posição dos pés (origem) do jogador — relativo ao CGameSceneNode
constexpr std::ptrdiff_t m_vecOrigin = 0x80;         // CGameSceneNode::m_vecOrigin
// Altura dos olhos em relação à origem (para mirar na cabeça)
constexpr std::ptrdiff_t m_vecViewOffset = 0xF60;    // C_BaseModelEntity
constexpr std::ptrdiff_t m_vecAbsOrigin = 0xC8;      // CGameSceneNode::m_vecAbsOrigin
// Ângulo de recuo da arma (para RCS - Recoil Control System)
constexpr std::ptrdiff_t m_pAimPunchServices = 0x1598; // C_CSPlayerPawn
constexpr std::ptrdiff_t m_predictableBaseAngle = 0x50;   // CCSPlayer_AimPunchServices
constexpr std::ptrdiff_t m_unpredictableBaseAngle = 0xA4; // CCSPlayer_AimPunchServices
// C_BasePlayerPawn → ponteiro para CPlayer_CameraServices
constexpr std::ptrdiff_t m_pCameraServices = 0x1328; // C_BasePlayerPawn

// CPlayer_CameraServices → view punch (dentro do componente)
constexpr std::ptrdiff_t m_vecCsViewPunchAngle = 0x48; // CPlayer_CameraServices

constexpr std::ptrdiff_t m_iShotsFired = 0x1EE8;        // C_CSPlayerPawn
constexpr std::ptrdiff_t m_entitySpottedState = 0x1EB8; // C_CSPlayerPawn
constexpr std::ptrdiff_t m_iIDEntIndex = 0x370C;        // C_CSPlayerPawn (crosshair target, CEntityIndex)
// Estado de vida (0 = vivo, 1 = morto)
constexpr std::ptrdiff_t m_lifeState = 0x354;           // C_BaseEntity
