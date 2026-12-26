#include "AEConfig.h"
#include "AE_EffectVers.h"
resource 'PiPL' (16000) {
	{
		Kind { AEEffect },
		Name { "OpenEmulation" },
		Category { "OpenEmulation" },
		CodeWin64X86 { "EffectMain" },
		AE_PiPL_Version { 2, 0 },
		AE_Effect_Spec_Version { PF_PLUG_IN_VERSION, PF_PLUG_IN_SUBVERS },
		AE_Effect_Version { 196609 },
		AE_Effect_Info_Flags { 0 },
		AE_Effect_Global_OutFlags { 0x4 },
		AE_Effect_Global_OutFlags_2 { 0x8000000 },
		AE_Effect_Match_Name { "OpenEmulsion Film" },  /* internal id from an earlier name: never change it, saved projects depend on it */
		AE_Reserved_Info { 0 }
	}
};
