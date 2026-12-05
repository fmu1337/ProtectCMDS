#ifndef _GAMEPACKETFIX_H_
#define _GAMEPACKETFIX_H_

#include "ifix.h"

class CGamePacketFix : public IFix {
	public:
		void Load();
		void Unload();
		// false: bad net data drops the packet and is reported, the client stays connected
		void SetOverflowKick(bool bKick);
};

#endif