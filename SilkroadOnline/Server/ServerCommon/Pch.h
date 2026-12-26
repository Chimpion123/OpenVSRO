#pragma once

// The precompiled header of the ServerCommon sources that SR_ShardManager and SR_GameServer share
// (targets.py): BSLib\Pch.h and the headers most of them include. A source still includes what it
// uses (PCH=0 and CI check that).
#include "BSLib/Pch.h"

#include "ServerCommon/ReferenceData.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RefDataObj.h"
