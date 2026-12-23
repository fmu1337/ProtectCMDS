#ifndef _USERCMDFIX_H_
#define _USERCMDFIX_H_

#include "ifix.h"

class CUsercmdFix : public IFix {
	public:
		void Load();
		void Unload();
};

#endif
