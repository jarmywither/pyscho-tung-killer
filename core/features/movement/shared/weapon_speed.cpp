#include "../shared/feature_api.h"
#include "../shared/trick_common.h"
#include "../../../config/variables.h"

namespace MovementInternal
{
	// the active weapon's VData m_flMaxSpeed[m_weaponMode], capped by the services' m_flMaxspeed
	float WeaponMaxSpeed(float servicesMax)
	{
		using TrickCore::Field;
		using TrickCore::Read;
		const uintptr_t pawn = reinterpret_cast<uintptr_t>(Globals::LocalPlayerPawn);
		const uint32_t subclass = Field("C_BaseEntity", "m_nSubclassID"), modeOffset = Field("C_CSWeaponBase", "m_weaponMode");
		const uint32_t speeds = Field("CCSWeaponBaseVData", "m_flMaxSpeed");
		const uintptr_t services = pawn ? Read<uintptr_t>(pawn, Field("C_BasePlayerPawn", "m_pWeaponServices"), 0) : 0;
		if (!services || !subclass || !modeOffset || !speeds)
			return servicesMax;

		C_BaseEntity* pWeapon = EntitySystem::GetEntityByHandle(C_BaseHandle(Read<uint32_t>(services, Field("CPlayer_WeaponServices", "m_hActiveWeapon"), 0xFFFFFFFFu)));
		if (!pWeapon)
			return servicesMax;

		const uintptr_t weapon = reinterpret_cast<uintptr_t>(pWeapon);
		const uintptr_t data = Read<uintptr_t>(weapon + subclass, 8, 0);
		const int mode = Read<int>(weapon, modeOffset, -1);
		const float speed = data && (mode == 0 || mode == 1) ? Read<float>(data, speeds + 4 * static_cast<uint32_t>(mode), 0.f) : 0.f;
		return speed > 1.f && speed < servicesMax ? speed : servicesMax;
	}
}

