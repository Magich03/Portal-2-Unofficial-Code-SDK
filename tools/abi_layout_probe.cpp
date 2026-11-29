// These are measured 2014 Windows PDB sizes, not guessed padding targets.
// A failing assertion means the corresponding header needs a real layout port.
#include "cbase.h"
#include "view_shared.h"
#include "usercmd.h"
static_assert(sizeof(void*) == 4, "Portal 2 target must be Win32");
static_assert(sizeof(CGlobalVarsBase) == 60, "CGlobalVarsBase differs from Portal 2 PDB");
static_assert(sizeof(CGlobalVars) == 92, "CGlobalVars differs from Portal 2 PDB");
static_assert(sizeof(CViewSetup) == 260, "CViewSetup differs from Portal 2 PDB");
static_assert(sizeof(CUserCmd) == 96, "CUserCmd differs from Portal 2 PDB");

#include <stddef.h>
static_assert(offsetof(CViewSetup, x) == 0, "CViewSetup::x offset differs from PDB");
static_assert(offsetof(CViewSetup, m_nUnscaledX) == 4, "CViewSetup::m_nUnscaledX offset differs from PDB");
static_assert(offsetof(CViewSetup, y) == 8, "CViewSetup::y offset differs from PDB");
static_assert(offsetof(CViewSetup, m_nUnscaledY) == 12, "CViewSetup::m_nUnscaledY offset differs from PDB");
static_assert(offsetof(CViewSetup, width) == 16, "CViewSetup::width offset differs from PDB");
static_assert(offsetof(CViewSetup, m_nUnscaledWidth) == 20, "CViewSetup::m_nUnscaledWidth offset differs from PDB");
static_assert(offsetof(CViewSetup, height) == 24, "CViewSetup::height offset differs from PDB");
static_assert(offsetof(CViewSetup, m_nUnscaledHeight) == 28, "CViewSetup::m_nUnscaledHeight offset differs from PDB");
static_assert(offsetof(CViewSetup, m_bOrtho) == 32, "CViewSetup::m_bOrtho offset differs from PDB");
static_assert(offsetof(CViewSetup, m_OrthoLeft) == 36, "CViewSetup::m_OrthoLeft offset differs from PDB");
static_assert(offsetof(CViewSetup, m_OrthoTop) == 40, "CViewSetup::m_OrthoTop offset differs from PDB");
static_assert(offsetof(CViewSetup, m_OrthoRight) == 44, "CViewSetup::m_OrthoRight offset differs from PDB");
static_assert(offsetof(CViewSetup, m_OrthoBottom) == 48, "CViewSetup::m_OrthoBottom offset differs from PDB");
static_assert(offsetof(CViewSetup, m_bCustomViewMatrix) == 52, "CViewSetup::m_bCustomViewMatrix offset differs from PDB");
static_assert(offsetof(CViewSetup, m_matCustomViewMatrix) == 56, "CViewSetup::m_matCustomViewMatrix offset differs from PDB");
static_assert(offsetof(CViewSetup, fov) == 104, "CViewSetup::fov offset differs from PDB");
static_assert(offsetof(CViewSetup, fovViewmodel) == 108, "CViewSetup::fovViewmodel offset differs from PDB");
static_assert(offsetof(CViewSetup, origin) == 112, "CViewSetup::origin offset differs from PDB");
static_assert(offsetof(CViewSetup, angles) == 124, "CViewSetup::angles offset differs from PDB");
static_assert(offsetof(CViewSetup, zNear) == 136, "CViewSetup::zNear offset differs from PDB");
static_assert(offsetof(CViewSetup, zFar) == 140, "CViewSetup::zFar offset differs from PDB");
static_assert(offsetof(CViewSetup, zNearViewmodel) == 144, "CViewSetup::zNearViewmodel offset differs from PDB");
static_assert(offsetof(CViewSetup, zFarViewmodel) == 148, "CViewSetup::zFarViewmodel offset differs from PDB");
static_assert(offsetof(CViewSetup, m_flAspectRatio) == 152, "CViewSetup::m_flAspectRatio offset differs from PDB");
static_assert(offsetof(CViewSetup, m_flNearBlurDepth) == 156, "CViewSetup::m_flNearBlurDepth offset differs from PDB");
static_assert(offsetof(CViewSetup, m_flNearFocusDepth) == 160, "CViewSetup::m_flNearFocusDepth offset differs from PDB");
static_assert(offsetof(CViewSetup, m_flFarFocusDepth) == 164, "CViewSetup::m_flFarFocusDepth offset differs from PDB");
static_assert(offsetof(CViewSetup, m_flFarBlurDepth) == 168, "CViewSetup::m_flFarBlurDepth offset differs from PDB");
static_assert(offsetof(CViewSetup, m_flNearBlurRadius) == 172, "CViewSetup::m_flNearBlurRadius offset differs from PDB");
static_assert(offsetof(CViewSetup, m_flFarBlurRadius) == 176, "CViewSetup::m_flFarBlurRadius offset differs from PDB");
static_assert(offsetof(CViewSetup, m_nDoFQuality) == 180, "CViewSetup::m_nDoFQuality offset differs from PDB");
static_assert(offsetof(CViewSetup, m_nMotionBlurMode) == 184, "CViewSetup::m_nMotionBlurMode offset differs from PDB");
static_assert(offsetof(CViewSetup, m_flShutterTime) == 188, "CViewSetup::m_flShutterTime offset differs from PDB");
static_assert(offsetof(CViewSetup, m_vShutterOpenPosition) == 192, "CViewSetup::m_vShutterOpenPosition offset differs from PDB");
static_assert(offsetof(CViewSetup, m_shutterOpenAngles) == 204, "CViewSetup::m_shutterOpenAngles offset differs from PDB");
static_assert(offsetof(CViewSetup, m_vShutterClosePosition) == 216, "CViewSetup::m_vShutterClosePosition offset differs from PDB");
static_assert(offsetof(CViewSetup, m_shutterCloseAngles) == 228, "CViewSetup::m_shutterCloseAngles offset differs from PDB");
static_assert(offsetof(CViewSetup, m_flOffCenterTop) == 240, "CViewSetup::m_flOffCenterTop offset differs from PDB");
static_assert(offsetof(CViewSetup, m_flOffCenterBottom) == 244, "CViewSetup::m_flOffCenterBottom offset differs from PDB");
static_assert(offsetof(CViewSetup, m_flOffCenterLeft) == 248, "CViewSetup::m_flOffCenterLeft offset differs from PDB");
static_assert(offsetof(CViewSetup, m_flOffCenterRight) == 252, "CViewSetup::m_flOffCenterRight offset differs from PDB");

// Portal collision compilation passes this structure directly to retail vphysics.
#include "vphysics_interface.h"
static_assert(sizeof(convertconvexparams_t) == 16, "Portal 2 convex conversion parameters differ from PDB");
static_assert(offsetof(convertconvexparams_t, bUseFastApproximateInertiaTensor) == 4, "Convex inertia flag offset differs from PDB");
static_assert(offsetof(convertconvexparams_t, bBuildAABBTree) == 5, "Convex AABB flag offset differs from PDB");
static_assert(offsetof(convertconvexparams_t, dragAreaEpsilon) == 8, "Convex drag epsilon offset differs from PDB");
static_assert(offsetof(convertconvexparams_t, pForcedOuterHull) == 12, "Convex outer hull offset differs from PDB");
