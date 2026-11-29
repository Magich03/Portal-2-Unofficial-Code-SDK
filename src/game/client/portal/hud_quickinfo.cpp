//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//
//=============================================================================//
#include "cbase.h"
#include "hud.h"
#include "hudelement.h"
#include "iclientmode.h"
#include "engine/IEngineSound.h"
#include "vgui_controls/AnimationController.h"
#include "vgui_controls/Controls.h"
#include "vgui_controls/Panel.h"
#include "vgui/ISurface.h"
#include "c_portal_player.h"
#include "c_weapon_portalgun.h"
#include "igameuifuncs.h"
#include "iinput.h"
#include "ivieweffects.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define	HEALTH_WARNING_THRESHOLD	25


static ConVar	hud_quickinfo( "hud_quickinfo", "1", FCVAR_ARCHIVE );
static ConVar	hud_quickinfo_swap( "hud_quickinfo_swap", "0", FCVAR_ARCHIVE );

extern ConVar crosshair;

#define QUICKINFO_EVENT_DURATION	1.0f
#define	QUICKINFO_BRIGHTNESS_FULL	255
#define	QUICKINFO_BRIGHTNESS_DIM	64
#define	QUICKINFO_FADE_IN_TIME		0.5f
#define QUICKINFO_FADE_OUT_TIME		2.0f

/*
==================================================
CHUDQuickInfo 
==================================================
*/

class CHUDQuickInfo : public CHudElement, public vgui::Panel
{
	DECLARE_CLASS_SIMPLE( CHUDQuickInfo, vgui::Panel );
public:    
	CHUDQuickInfo( const char *pElementName );
    ~CHUDQuickInfo();
	void Init( void );
	void VidInit( void );
	bool ShouldDraw( void );
	//virtual void OnThink();
	virtual void Paint();
	
	virtual void ApplySchemeSettings( vgui::IScheme *scheme );	
private:

	void 	DrawCrosshair(class Color ,float );
    void 	DrawPortalHint(class Vector & ,bool );
    void 	DrawPortalHints();
	void	DrawWarning( int x, int y, CHudTexture *icon, float &time );
    void 	UpdateEventTime();
    bool 	EventTimeElapsed();
		
	float	m_flLastEventTime;
	
	float	m_fLastPlacedAlpha[2];
	bool	m_bLastPlacedAlphaCountingUp[2];

	CHudTexture	*m_icon_rbn;	// right bracket
	CHudTexture	*m_icon_lbn;	// left bracket

	CHudTexture	*m_icon_rb;		// right bracket, full
	CHudTexture	*m_icon_lb;		// left bracket, full
	
    int m_nArrowTexture;
    int m_nCursorRadius;
    int m_nPortalIconOffsetX;
    int m_nPortalIconOffsetY;
	
    float m_flPortalIconScale;
};

DECLARE_HUDELEMENT( CHUDQuickInfo );

CHUDQuickInfo::CHUDQuickInfo( const char *pElementName ) :
	CHudElement( pElementName ), BaseClass( NULL, "HUDQuickInfo" )
{
	vgui::Panel *pParent = GetClientMode()->GetViewport();
	SetParent( pParent );

	SetHiddenBits( HIDEHUD_CROSSHAIR );

	m_fLastPlacedAlpha[0] = m_fLastPlacedAlpha[1] = 80;
	m_bLastPlacedAlphaCountingUp[0] = m_bLastPlacedAlphaCountingUp[1] = true;
	m_nArrowTexture = -1;
	m_nCursorRadius = 10;
	m_nPortalIconOffsetX = 6;
	m_nPortalIconOffsetY = 10;
	m_flPortalIconScale = 1.0f;
}

// Retail CHUDQuickInfo::DrawCrosshair: a centre dot and four dots
// m_nCursorRadius pixels away.
void CHUDQuickInfo::DrawCrosshair( Color clr, float flApparentZ )
{
	const int x = ScreenWidth() / 2;
	const int y = ScreenHeight() / 2;
	const int r = m_nCursorRadius;
	vgui::surface()->DrawSetColor( clr );
	vgui::surface()->DrawFilledRect( x, y, x + 1, y + 1 );
	vgui::surface()->DrawFilledRect( x + r, y, x + r + 1, y + 1 );
	vgui::surface()->DrawFilledRect( x - r, y, x - r + 1, y + 1 );
	vgui::surface()->DrawFilledRect( x, y + r, x + 1, y + r + 1 );
	vgui::surface()->DrawFilledRect( x, y - r, x + 1, y - r + 1 );
}

CHUDQuickInfo::~CHUDQuickInfo()
{
	if (vgui::surface() && m_nArrowTexture != -1)
	{
		vgui::surface()->DestroyTextureID( m_nArrowTexture );
		m_nArrowTexture = -1;
	}
}

void CHUDQuickInfo::ApplySchemeSettings( vgui::IScheme *scheme )
{
	BaseClass::ApplySchemeSettings( scheme );

	SetPaintBackgroundEnabled( false );
	// Retail CHUDQuickInfo::ApplySchemeSettings.
	m_nCursorRadius = 10;
	m_nPortalIconOffsetX = 6;
	m_nPortalIconOffsetY = 10;
	m_flPortalIconScale = 1.0f;
}


void CHUDQuickInfo::Init( void )
{
	m_flLastEventTime   = 0.0f;
}


void CHUDQuickInfo::VidInit( void )
{
	Init();
	
	m_icon_rb = HudIcons().GetIcon( "portal_crosshair_right_valid" );
	m_icon_lb = HudIcons().GetIcon( "portal_crosshair_left_valid" );
	m_icon_rbn = HudIcons().GetIcon( "portal_crosshair_right_invalid" );
	m_icon_lbn = HudIcons().GetIcon( "portal_crosshair_left_invalid" );
}


void CHUDQuickInfo::DrawWarning( int x, int y, CHudTexture *icon, float &time )
{
	float scale	= (int)( fabs(sin(gpGlobals->curtime*8.0f)) * 128.0);

	// Only fade out at the low point of our blink
	if ( time <= (gpGlobals->frametime * 200.0f) )
	{
		if ( scale < 40 )
		{
			time = 0.0f;
			return;
		}
		else
		{
			// Counteract the offset below to survive another frame
			time += (gpGlobals->frametime * 200.0f);
		}
	}
	
	// Update our time
	time -= (gpGlobals->frametime * 200.0f);
	Color caution = GetHud().m_clrCaution;
	caution[3] = scale * 255;

	icon->DrawSelf( x, y, caution );
}

//-----------------------------------------------------------------------------
// Purpose: Save CPU cycles by letting the HUD system early cull
// costly traversal.  Called per frame, return true if thinking and 
// painting need to occur.
//-----------------------------------------------------------------------------
bool CHUDQuickInfo::ShouldDraw( void )
{
	if (!m_icon_rb || !m_icon_rbn || !m_icon_lb || !m_icon_lbn)
		return false;

	C_BasePlayer *player = C_BasePlayer::GetLocalPlayer();
	if ( player == NULL )
		return false;

	if ( !crosshair.GetBool() )
		return false;

	return ( CHudElement::ShouldDraw() && !engine->IsDrawingLoadingImage() );
}


void CHUDQuickInfo::Paint()
{
	// Retail Portal 2 (CHUDQuickInfo::Paint in the 2014 client): a five dot
	// crosshair, the outline brackets in the lightened portal colours and the
	// filled brackets only for portals that are already placed.
	C_Portal_Player *pPortalPlayer = (C_Portal_Player*)( C_BasePlayer::GetLocalPlayer() );
	if ( pPortalPlayer == NULL )
		return;

	byte fadeR, fadeG, fadeB, fadeA;
	bool bFadeModulate;
	GetViewEffects()->GetFadeParams( &fadeR, &fadeG, &fadeB, &fadeA, &bFadeModulate );
	SetActive( true );

	const float flFade = fadeA;
	const int nVisibleAlpha = clamp( (int)( 255.0f - flFade ), 0, 255 );
	DrawCrosshair( Color( 255, 255, 255, nVisibleAlpha ), 1.0f );

	C_WeaponPortalgun *pPortalgun = dynamic_cast< C_WeaponPortalgun * >( pPortalPlayer->GetActiveWeapon() );
	if ( !pPortalgun || !hud_quickinfo.GetBool() || ( !pPortalgun->CanFirePortal1() && !pPortalgun->CanFirePortal2() ) )
		return;

	const int nTeam = pPortalPlayer->GetTeamNumber();
	const bool bBoth = pPortalgun->CanFirePortal1() && pPortalgun->CanFirePortal2();
	bool bSwap = hud_quickinfo_swap.GetBool();
	if ( input->ControllerModeActive() )
		bSwap = bSwap ^ bBoth;

	Color leftColor = UTIL_Portal_Color( bSwap ? 2 : 1, nTeam );
	Color rightColor = UTIL_Portal_Color( bSwap ? 1 : 2, nTeam );
	for ( int i = 0; i < 3; ++i )
	{
		// Lighten towards white by 64/255.
		for ( Color *pColor = &leftColor; pColor; pColor = ( pColor == &leftColor ) ? &rightColor : NULL )
		{
			const int c = (*pColor)[i];
			(*pColor)[i] = ( c <= 4 ) ? 5 : (unsigned char)MIN( 255.0f, c + ( 1.0f - c / 255.0f ) * 64.0f );
		}
	}
	const int nBracketAlpha = clamp( (int)( 150.0f - flFade ), 0, 255 );
	leftColor[3] = rightColor[3] = nBracketAlpha;

	Color leftFull( leftColor[0], leftColor[1], leftColor[2], 0x80 );
	Color rightFull( rightColor[0], rightColor[1], rightColor[2], 0x80 );
	if ( bBoth )
	{
		const Vector &vLeftPortal = bSwap ? pPortalgun->m_vecOrangePortalPos : pPortalgun->m_vecBluePortalPos;
		const Vector &vRightPortal = bSwap ? pPortalgun->m_vecBluePortalPos : pPortalgun->m_vecOrangePortalPos;
		leftFull[3] = ( vLeftPortal != vec3_invalid ) ? nVisibleAlpha : 0;
		rightFull[3] = ( vRightPortal != vec3_invalid ) ? nVisibleAlpha : 0;
	}

	// One usable portal: every bracket in its colour.
	Color singleColor = pPortalgun->CanFirePortal1() ? leftColor : rightColor;
	singleColor[3] = clamp( (int)( singleColor[3] - flFade ), 0, 255 );

	const int xCenter = ScreenWidth() / 2;
	const int yCenter = ScreenHeight() / 2;
	struct NativeBracket_t { CHudTexture *pIcon; int nSign; const Color *pBothColor; };
	const NativeBracket_t brackets[4] =
	{
		{ m_icon_lbn, -1, &leftColor },
		{ m_icon_rbn, 1, &rightColor },
		{ m_icon_lb, -1, &leftFull },
		{ m_icon_rb, 1, &rightFull },
	};
	for ( int i = 0; i < 4; ++i )
	{
		CHudTexture *pIcon = brackets[i].pIcon;
		const int w = pIcon->EffectiveWidth( m_flPortalIconScale );
		const int h = pIcon->EffectiveHeight( m_flPortalIconScale );
		const int x = xCenter + brackets[i].nSign * m_nPortalIconOffsetX - w / 2;
		const int y = yCenter + brackets[i].nSign * m_nPortalIconOffsetY - h / 2;
		pIcon->DrawSelf( x, y, w, h, bBoth ? *brackets[i].pBothColor : singleColor );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CHUDQuickInfo::UpdateEventTime( void )
{
	m_flLastEventTime = gpGlobals->curtime;
}

//-----------------------------------------------------------------------------
// Purpose: 
// Output : Returns true on success, false on failure.
//-----------------------------------------------------------------------------
bool CHUDQuickInfo::EventTimeElapsed( void )
{
	if (( gpGlobals->curtime - m_flLastEventTime ) > QUICKINFO_EVENT_DURATION )
		return true;

	return false;
}

