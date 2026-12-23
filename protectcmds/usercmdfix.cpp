#include <cmath>

#include <CDetour/detours.h>
#include <helpers/symbolmanager.h>

#include "usercmdfix.h"

extern char g_cPrefix[];
extern CGlobalVars* g_pGlobals;

// CUserCmd as laid out by the stock CS:S v34 server_i486.so: ReadUsercmd and the copy loop in
// CBasePlayer::ProcessUsercmds use these offsets and a 0x40 byte stride.
struct UserCmdV34 {
	void *vtable;
	int command_number;
	int tick_count;
	float viewangles[3];
	float move[3]; // forward, side, up
	int buttons;
	unsigned char impulse;
	int weaponselect;
	int weaponsubtype;
	int random_seed;
	short mousedx;
	short mousedy;
	bool hasbeenpredicted;
};
static_assert(sizeof(UserCmdV34) == 0x40, "CUserCmd stride");

#define MAX_MOVE 1000.0f

CDetour *g_pProcessUsercmdsDetour = nullptr;
static float s_fNextLog = 0.0f;

DETOUR_DECL_MEMBER5(ProcessUsercmds, void, UserCmdV34 *, cmds, int, numcmds, int, totalcmds, int, dropped_packets, bool, paused) {
	int iFixed = 0;

	for (int i = 0; i < totalcmds; i++) {
		for (int j = 0; j < 3; j++) {
			if (!std::isfinite(cmds[i].viewangles[j])) {
				cmds[i].viewangles[j] = 0.0f;
				iFixed++;
			}
			// cl_forwardspeed and friends are not cheat cvars, so a finite big value is limited, not dropped
			if (!std::isfinite(cmds[i].move[j])) {
				cmds[i].move[j] = 0.0f;
				iFixed++;
			}
			else if (std::fabs(cmds[i].move[j]) > MAX_MOVE) {
				cmds[i].move[j] = std::copysign(MAX_MOVE, cmds[i].move[j]);
				iFixed++;
			}
		}
	}

	// curtime restarts on map change, hence the second condition
	if (iFixed && (g_pGlobals->curtime >= s_fNextLog || s_fNextLog > g_pGlobals->curtime + 1.0f)) {
		ConMsg(0, "%s fixed %d bad usercmd values\n", g_cPrefix, iFixed);
		s_fNextLog = g_pGlobals->curtime + 1.0f;
	}

	DETOUR_MEMBER_CALL(ProcessUsercmds)(cmds, numcmds, totalcmds, dropped_packets, paused);
}

void CUsercmdFix::Load() {
	if (!g_pProcessUsercmdsDetour) {
		void *pAddrFunc = g_pSymbolManager->Resolve(ESymbolModule::SERVER, "_ZN11CBasePlayer15ProcessUsercmdsEP8CUserCmdiiib");
		if (pAddrFunc) g_pProcessUsercmdsDetour = DETOUR_CREATE_MEMBER(ProcessUsercmds, pAddrFunc);
		if (g_pProcessUsercmdsDetour) g_pProcessUsercmdsDetour->EnableDetour();
		else g_pSM->LogError(myself, "Failed to setup CBasePlayer::ProcessUsercmds detour");
	}
}

void CUsercmdFix::Unload() {
	if (g_pProcessUsercmdsDetour) {
		g_pProcessUsercmdsDetour->Destroy();
		g_pProcessUsercmdsDetour = nullptr;
	}
}
