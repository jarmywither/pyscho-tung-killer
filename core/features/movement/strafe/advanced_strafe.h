#pragma once
// advanced autostrafe (autostrafe type 1, air strafer + air stuck): decided on a cmd's first pass
// (PlanStrafe), written on every pass (RunLast -> EmitStrafe).
class CUserCmd;
namespace AirStuckVars
{
// The normal mode was removed; air strafe now always uses the advanced planner.
inline constexpr int Type = 1;
}
namespace AdvancedStrafe
{
void Plan(CUserCmd* pCommand);
bool Emit(CUserCmd* pCommand);
void Reset();
}
