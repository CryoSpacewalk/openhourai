// Safeguard checks, click redirection (aimbot), and per-frame world object pass.
#pragma once

#include "byond/byond_types.h"
#include "byond/wrapper.h"

enum class SafeguardStatus { Allowed, Flagged, LowHealth, Blocked };

bool            SafeguardBlocks();
bool            SafeguardAllows(Cid r);
bool            SafeguardBlocksTarget(Wrapper* w);
SafeguardStatus CheckSafeguard(Cid r);

void RememberClick(ClickEvent* e);

bool               RedirectClick(int x, int y, bool timed, unsigned char mods, unsigned long long exempt);
unsigned long long PickAimbotTarget(unsigned long long exempt);

void BuildFrameObjects();
void FramePass();
