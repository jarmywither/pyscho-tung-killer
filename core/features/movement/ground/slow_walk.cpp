#include "../shared/feature_api.h"
#include "../shared/trick_common.h"
#include "../../../config/variables.h"

namespace MovementInternal
{
	// defined in shared/weapon_speed.cpp
	float WeaponMaxSpeed(float servicesMax);

	void SlowWalk(CUserCmd* pCommand, const PreState& pre)
	{
		if (!GET_VARIABLE(g_variables.m_mv_slow_walk, bool) || !BindActive(g_variables.m_mv_slow_walk_key))
			return;

		if (!pre.OnGround)
			return;

		CBaseUserCmdPB* pBase = pCommand->CSGOUserCmd.BaseUserCmd;
		const float forwardMove = pBase->ForwardMove;
		const float sideMove = pBase->SideMove;

		if (forwardMove == 0.f && sideMove == 0.f)
			return;

		const float targetRatio = GET_VARIABLE(g_variables.m_mv_slow_walk_speed, float) / 100.f;
		const float moveLength = std::sqrtf(forwardMove * forwardMove + sideMove * sideMove);

		if (moveLength < 0.001f)
			return;

		const float scaled = std::fminf(moveLength, targetRatio);
		FeatureMove(pCommand, (forwardMove / moveLength) * scaled, (sideMove / moveLength) * scaled, true);

		// the game's movement on the slower push: a tick that still ends over the cap (held keys can push full) coasts, no keys
		const float target = WeaponMaxSpeed(pre.MaxSpeed) * targetRatio;
		SortSubtickSteps(pCommand);
		TrialPlayer start, after;
		const bool tried = TrialTick(pCommand, start, after);
		const float afterSpeed = tried ? Speed2D(after.Velocity) : -1.f;
		const bool coast = tried && afterSpeed > target + 1.f;
		if (coast)
		{
			FeatureMove(pCommand, 0.f, 0.f, true);
			DropRecorded(pCommand, MOVE_KEYS, false);
		}

		static ULONGLONG lastLog = 0;
		if (LogEvery(lastLog, 1000))
			MESSAGE_INFO("[ground] slow walk: cmd %u move %.2f/%.2f -> %.2f/%.2f (%.0f%%), speed %.1f, trial after %.1f cap %.1f%s",
				pCommand->CommandNumber, forwardMove, sideMove, (forwardMove / moveLength) * scaled, (sideMove / moveLength) * scaled, targetRatio * 100.f,
				Speed2D(pre.Velocity), afterSpeed, target, coast ? ": coast" : tried ? "" : " (no trial)");
	}
}
